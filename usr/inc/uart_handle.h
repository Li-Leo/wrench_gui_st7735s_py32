#ifndef _UART_HANDLE_H
#define _UART_HANDLE_H

#include "usart.h"
#include "stdint.h"
#include "ring_buffer.h"
#include "string.h"
#include "stdbool.h"
#include <stdlib.h>
#include <ctype.h>


#define DMA_BUFFER_SIZE     512
#define RING_BUFFER_SIZE    1024

#define MAX_CMD_LEN         128
#define MAX_ARGS            8

typedef enum {
    CMD_OK = 0,
    CMD_ERROR_SHELL = -1,
    CMD_EXIT = -2,
    CMD_NOT_FOUND = -3,
    CMD_INVALID_ARGS = -4
} cmd_result_t;

typedef cmd_result_t (*cmd_func_t)(int argc, char* argv[]);

typedef struct {
    const char *name;
    cmd_func_t func;
} shell_cmd_info_t;

cmd_result_t cmd_ip(int argc, char* argv[]);     
cmd_result_t cmd_exit(int argc, char* argv[]);
cmd_result_t cmd_echo(int argc, char* argv[]);
cmd_result_t cmd_history(int argc, char* argv[]);
cmd_result_t cmd_version(int argc, char* argv[]);
cmd_result_t cmd_read(int argc, char* argv[]);
cmd_result_t cmd_write(int argc, char* argv[]);
cmd_result_t cmd_sys_reset(int argc, char* argv[]);
cmd_result_t cmd_torque(int argc, char* argv[]);
cmd_result_t cmd_angle(int argc, char* argv[]);
cmd_result_t cmd_clock(int argc, char* argv[]);
cmd_result_t cmd_show_ip(int argc, char* argv[]);
cmd_result_t cmd_wifi(int argc, char* argv[]);
cmd_result_t cmd_flash(int argc, char* argv[]);
cmd_result_t cmd_log(int argc, char* argv[]);

#define CMD_LIST \
    CMD(ip,      cmd_ip) \
    CMD(exit,    cmd_exit) \
    CMD(history, cmd_history) \
    CMD(ver, cmd_version) \
    CMD(read,    cmd_read) \
    CMD(write,   cmd_write) \
    CMD(reset, cmd_sys_reset) \
    CMD(torque, cmd_torque) \
    CMD(angle, cmd_angle) \
    CMD(clock, cmd_clock) \
    CMD(show_ip, cmd_show_ip) \
    CMD(wifi, cmd_wifi) \
    CMD(flash, cmd_flash) \
    CMD(log, cmd_log)


#define CMD(name, func) {#name, func},

static const shell_cmd_info_t shell_cmds_init[] = {
    CMD_LIST
};

#undef CMD
#define CMD(name, func) +1
#define SHELL_CMD_COUNT (0 CMD_LIST)

typedef struct {
    shell_cmd_info_t commands[SHELL_CMD_COUNT];
    uint8_t cmd_count;
    // Input handle
    char input_buffer[MAX_CMD_LEN];
    int input_pos;
    bool cmd_ready;
    int esc_state;
    int history_select_index;
} shell_context_t;

extern shell_context_t g_shell;
extern ring_buffer_t uart3_ring_buffer;

void uart_handle_init(void);
void hal_uart1_idle_callback(void);
void hal_uart3_idle_callback(void);

void shell_process(shell_context_t* shell);
void shell_debug_process(shell_context_t* shell);
int parse_ip_packet(void);


#endif

/*

[19:44:33.349]发→◇AT+CWMODE=1
□
[19:44:33.378]收←◆
OK

[19:44:38.960]发→◇AT+CIPMODE=1
□
[19:44:38.979]收←◆
OK

[19:44:39.974]发→◇AT+CIPSERVER=1,2345,TCP,2
□
[19:44:40.029]收←◆
OK

[19:44:43.608]发→◇AT+CIPSEND
□
[19:44:43.623]收←◆
OK
>

[19:44:58.819]收←◆
+WFCST:d6:a8:77:18:67:45

[19:45:20.534]收←◆
+STA_CONNECTED:5,10.0.0.101,53868
[19:45:33.725]收←◆
+TRDTS:5,10.0.0.101,53868,3,ver

[19:45:34.339]收←◆
+TRDTS:5,10.0.0.101,53868,3,ver

[19:45:34.579]收←◆
+TRDTS:5,10.0.0.101,53868,3,ver

[19:45:34.767]收←◆
+TRDTS:5,10.0.0.101,53868,3,ver

[19:45:41.778]收←◆
+TRDTS:5,10.0.0.101,53868,3,ver

[19:45:41.963]收←◆
+TRDTS:5,10.0.0.101,53868,3,ver

[19:45:47.830]发→◇1234
□
[19:45:48.993]发→◇1234
□
[19:45:49.219]发→◇1234
□
[19:45:49.423]发→◇1234
□
[19:45:49.626]发→◇1234
□
[19:45:49.833]发→◇1234
□
[19:45:50.019]发→◇1234
□
[19:45:50.245]发→◇1234
□
[19:45:56.271]发→◇1234
□
[19:45:56.473]发→◇1234
□
[19:46:04.891]收←◆
+TRDTS:5,10.0.0.101,53868,9,effective

[19:46:05.301]收←◆
+TRDTS:5,10.0.0.101,53868,9,effective

[19:46:05.536]收←◆
+TRDTS:5,10.0.0.101,53868,9,effective

[19:46:05.691]收←◆
+TRDTS:5,10.0.0.101,53868,9,effective

[19:46:05.850]收←◆
+TRDTS:5,10.0.0.101,53868,9,effective

[19:46:05.991]收←◆
+TRDTS:5,10.0.0.101,53868,9,effective

[19:46:11.671]收←◆
+TRDTS:5,10.0.0.101,53868,8,wdihdhfl

[19:46:12.098]收←◆
+TRDTS:5,10.0.0.101,53868,16,wdihdhflwdihdhfl

[19:46:12.163]收←◆
+TRDTS:5,10.0.0.101,53868,8,wdihdhfl

[19:46:12.344]收←◆
+TRDTS:5,10.0.0.101,53868,8,wdihdhfl

[19:46:12.513]收←◆
+TRDTS:5,10.0.0.101,53868,8,wdihdhfl

[19:46:12.716]收←◆
+TRDTS:5,10.0.0.101,53868,8,wdihdhfl

[19:46:12.895]收←◆
+TRDTS:5,10.0.0.101,53868,16,wdihdhflwdihdhfl

[19:46:18.118]收←◆
+STA_DISCONNECTED:5,10.0.0.101,53868
[19:46:22.111]收←◆
+STA_CONNECTED:5,10.0.0.101,45554
[19:46:22.938]收←◆
+STA_DISCONNECTED:5,10.0.0.101,45554
[19:46:23.505]收←◆
+STA_CONNECTED:5,10.0.0.101,45558
[19:46:25.893]收←◆
+STA_DISCONNECTED:5,10.0.0.101,45558
[19:46:34.394]收←◆
+WFDST:d6:a8:77:18:67:45

[19:46:40.161]收←◆
+WFCST:d6:a8:77:18:67:45

[19:46:55.685]收←◆
+WFDST:d6:a8:77:18:67:45

[19:47:03.308]收←◆
+WFCST:d6:a8:77:18:67:45

[19:47:18.634]收←◆
+WFDST:d6:a8:77:18:67:45

[19:47:22.944]收←◆
+WFCST:d6:a8:77:18:67:45

[19:47:51.455]收←◆
+STA_CONNECTED:5,10.0.0.101,47982
[19:47:53.263]收←◆
+STA_DISCONNECTED:5,10.0.0.101,47982
[19:47:53.905]收←◆
+STA_CONNECTED:5,10.0.0.101,47994
[19:47:54.868]收←◆
+STA_DISCONNECTED:5,10.0.0.101,47994
[19:47:55.424]收←◆
+STA_CONNECTED:5,10.0.0.101,46942
[19:47:55.592]收←◆
+STA_DISCONNECTED:5,10.0.0.101,46942
[19:47:55.787]收←◆
+STA_CONNECTED:5,10.0.0.101,46956
[19:47:55.933]收←◆
+STA_DISCONNECTED:5,10.0.0.101,46956
[19:47:56.440]收←◆
+STA_CONNECTED:5,10.0.0.101,46970
[19:47:56.943]收←◆
+STA_DISCONNECTED:5,10.0.0.101,46970
[19:47:57.496]收←◆
+STA_CONNECTED:5,10.0.0.101,46986
[19:47:57.955]收←◆
+STA_DISCONNECTED:5,10.0.0.101,46986
[19:47:58.560]收←◆
+STA_CONNECTED:5,10.0.0.101,46990
[19:47:59.068]收←◆
+STA_DISCONNECTED:5,10.0.0.101,46990
[19:47:59.824]收←◆
+STA_CONNECTED:5,10.0.0.101,46992
[19:48:00.990]收←◆
+STA_DISCONNECTED:5,10.0.0.101,46992
[19:48:01.398]收←◆
+STA_CONNECTED:5,10.0.0.101,47004
[19:48:01.749]收←◆
+STA_DISCONNECTED:5,10.0.0.101,47004
[19:48:02.272]收←◆
+STA_CONNECTED:5,10.0.0.101,47012
[19:48:02.730]收←◆
+STA_DISCONNECTED:5,10.0.0.101,47012
[19:48:03.201]收←◆
+STA_CONNECTED:5,10.0.0.101,47028
[19:48:03.653]收←◆
+STA_DISCONNECTED:5,10.0.0.101,47028
[19:48:04.237]收←◆
+STA_CONNECTED:5,10.0.0.101,47034
[19:48:11.069]收←◆
+STA_DISCONNECTED:5,10.0.0.101,47034
[19:48:11.264]收←◆
+STA_CONNECTED:5,10.0.0.101,58044
[19:48:11.392]收←◆
+STA_DISCONNECTED:5,10.0.0.101,58044
[19:48:11.566]收←◆
+STA_CONNECTED:5,10.0.0.101,58046
[19:48:11.689]收←◆
+STA_DISCONNECTED:5,10.0.0.101,58046
[19:48:11.838]收←◆
+STA_CONNECTED:5,10.0.0.101,58050
[19:48:11.981]收←◆
+STA_DISCONNECTED:5,10.0.0.101,58050
[19:48:12.158]收←◆
+STA_CONNECTED:5,10.0.0.101,58052
[19:48:12.297]收←◆
+STA_DISCONNECTED:5,10.0.0.101,58052
[19:48:12.458]收←◆
+STA_CONNECTED:5,10.0.0.101,58054
[19:48:12.596]收←◆
+STA_DISCONNECTED:5,10.0.0.101,58054
[19:48:12.764]收←◆
+STA_CONNECTED:5,10.0.0.101,58064
[19:48:19.208]收←◆
+STA_DISCONNECTED:5,10.0.0.101,58064

*/
