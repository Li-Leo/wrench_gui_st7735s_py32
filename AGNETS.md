# 项目维护说明

## 项目概览

本项目是基于 PY32F403 的 ST7735S 屏幕 GUI 固件工程，包含 Keil MDK、IAR EWARM 工程文件，以及项目自定义 UI、WiFi/TCP、字模生成和 Flash wear-leveling 相关代码。

主要目录：

- `usr/inc`: 用户层头文件。
- `usr/src`: 用户层源码、UI 页面、WiFi/TCP 逻辑、字模 C 文件。
- `Inc` / `Src`: Cube/HAL 风格工程入口和外设初始化代码。
- `Drivers`: PY32F403 HAL/CMSIS 驱动。
- `MDK-ARM`: Keil 工程文件。
- `EWARM`: IAR 工程文件。
- `tools`: 字模、图片等生成工具。

## 构建方式

推荐使用现有 IDE 工程构建：

- Keil MDK: `MDK-ARM/Project.uvprojx`
- IAR EWARM: `EWARM/Project.ewp`

当前仓库没有稳定的命令行构建脚本。修改后如果需要验证，请优先用 Keil 或 IAR 打开对应工程编译。

## 编码和中文字符串

源码中的中文显示通常使用 UTF-8 字节转义形式，例如：

```c
"\xe9\x80\x8f\xe4\xbc\xa0"
```

这样可以避免不同编辑器/编译器编码设置导致中文字符串损坏。新增中文 UI 文案时，优先使用 UTF-8 转义写入 C 源码。

## 字模生成

字模相关文件：

- `tools/string_list.txt`: 需要生成字模的字符串列表。
- `tools/font_data_generate.py`: 字模生成脚本。
- `tools/type_matrix.exe`: Windows 字模点阵生成工具，Python 脚本会调用它。
- `usr/src/songti_regular_20.c`: 宋体 20px 字模数据。
- `usr/src/font_data.c`: 字体对象及 `total_count` 元数据。

生成流程：

```powershell
cd tools
python font_data_generate.py
```

脚本会重新生成 `.c` 字模文件并移动到 `usr/src`。生成后必须检查：

- `usr/src/songti_regular_20.c` 是否包含新增汉字。
- `usr/src/font_data.c` 中对应字体的 `.total_count` 是否同步更新。
- `tools/font_info.h` 只是生成参考文件，工程实际使用的是 `usr/src/font_data.c`。
- 如果生成了 `tools/font_img/` 临时目录，通常不需要提交。

## UI 结构

UI 核心在：

- `usr/src/ui_core.c`
- `usr/inc/ui_core.h`
- `usr/inc/ui_usr_interface.h`

常见页面：

- 主页面: `usr/src/ui_main_screen.c`
- 设置列表: `usr/src/ui_setting_list.c`
- WiFi/TCP/IP/TTM 页面: `usr/src/ui_wifi_screen.c`
- 密码输入: `usr/src/ui_password.c`

语言切换使用：

```c
ui_current_language()
```

中文模式通常判断：

```c
if (ui_current_language() == LANG_CHINESE) {
    ...
}
```

## WiFi/TCP 逻辑

WiFi/TCP 主要代码：

- `usr/src/wifi.c`
- `usr/inc/wifi.h`
- `usr/src/uart_handle.c`
- `usr/src/ui_wifi_screen.c`

当前 TCP 回包协议约定：

- 连接命令: `AT+CIPSTART=TCP,<ip>,<port>`
- 连接成功: `+CIPSTART:1` 后跟 `OK`
- 连接失败: `ERROR=<code>`
- 断开命令: `AT+CIPCLOSE`
- 断开成功: `CLOSED` 后跟 `OK`

主页面连接状态 `C` 只应在当前 TCP 参数确认连接成功后显示；断开后应清除。

维护原则：

- 不要用 `CONNECT` / `ALREADY CONNECTED` 判断本项目 TCP 连接成功，当前模块不会返回这些字符串。
- 连续操作时只保留最后一次用户意图，避免旧命令回包污染新状态。
- 如果修改状态机，必须覆盖以下场景：
  - 第一次连接成功显示 `C`。
  - 断开后不显示 `C`。
  - 第二次再次连接成功仍显示 `C`。
  - 连续多次 Connect/Disconnect 不应卡住 pending。

## 串口协议处理

串口行解析在 `usr/src/uart_handle.c`。

常见处理：

- `OK`: 调用 `wifi_handle_at_ok()`
- `ERROR` / `ERROR=<code>`: 调用 `wifi_handle_at_error()`
- `+CIPSTART:`: 调用 `wifi_handle_cipstart_line()`
- `CLOSED`: 调用 `wifi_handle_closed_line()`
- `+CIPSTA:`: 更新 IP 状态页面
- `+CWLAP:`: 更新 WiFi AP 扫描列表
- `+TRDTC:` / `+TRDTS:`: 提取远端命令并执行 shell 命令

## 提交注意事项

- 提交前执行 `git status --short` 查看变更范围。
- 字模生成后不要提交临时目录 `tools/font_img/`。
- Keil/IAR 工程文件可能会产生无关变更，提交前确认是否确实需要。
- 修改中文字模时，确认 `string_list.txt`、`utf8_string.txt`、生成的字模 `.c`、`font_data.c` 元数据一致。

## 常用命令

```powershell
git status --short
git diff --stat
rg -n "关键字" usr tools
cd tools
python font_data_generate.py
```

## 已知注意点

- `tools/type_matrix.exe` 是 32 位 Windows 原生工具，依赖 Windows 字体/GDI/MFC 环境。
- 字模生成结果可能受系统字体影响。
- `tools/string_list.txt` 应保持 UTF-8 内容；终端显示乱码不一定代表文件内容错误。
- 当前没有自动化测试；嵌入式行为需要通过硬件和串口日志验证。

## Flash / SPI2

- External Flash is connected on SPI2:
  - `CS -> PB12`
  - `SCK -> PB13`
  - `MISO -> PB14`
  - `MOSI -> PB15`
- SPI2 is initialized by `MX_SPI2_Init()` and uses HAL SPI.
- SFUD is the active flash access layer.
- UART3 is temporarily used as a direct shell/debug port for flash testing.

## Initialization Flow

1. `usr_main()` calls `sfud_init()`.
2. `sfud_init()` iterates the flash device table from `usr/inc/sfud_cfg.h`.
3. `sfud_spi_port_init()` binds SPI2 as the transport backend.
4. SFUD reads JEDEC ID first.
5. If `SFUD_USING_SFDP` is enabled, SFUD reads SFDP parameters.
6. If SFDP fails, SFUD falls back to `SFUD_FLASH_CHIP_TABLE`.

## Active Device Data

- Device table entry:
  - name: `spi2_flash`
  - SPI name: `SPI2`
- Observed runtime values:
  - JEDEC ID: `20 40 16`
  - Capacity: `4194304` bytes
  - Erase granularity: `4096` bytes
  - write_gran: 256 bytes

## Command Usage

- `flash info`
  - Prints flash name, capacity, JEDEC ID, and erase granularity.
- `flash read <addr> <len>`
  - Reads up to 64 bytes and prints hex data.
- `flash test <addr>`
  - Erases one erase unit at `<addr>`, writes a fixed pattern, reads it back, and verifies the result.
  - `<addr>` must be nonzero and aligned to `erase_gran`.

## Verification Notes

- `flash info` output must match the probed device parameters above.
- `flash test 0x1000` passed on COM9 during validation.
- Readback from `0x1000` returned:
  - `53 46 55 44 2D 54 45 53 54 00 12 34 56 78 AA 55`
