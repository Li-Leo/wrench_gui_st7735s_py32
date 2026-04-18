#ifndef _UART_HANDLE_H
#define _UART_HANDLE_H

#include "usart.h"
#include "stdint.h"
#include "ring_buffer.h"
#include "string.h"
#include "stdbool.h"
#include <stdlib.h>
#include <ctype.h>


#define DMA_BUFFER_SIZE     256
#define RING_BUFFER_SIZE    256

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

#define CMD_LIST \
    CMD(ip,      cmd_ip) \
    CMD(exit,    cmd_exit) \
    CMD(history, cmd_history) \
    CMD(version, cmd_version) \
    CMD(read,    cmd_read) \
    CMD(write,   cmd_write) \
    CMD(reset, cmd_sys_reset) \
    CMD(torque, cmd_torque) \
    CMD(angle, cmd_angle) \
    CMD(clock, cmd_clock) \
    CMD(show_ip, cmd_show_ip) \
    CMD(wifi, cmd_wifi)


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
int parse_ip_packet(void);


#endif

