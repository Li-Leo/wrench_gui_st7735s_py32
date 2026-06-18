# SFUD 外部 Flash 数据记录系统使用说明

## 功能概览

数据记录系统基于 SPI2 外部 Flash 和 SFUD 实现，源码位于：

- `usr/inc/data_log.h`
- `usr/src/data_log.c`

每条记录包含：

- `tick`: 写入时的 `HAL_GetTick()`。
- `target_torque`: 目标扭矩，`int32_t`。
- `current_torque`: 当前扭矩，`int32_t`。
- `record_no`: 当前记录编号，从 1 开始。

当前日志区使用整颗外部 Flash：

- Flash 容量：`4194304` bytes。
- 擦除粒度：`4096` bytes。
- 每条记录占用：`32` bytes。
- 最大记录数：`131072` 条。

写满后不会覆盖旧记录，写入接口会返回 `DATA_LOG_FULL`。

## 初始化

系统启动时已在 `usr_main()` 中调用：

```c
wl_init();
sfud_init();
data_log_init();
```

`data_log_init()` 必须在 `sfud_init()` 之后调用。初始化时会扫描已有日志：

- 遇到有效记录：恢复记录数量和下一个编号。
- 遇到删除标记：跳过。
- 遇到空白记录：停止扫描。
- 遇到垃圾数据：自动擦除整片日志区并重置为空日志。

## C 接口

头文件：

```c
#include "data_log.h"
```

常用 API：

```c
data_log_status_t data_log_init(void);
uint32_t data_log_get_count(void);
uint32_t data_log_get_capacity(void);
data_log_status_t data_log_clear_all(void);
data_log_status_t data_log_delete_last(uint32_t count);
data_log_status_t data_log_write(int32_t target_torque, int32_t current_torque, data_log_record_t *written_record);
data_log_status_t data_log_read(uint32_t index, data_log_record_t *record);
```

调试打印 API：

```c
void data_log_print_info(void);
void data_log_print_record(uint32_t index);
void data_log_print_all(uint32_t max_count);
data_log_status_t data_log_test_write_2000_5ms(void);
```

写入示例：

```c
data_log_record_t record;
data_log_status_t status;

status = data_log_write(1500, 1498, &record);
if (status == DATA_LOG_OK) {
    printf("record no=%lu\n", (unsigned long)record.record_no);
}
```

读取示例：

```c
data_log_record_t record;
data_log_status_t status;

status = data_log_read(0, &record);
if (status == DATA_LOG_OK) {
    printf("no=%lu target=%ld current=%ld\n",
           (unsigned long)record.record_no,
           (long)record.target_torque,
           (long)record.current_torque);
}
```

## 串口调试命令

日志命令在 `usr/src/uart_handle.c` 中实现，命令名为 `log`。

可用命令：

```text
log info
log erase
log write <target> <current>
log read <index>
log list [max]
log del <count>
log test
```

命令说明：

- `log info`: 查看日志状态、记录数、容量、Flash 参数。
- `log erase`: 擦除全部日志。
- `log write <target> <current>`: 写入一条记录。
- `log read <index>`: 读取第 `index` 条记录，`index` 从 0 开始。
- `log list [max]`: 打印记录列表；`max` 省略或为 0 时打印全部。
- `log del <count>`: 删除最新 `count` 条记录。
- `log test`: 擦除后每 5ms 写 1 条，共 2000 条，然后逐条校验。

## 使用 serial_pyserial 手动测试

进入仓库根目录：

```powershell
cd C:\Users\jlli\Desktop\wrench_gui_st7735s_py32
```

查看日志状态：

```powershell
python tools\serial_pyserial\serial_tool.py send --port COM9 --baudrate 115200 --seconds 2 "log info"
```

擦除全部日志：

```powershell
python tools\serial_pyserial\serial_tool.py send --port COM9 --baudrate 115200 --seconds 20 "log erase"
```

写入一条记录：

```powershell
python tools\serial_pyserial\serial_tool.py send --port COM9 --baudrate 115200 --seconds 2 "log write 1500 1498"
```

读取第 0 条记录：

```powershell
python tools\serial_pyserial\serial_tool.py send --port COM9 --baudrate 115200 --seconds 2 "log read 0"
```

列出前 10 条记录：

```powershell
python tools\serial_pyserial\serial_tool.py send --port COM9 --baudrate 115200 --seconds 3 "log list 10"
```

删除最新 1 条记录：

```powershell
python tools\serial_pyserial\serial_tool.py send --port COM9 --baudrate 115200 --seconds 2 "log del 1"
```

运行 2000 条压力测试：

```powershell
python tools\serial_pyserial\serial_tool.py send --port COM9 --baudrate 115200 --seconds 45 "log test"
```

压力测试通过时会输出：

```text
data_log test ok: 2000 records
```

## 已验证结果

在 COM9 上验证通过：

- `log test` 成功写入并校验 2000 条记录。
- `log info` 显示 `count: 2000`、`next_slot: 2000`、`next_record_no: 2001`。
- `log read 0` 返回 `no=1 target=1500 current=1400`。
- `log read 1999` 返回 `no=2000 target=3499 current=3399`。

## 注意事项

- 使用串口工具前，关闭其他串口助手，否则可能出现 `PermissionError: 拒绝访问`。
- `log erase` 会擦除整颗外部 Flash 中的日志区域；当前实现使用整颗外部 Flash。
- `log del <count>` 只标记删除最新记录，不释放物理空间；只有 `log erase` 会释放全部空间。
- 如果修改 `data_log.c` 或 `uart_handle.c`，需要重新编译并下载固件后才能在 COM9 上测试。
