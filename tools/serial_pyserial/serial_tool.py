#!/usr/bin/env python3
"""Small command-line serial debugging tool built on pyserial."""

from __future__ import annotations

import argparse
import codecs
import sys
import threading
import time
from typing import Callable, Iterable


DEFAULT_BAUDRATE = 115200
DEFAULT_TIMEOUT = 1.0
DEFAULT_ENCODING = "utf-8"


def configure_standard_streams() -> None:
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(errors="replace")


def load_serial():
    try:
        import serial
        from serial.tools import list_ports
    except ImportError:
        print(
            "pyserial is not installed. Install it with: pip install -r requirements.txt",
            file=sys.stderr,
        )
        raise SystemExit(2)
    return serial, list_ports


def parse_hex(value: str) -> bytes:
    compact = "".join(value.split())
    if compact.startswith(("0x", "0X")):
        compact = compact[2:]
    compact = compact.replace("0x", "").replace("0X", "")
    if len(compact) % 2:
        raise argparse.ArgumentTypeError("hex input must contain an even number of digits")
    try:
        return bytes.fromhex(compact)
    except ValueError as exc:
        raise argparse.ArgumentTypeError(f"invalid hex input: {value}") from exc


def newline_bytes(mode: str) -> bytes:
    if mode == "none":
        return b""
    if mode == "lf":
        return b"\n"
    if mode == "crlf":
        return b"\r\n"
    raise ValueError(f"unsupported newline mode: {mode}")


def format_bytes(data: bytes, hex_output: bool, encoding: str) -> str:
    if hex_output:
        return data.hex(" ")
    decoder = codecs.getincrementaldecoder(encoding)(errors="replace")
    return decoder.decode(data, final=False)


def encode_payload(text: str, hex_input: bool, encoding: str, newline: str) -> bytes:
    if hex_input:
        return parse_hex(text)
    return text.encode(encoding) + newline_bytes(newline)


def open_serial(args):
    serial, _ = load_serial()
    try:
        return serial.Serial(
            port=args.port,
            baudrate=args.baudrate,
            timeout=args.timeout,
            write_timeout=args.write_timeout,
        )
    except serial.SerialException as exc:
        print(f"failed to open serial port {args.port}: {exc}", file=sys.stderr)
        raise SystemExit(1)


def read_with_deadline(ser, size: int, deadline: float | None) -> bytes:
    if deadline is None:
        return ser.read(size)

    remaining = deadline - time.monotonic()
    if remaining <= 0:
        return b""

    original_timeout = ser.timeout
    ser.timeout = min(original_timeout, remaining) if original_timeout is not None else remaining
    try:
        return ser.read(size)
    finally:
        ser.timeout = original_timeout


def sleep_until_next_read(deadline: float | None) -> None:
    if deadline is None:
        return

    remaining = deadline - time.monotonic()
    if remaining > 0:
        time.sleep(min(remaining, 0.01))


def read_until_idle(ser, seconds: float | None, max_bytes: int | None) -> bytes:
    deadline = time.monotonic() + seconds if seconds is not None else None
    chunks: list[bytes] = []
    total = 0

    while True:
        if deadline is not None and time.monotonic() >= deadline:
            break
        if max_bytes is not None and total >= max_bytes:
            break

        remaining = None if max_bytes is None else max_bytes - total
        size = 1 if remaining is None else max(1, min(remaining, 4096))
        chunk = read_with_deadline(ser, size, deadline)
        if chunk:
            chunks.append(chunk)
            total += len(chunk)
            continue

        if deadline is None:
            break
        sleep_until_next_read(deadline)

    return b"".join(chunks)


def cmd_list(_args: argparse.Namespace) -> int:
    _, list_ports = load_serial()
    ports = list(list_ports.comports())
    if not ports:
        print("no serial ports found")
        return 0

    for port in ports:
        description = port.description or ""
        hwid = port.hwid or ""
        print(f"{port.device}\t{description}\t{hwid}".rstrip())
    return 0


def cmd_send(args: argparse.Namespace) -> int:
    payload = encode_payload(args.message, args.hex, args.encoding, args.newline)
    with open_serial(args) as ser:
        try:
            ser.write(payload)
            ser.flush()
        except Exception as exc:
            print(f"failed to write to serial port {args.port}: {exc}", file=sys.stderr)
            return 1

        if args.no_read:
            return 0

        data = read_until_idle(ser, args.seconds, args.max_bytes)
        if data:
            sys.stdout.write(format_bytes(data, args.hex, args.encoding))
            if args.hex:
                sys.stdout.write("\n")
            sys.stdout.flush()
    return 0


def cmd_repeat(args: argparse.Namespace) -> int:
    payload = encode_payload(args.message, args.hex, args.encoding, args.newline)
    with open_serial(args) as ser:
        for index in range(1, args.count + 1):
            print(f"===== repeat {index}/{args.count} =====")
            try:
                ser.write(payload)
                ser.flush()
            except Exception as exc:
                print(f"failed to write to serial port {args.port}: {exc}", file=sys.stderr)
                return 1

            if not args.no_read:
                data = read_until_idle(ser, args.seconds, args.max_bytes)
                if data:
                    sys.stdout.write(format_bytes(data, args.hex, args.encoding))
                    if args.hex:
                        sys.stdout.write("\n")
                    sys.stdout.flush()

            if index < args.count and args.interval > 0:
                time.sleep(args.interval)
    return 0


def cmd_recv(args: argparse.Namespace) -> int:
    with open_serial(args) as ser:
        data = read_until_idle(ser, args.seconds, args.max_bytes)
        if data:
            sys.stdout.write(format_bytes(data, args.hex, args.encoding))
            if args.hex:
                sys.stdout.write("\n")
            sys.stdout.flush()
    return 0


def reader_loop(
    ser,
    stop_event: threading.Event,
    hex_output: Callable[[], bool],
    encoding: str,
    output_lock: threading.Lock,
) -> None:
    decoder = codecs.getincrementaldecoder(encoding)(errors="replace")
    while not stop_event.is_set():
        try:
            data = ser.read(4096)
        except Exception as exc:
            print(f"\nread error: {exc}", file=sys.stderr)
            stop_event.set()
            break
        if not data:
            continue
        with output_lock:
            if hex_output():
                print(data.hex(" "), flush=True)
            else:
                text = decoder.decode(data, final=False)
                print(text, end="", flush=True)


def print_interactive_help() -> None:
    print("Commands:")
    print("  /help                 show this help")
    print("  /quit                 exit")
    print("  /hex on|off           toggle hex input and output")
    print("  /newline none|lf|crlf set text-mode line ending")


def cmd_interactive(args: argparse.Namespace) -> int:
    stop_event = threading.Event()
    output_lock = threading.Lock()
    state = {"hex": args.hex, "newline": args.newline}

    def hex_enabled() -> bool:
        return bool(state["hex"])

    with open_serial(args) as ser:
        print(f"opened {args.port} at {args.baudrate} baud. type /help for commands.")
        reader = threading.Thread(
            target=reader_loop,
            args=(ser, stop_event, hex_enabled, args.encoding, output_lock),
            daemon=True,
        )
        reader.start()

        try:
            while not stop_event.is_set():
                try:
                    line = input()
                except EOFError:
                    break
                except KeyboardInterrupt:
                    print()
                    break

                stripped = line.strip()
                if stripped == "/quit":
                    break
                if stripped == "/help":
                    with output_lock:
                        print_interactive_help()
                    continue
                if stripped.startswith("/hex "):
                    value = stripped.split(None, 1)[1].lower()
                    if value not in {"on", "off"}:
                        with output_lock:
                            print("usage: /hex on|off", file=sys.stderr)
                        continue
                    state["hex"] = value == "on"
                    with output_lock:
                        print(f"hex {'on' if state['hex'] else 'off'}")
                    continue
                if stripped.startswith("/newline "):
                    value = stripped.split(None, 1)[1].lower()
                    if value not in {"none", "lf", "crlf"}:
                        with output_lock:
                            print("usage: /newline none|lf|crlf", file=sys.stderr)
                        continue
                    state["newline"] = value
                    with output_lock:
                        print(f"newline {value}")
                    continue

                try:
                    payload = encode_payload(line, state["hex"], args.encoding, state["newline"])
                    ser.write(payload)
                    ser.flush()
                except argparse.ArgumentTypeError as exc:
                    with output_lock:
                        print(exc, file=sys.stderr)
                except Exception as exc:
                    with output_lock:
                        print(f"write error: {exc}", file=sys.stderr)
                    return 1
        finally:
            stop_event.set()
            reader.join(timeout=1.0)
    return 0


def add_serial_args(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--port", required=True, help="serial port, for example COM3 or /dev/ttyUSB0")
    parser.add_argument("--baudrate", type=positive_int, default=DEFAULT_BAUDRATE, help=f"baud rate, default {DEFAULT_BAUDRATE}")
    parser.add_argument("--timeout", type=non_negative_float, default=DEFAULT_TIMEOUT, help=f"read timeout in seconds, default {DEFAULT_TIMEOUT}")
    parser.add_argument("--write-timeout", type=non_negative_float, default=DEFAULT_TIMEOUT, help=f"write timeout in seconds, default {DEFAULT_TIMEOUT}")
    parser.add_argument("--encoding", default=DEFAULT_ENCODING, help=f"text encoding, default {DEFAULT_ENCODING}")
    parser.add_argument("--hex", action="store_true", help="use hex input/output instead of text")


def add_receive_args(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--seconds", type=non_negative_float, default=DEFAULT_TIMEOUT, help=f"total read window in seconds, default {DEFAULT_TIMEOUT}")
    parser.add_argument("--max-bytes", type=positive_int, default=None, help="maximum number of bytes to read")


def positive_int(value: str) -> int:
    parsed = int(value)
    if parsed < 1:
        raise argparse.ArgumentTypeError("value must be greater than or equal to 1")
    return parsed


def non_negative_float(value: str) -> float:
    parsed = float(value)
    if parsed < 0:
        raise argparse.ArgumentTypeError("value must be greater than or equal to 0")
    return parsed


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Command-line serial port debugging tool for scripts and interactive use."
    )
    subparsers = parser.add_subparsers(dest="command", required=True)

    list_parser = subparsers.add_parser("list", help="list available serial ports")
    list_parser.set_defaults(func=cmd_list)

    send_parser = subparsers.add_parser("send", help="send data and optionally read a response")
    add_serial_args(send_parser)
    add_receive_args(send_parser)
    send_parser.add_argument("--newline", choices=("none", "lf", "crlf"), default="lf", help="line ending appended in text mode")
    send_parser.add_argument("--no-read", action="store_true", help="send only; do not wait for a response")
    send_parser.add_argument("message", help="text message or hex bytes to send")
    send_parser.set_defaults(func=cmd_send)

    repeat_parser = subparsers.add_parser("repeat", help="send data repeatedly using one serial connection")
    add_serial_args(repeat_parser)
    add_receive_args(repeat_parser)
    repeat_parser.add_argument("--newline", choices=("none", "lf", "crlf"), default="lf", help="line ending appended in text mode")
    repeat_parser.add_argument("--no-read", action="store_true", help="send only; do not wait for a response")
    repeat_parser.add_argument("--count", type=positive_int, default=10, help="number of sends, default 10")
    repeat_parser.add_argument("--interval", type=non_negative_float, default=1.0, help="delay between sends in seconds, default 1.0")
    repeat_parser.add_argument("message", help="text message or hex bytes to send")
    repeat_parser.set_defaults(func=cmd_repeat)

    recv_parser = subparsers.add_parser("recv", help="receive data from a serial port")
    add_serial_args(recv_parser)
    add_receive_args(recv_parser)
    recv_parser.set_defaults(func=cmd_recv)

    interactive_parser = subparsers.add_parser("interactive", help="open an interactive serial session")
    add_serial_args(interactive_parser)
    interactive_parser.add_argument("--newline", choices=("none", "lf", "crlf"), default="lf", help="line ending appended in text mode")
    interactive_parser.set_defaults(func=cmd_interactive)

    return parser


def main(argv: Iterable[str] | None = None) -> int:
    configure_standard_streams()
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except argparse.ArgumentTypeError as exc:
        print(exc, file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
