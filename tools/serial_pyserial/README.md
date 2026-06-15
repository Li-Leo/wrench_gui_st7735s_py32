# Serial PySerial Debug Tool

一个基于 Python 和 `pyserial` 的串口命令行调试工具，适合人工调试，也适合脚本或 Codex 调用。

## 安装

```powershell
pip install -r requirements.txt
```

## 查看可用串口

```powershell
python serial_tool.py list
```

输出示例：

```text
COM10   USB Serial Device (COM10)   USB VID:PID=...
```

## 单次发送命令

默认波特率是 `115200`，文本模式默认在消息后追加换行 `\n`。

```powershell
python serial_tool.py send --port COM10 "tick"
```

指定波特率：

```powershell
python serial_tool.py send --port COM10 --baudrate 115200 "tick"
```

发送后不等待返回：

```powershell
python serial_tool.py send --port COM10 "tick" --no-read
```

调整读取等待时间：

```powershell
python serial_tool.py send --port COM10 --seconds 2 "tick"
```

## 定时重复发送

发送 `tick` 10 次，每次间隔 1 秒，每次发送后读取 1 秒返回：

```powershell
python serial_tool.py repeat --port COM10 --baudrate 115200 --count 10 --interval 1 --seconds 1 "tick"
```

发送 5 次，每次间隔 500 ms：

```powershell
python serial_tool.py repeat --port COM10 --count 5 --interval 0.5 --seconds 1 "tick"
```

## 只接收数据

读取 5 秒：

```powershell
python serial_tool.py recv --port COM10 --baudrate 115200 --seconds 5
```

最多读取 128 字节：

```powershell
python serial_tool.py recv --port COM10 --max-bytes 128
```

## 交互模式

```powershell
python serial_tool.py interactive --port COM10 --baudrate 115200
```

交互模式支持以下命令：

```text
/help
/quit
/hex on
/hex off
/newline none
/newline lf
/newline crlf
```

## 十六进制收发

发送十六进制数据：

```powershell
python serial_tool.py send --port COM10 --hex "01 03 00 00 00 02"
```

重复发送十六进制数据：

```powershell
python serial_tool.py repeat --port COM10 --hex --count 10 --interval 1 "01 03 00 00 00 02"
```

`--hex` 同时影响发送和显示：发送内容按十六进制解析，接收内容按十六进制打印。

## 常用参数

| 参数 | 默认值 | 说明 |
| --- | --- | --- |
| `--port` | 必填 | 串口名，例如 `COM10`、`COM3`、`/dev/ttyUSB0` |
| `--baudrate` | `115200` | 波特率 |
| `--timeout` | `1.0` | 串口底层读取超时时间，单位秒 |
| `--write-timeout` | `1.0` | 写入超时时间，单位秒 |
| `--seconds` | `1.0` | `send`、`repeat`、`recv` 的总读取窗口，单位秒 |
| `--max-bytes` | 不限制 | 最大读取字节数 |
| `--encoding` | `utf-8` | 文本模式编码 |
| `--newline` | `lf` | 文本发送时追加的换行，可选 `none`、`lf`、`crlf` |
| `--hex` | 关闭 | 启用十六进制输入和输出 |
| `--no-read` | 关闭 | 只发送，不等待返回 |
| `--count` | `10` | `repeat` 模式发送次数 |
| `--interval` | `1.0` | `repeat` 模式发送间隔，单位秒 |

## tick 命令测试示例

如果设备在 `COM10`，波特率为 `115200`，发送 `tick\n` 会返回当前系统 tick 时间，可以这样测试：

```powershell
python serial_tool.py repeat --port COM10 --baudrate 115200 --count 10 --interval 1 --seconds 1 "tick"
```

正常返回通常包含类似内容：

```text
tick = 3590347ms, 0:59:50:347
time: 14:29:48
date: 2024/06/12/03
```

判断是否正常：

- 多次返回的 `tick = ...ms` 应持续递增。
- `tick` 的毫秒差值应大致等于发送间隔加读取等待时间。
- 如果返回中包含设备提示符，例如 `alfa:/$`，说明命令执行后回到了 shell。

## 常见问题

如果提示没有安装 `pyserial`：

```powershell
pip install -r requirements.txt
```

如果提示无法打开串口：

- 确认串口名是否正确。
- 确认没有其他软件正在占用该串口。
- 确认 USB 串口设备已经连接。

如果命令没有返回：

- 尝试增加 `--seconds`。
- 确认设备需要的换行是 `lf` 还是 `crlf`。
- 尝试 `--newline crlf` 或 `--newline none`。
