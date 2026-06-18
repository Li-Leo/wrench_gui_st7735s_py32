#include "main.h"
#include "sta_connected.h"
#include "sfud.h"

#define MSG_BUFFER_SIZE 256

// Message buffer structure
typedef struct {
    char buffer[MSG_BUFFER_SIZE];
    uint16_t pos;
} message_buffer_t;

// UART manager structure
typedef struct {
    uint8_t dma_rx_buffer[DMA_BUFFER_SIZE];
    uint32_t prev_dma_pos;
    uint8_t ring_buffer_data[RING_BUFFER_SIZE];
    ring_buffer_t ring_buffer;
    UART_HandleTypeDef *huart;
} uart_manager_t;

static uart_manager_t uart1_manager = {
    .prev_dma_pos = 0,
    .huart = &huart1
};

static uart_manager_t uart3_manager = {
    .prev_dma_pos = 0,
    .huart = &huart3
};

static message_buffer_t msg_buffer = {
    .pos = 0
};

// shell instance
shell_context_t g_shell;

void str_tolower(char* str)
{
    if (str == NULL) return;
    for (char* p = str; *p; p++) {
        *p = tolower((unsigned char)*p);
    }
}

void str_trim(char* str) {
    if (str == NULL) return;

    char* start = str;
    while (isspace((unsigned char)*start)) start++;

    char* end = str + strlen(str) - 1;
    while (end > start && isspace((unsigned char)*end)) end--;

    // copy the trimmed string to the beginning of the buffer
    memmove(str, start, end - start + 1);
    str[end - start + 1] = '\0';
}

int parse_args(char* cmd_line, char* argv[], int max_args)
{
    if (cmd_line == NULL || argv == NULL || max_args <= 0) return 0;

    int argc = 0;
    char* token = strtok(cmd_line, " \t");

    while (token != NULL && argc < max_args) {
        argv[argc++] = token;
        token = strtok(NULL, " \t");
    }

    return argc;
}

int str_to_int(const char* str, int* value)
{
    if (str == NULL || value == NULL) return -1;

    char* endptr;
    long result;

    if (strncmp(str, "0x", 2) == 0 || strncmp(str, "0X", 2) == 0) {
        result = strtol(str, &endptr, 16);
    } else {
        result = strtol(str, &endptr, 10);
    }

    if (*endptr != '\0') {
        return -1; // Conversion failed
    }

    *value = (int)result;
    return 0;
}

shell_cmd_info_t* shell_find_cmd(shell_context_t* shell, const char* name)
{
    if (name == NULL) return NULL;

    for (int i = 0; i < shell->cmd_count; i++) {
        if (shell->commands[i].name != NULL && strcmp(shell->commands[i].name, name) == 0) {
            return &shell->commands[i];
        }
    }
    return NULL;
}


cmd_result_t shell_execute(shell_context_t* shell, const char* cmd_line)
{
    if (cmd_line == NULL) return CMD_ERROR_SHELL;

    char cmd_copy[MAX_CMD_LEN];
    char* argv[MAX_ARGS];
    int argc;

    strncpy(cmd_copy, cmd_line, sizeof(cmd_copy) - 1);
    cmd_copy[sizeof(cmd_copy) - 1] = '\0';

    str_trim(cmd_copy);

    if (strlen(cmd_copy) == 0) {
        return CMD_OK;
    }

    argc = parse_args(cmd_copy, argv, MAX_ARGS);
    if (argc == 0) {
        return CMD_OK;
    }

    str_tolower(argv[0]);

    shell_cmd_info_t* cmd = shell_find_cmd(shell, argv[0]);
    if (cmd == NULL) {
        // printf("command '%s' not found\n", argv[0]);
        return CMD_NOT_FOUND;
    }

    return cmd->func(argc, argv);
}

void shell_input_char(shell_context_t* shell, char c)
{
    if (shell == NULL) return;

    if (c == '\r' || c == '\n') {
        if (shell->input_pos > 0) {
            shell->input_buffer[shell->input_pos] = '\0';
            shell->cmd_ready = true;
        }

    } else if (shell->input_pos < MAX_CMD_LEN - 1) {
        shell->input_buffer[shell->input_pos++] = c;
    }
}

static void reset_message_buffer(message_buffer_t *msg)
{
    if (msg == NULL) return;

    msg->pos = 0;
    msg->buffer[0] = '\0';
}

static bool uart_ring_write_checked(uart_manager_t *uart_mgr, const uint8_t *data, size_t len)
{
    size_t written;

    if (uart_mgr == NULL || data == NULL) return false;
    if (len == 0U) return true;

    written = ring_buffer_write(&uart_mgr->ring_buffer, data, len);
    if (written != len) {
        ring_buffer_clear(&uart_mgr->ring_buffer);
        reset_message_buffer(&msg_buffer);
        return false;
    }

    return true;
}

static bool process_trdtc_message(const char* message, uint16_t message_len, char* command_out, size_t command_size)
{
    uint16_t i = 0U;
    uint16_t cmd_start = 0U;
    uint16_t cmd_len = 0U;

    if (!message || !command_out || command_size == 0U) return false;
    if (message_len < 11U) return false;

    if (strncmp(message, "+TRDTC:", 7) != 0 && strncmp(message, "+TRDTS:", 7) != 0) return false;

    // The user payload starts after the final comma.
    for (i = message_len; i > 7U; i--) {
        if (message[i - 1U] == ',') {
            cmd_start = i;
            break;
        }
    }
    if (cmd_start == 0U) return false;

    cmd_len = (uint16_t)(message_len - cmd_start);
    if (cmd_len == 0U || cmd_len >= command_size) return false;

    memcpy(command_out, &message[cmd_start], cmd_len);
    command_out[cmd_len] = '\0';

    while (cmd_len > 0U && isspace((unsigned char)command_out[cmd_len - 1U])) {
        command_out[--cmd_len] = '\0';
    }

    return (cmd_len > 0U);
}

static bool process_cwlap_message(const char* message, uint16_t message_len, char* ssid_out, size_t ssid_size)
{
    const char *first_comma;
    const char *second_comma;
    const char *ssid_start;
    uint16_t ssid_len;

    if (!message || !ssid_out || ssid_size == 0U) return false;
    if (message_len < 10U) return false;
    if (strncmp(message, "+CWLAP:", 7) != 0) return false;

    first_comma = strchr(message, ',');
    if (first_comma == NULL) return false;

    ssid_start = first_comma + 1;
    second_comma = strchr(ssid_start, ',');
    if (second_comma == NULL || second_comma <= ssid_start) return false;

    if (*ssid_start == '"' && second_comma > ssid_start + 1 && *(second_comma - 1) == '"') {
        ssid_start++;
        second_comma--;
    }

    ssid_len = (uint16_t)(second_comma - ssid_start);
    if (ssid_len == 0U) return false;
    if (ssid_len >= ssid_size) {
        return false;
    }

    memcpy(ssid_out, ssid_start, ssid_len);
    ssid_out[ssid_len] = '\0';
    return true;
}

static void process_cwjap_message(const char* message)
{
    if (message == NULL) return;
    if (strncmp(message, "+CWJAP:", 7) != 0) return;
}

static bool process_cipsta_message(const char* message, uint16_t message_len,
                                   char* field_out, size_t field_size,
                                   char* value_out, size_t value_size)
{
    const char *field_start;
    const char *field_end;
    const char *value_start;
    const char *value_end;
    uint16_t field_len;
    uint16_t value_len;

    if (!message || !field_out || !value_out || field_size == 0U || value_size == 0U) {
        return false;
    }
    if (message_len < 13U) return false;
    if (strncmp(message, "+CIPSTA:", 8) != 0) return false;

    field_start = message + 8;
    field_end = strchr(field_start, ':');
    if (field_end == NULL || field_end <= field_start) return false;

    value_start = field_end + 1;
    value_end = message + message_len;
    if (value_end == NULL || value_end <= value_start) return false;

    field_len = (uint16_t)(field_end - field_start);
    value_len = (uint16_t)(value_end - value_start);
    if (field_len >= field_size || value_len >= value_size) return false;

    memcpy(field_out, field_start, field_len);
    field_out[field_len] = '\0';
    memcpy(value_out, value_start, value_len);
    value_out[value_len] = '\0';

    return true;
}

static void process_uart_line(char *line, shell_context_t* shell)
{
    char command_buffer[MAX_CMD_LEN];
    uint16_t line_len;

    if (line == NULL || shell == NULL) {
        return;
    }

    while (*line == ' ' || *line == '\t') {
        line++;
    }
    line_len = (uint16_t)strlen(line);
    while (line_len > 0U && (line[line_len - 1U] == ' ' || line[line_len - 1U] == '\t')) {
        line[--line_len] = '\0';
    }

    if (line_len == 0U || line[0] == '>') {
        return;
    }
    if (strcmp(line, "OK") == 0) {
        wifi_handle_at_ok();
        return;
    }
    if (strcmp(line, "ERROR") == 0 || strncmp(line, "ERROR=", 6) == 0) {
        wifi_handle_at_error();
        return;
    }

    if (strncmp(line, "+TRDTC:", 7) == 0 || strncmp(line, "+TRDTS:", 7) == 0) {
        if (process_trdtc_message(line, line_len, command_buffer, sizeof(command_buffer))) {
            (void)shell_execute(shell, command_buffer);
        }
        return;
    }

    if (strncmp(line, "+CWLAP:", 7) == 0) {
        char ssid[33];

        if (process_cwlap_message(line, line_len, ssid, sizeof(ssid))) {
            ui_wifi_ap_add_ap(ssid);
        }
        return;
    }

    if (strncmp(line, "+CWJAP:", 7) == 0) {
        process_cwjap_message(line);
        return;
    }

    if (strncmp(line, "+CIPSTART:", 10) == 0) {
        wifi_handle_cipstart_line(line);
        return;
    }

    if (strcmp(line, "CLOSED") == 0) {
        wifi_handle_closed_line();
        return;
    }

    if (strncmp(line, "+CIPSTA:", 8) == 0) {
        char field[8];
        char value[16];

        if (process_cipsta_message(line, line_len, field, sizeof(field), value, sizeof(value))) {
            ui_wifi_status_set_field(field, value);
        }
        return;
    }

    if (strncmp(line, "+STA_CONNECTED:", 15) == 0 ||
        strncmp(line, "+STA_DISCONNECTED:", 18) == 0) {
        return;
    }
}

static void process_message_char(message_buffer_t *msg, char ch, shell_context_t* shell)
{
    if (msg == NULL) return;

    if (ch == '\r' || ch == '\n') {
        if (msg->pos > 0U) {
            msg->buffer[msg->pos] = '\0';
            process_uart_line(msg->buffer, shell);
            reset_message_buffer(msg);
        }
        return;
    }

    if (msg->pos == 1U && msg->buffer[0] == '>' && ch == '+') {
        reset_message_buffer(msg);
    }

    if (msg->pos >= MSG_BUFFER_SIZE - 1U) {
        reset_message_buffer(msg);
        return;
    }

    msg->buffer[msg->pos++] = ch;
    msg->buffer[msg->pos] = '\0';
}

void shell_process(shell_context_t* shell)
{
    char ch;
    
    if (shell == NULL) return;

    while (ring_buffer_available_read(&uart3_manager.ring_buffer) > 0) {
        if (ring_buffer_read(&uart3_manager.ring_buffer, &ch, 1) > 0) {
            process_message_char(&msg_buffer, ch, shell);
        }
            
        // Normal shell processing
        // shell_input_char(shell, ch);
        // if (shell->cmd_ready) {
        //     // Execute command
        //     cmd_result_t result = shell_execute(shell, shell->input_buffer);
            
        //     // Reset input buffer and state
        //     memset(shell->input_buffer, 0, sizeof(shell->input_buffer));
        //     shell->input_pos = 0;
        //     shell->cmd_ready = false;
        // }
    }
}

void shell_debug_process(shell_context_t* shell)
{
    char ch;

    if (shell == NULL) return;

    while (ring_buffer_available_read(&uart3_manager.ring_buffer) > 0) {
        if (ring_buffer_read(&uart3_manager.ring_buffer, &ch, 1) > 0) {
            shell_input_char(shell, ch);
        }

        if (shell->cmd_ready) {
            cmd_result_t result = shell_execute(shell, shell->input_buffer);

            if (result == CMD_NOT_FOUND) {
                printf("cmd not found: %s\n", shell->input_buffer);
            } else if (result == CMD_INVALID_ARGS) {
                printf("invalid args\n");
            } else if (result != CMD_OK) {
                printf("cmd error: %d\n", result);
            }

            memset(shell->input_buffer, 0, sizeof(shell->input_buffer));
            shell->input_pos = 0;
            shell->cmd_ready = false;
        }
    }
}

static void dma_uart_process(uart_manager_t *uart_mgr)
{
    if (uart_mgr == NULL || uart_mgr->huart == NULL) return;

    uint32_t dma_pos = DMA_BUFFER_SIZE - __HAL_DMA_GET_COUNTER(uart_mgr->huart->hdmarx);

    if (dma_pos == uart_mgr->prev_dma_pos) {
        return; // no new data
    }

    if (dma_pos > uart_mgr->prev_dma_pos) {
        // linear copy
        if (!uart_ring_write_checked(uart_mgr,
                                     &uart_mgr->dma_rx_buffer[uart_mgr->prev_dma_pos],
                                     dma_pos - uart_mgr->prev_dma_pos)) {
            uart_mgr->prev_dma_pos = dma_pos;
            return;
        }
    } else {
        // wrapped around
        if (!uart_ring_write_checked(uart_mgr,
                                     &uart_mgr->dma_rx_buffer[uart_mgr->prev_dma_pos],
                                     DMA_BUFFER_SIZE - uart_mgr->prev_dma_pos)) {
            uart_mgr->prev_dma_pos = dma_pos;
            return;
        }
        if (!uart_ring_write_checked(uart_mgr,
                                     &uart_mgr->dma_rx_buffer[0],
                                     dma_pos)) {
            uart_mgr->prev_dma_pos = dma_pos;
            return;
        }
    }

    uart_mgr->prev_dma_pos = dma_pos;
}


// HAL UART idle callback
static void hal_uart_idle_callback(uart_manager_t *uart_mgr)
{
    if (uart_mgr == NULL || uart_mgr->huart == NULL) return;

    if (__HAL_UART_GET_FLAG(uart_mgr->huart, UART_FLAG_IDLE) != RESET) {
        __HAL_UART_CLEAR_IDLEFLAG(uart_mgr->huart);
        dma_uart_process(uart_mgr);
    }
}

void hal_uart1_idle_callback(void)
{
    hal_uart_idle_callback(&uart1_manager);
}

void hal_uart3_idle_callback(void)
{
    hal_uart_idle_callback(&uart3_manager);
}

static void uart_manager_init(uart_manager_t *uart_mgr)
{
    if (uart_mgr == NULL || uart_mgr->huart == NULL) return;

    ring_buffer_init(&uart_mgr->ring_buffer, 
                    uart_mgr->ring_buffer_data, 
                    sizeof(uart_mgr->ring_buffer_data));

    __HAL_UART_ENABLE_IT(uart_mgr->huart, UART_IT_IDLE);
    HAL_UART_Receive_DMA(uart_mgr->huart, 
                         uart_mgr->dma_rx_buffer, 
                         DMA_BUFFER_SIZE);
}

void uart_handle_init(void)
{
    // init UART1 UART3 manager
    uart_manager_init(&uart1_manager);
    uart_manager_init(&uart3_manager);

    memset(&g_shell, 0, sizeof(shell_context_t));
    g_shell.cmd_count = SHELL_CMD_COUNT;
    memcpy(g_shell.commands, shell_cmds_init, sizeof(shell_cmds_init));
}
// user commands implementation
cmd_result_t cmd_ip(int argc, char* argv[])
{
    if (argc < 2) {
        return CMD_INVALID_ARGS;
    }

    if (argc == 2) {
        ui_wifi_set_ip((const char *)argv[1]);
        HAL_UART_Transmit_DMA(&huart3, (uint8_t *)"ip ok\n", strlen("ip ok\n"));
        HAL_Delay(20);
        HAL_UART_Transmit_DMA(&huart3, (uint8_t *)"ip ok\n", strlen("ip ok\n"));
        HAL_Delay(20);
        HAL_UART_Transmit_DMA(&huart3, (uint8_t *)"ip ok\n", strlen("ip ok\n"));
        HAL_Delay(20);
    } else {
        return CMD_INVALID_ARGS;
    }

    return CMD_OK;
}

cmd_result_t cmd_exit(int argc, char* argv[]) {
    printf("exit\n");
    return CMD_OK;
}

cmd_result_t cmd_echo(int argc, char* argv[]) {
    printf("echo: %s\n", argv[1]);
    return CMD_OK;
}

cmd_result_t cmd_history(int argc, char* argv[]) {
    return CMD_OK;
}

cmd_result_t cmd_version(int argc, char* argv[]) {
    printf("v1.2.3\n");
    return CMD_OK;
}
cmd_result_t cmd_read(int argc, char* argv[]) {
    int16_t test_data[] = {0x4142, 0x4344, 0x4546, 0x4748, 0x494a, 0x494b, 0x494c, 0x494d, 0x494e, 0x494f};
    uint16_t test_len = (uint16_t)(sizeof(test_data) / sizeof(test_data[0]));
    uint16_t written = 0U;
    HAL_StatusTypeDef tx_ret = HAL_ERROR;

    (void)argc;
    (void)argv;

    written = wifi_i16_ring_buffer_write(test_data, test_len);
    tx_ret = wifi_i16_ring_buffer_send_pending_uart3();

    // printf("cmd_read: write=%u/%u, used=%u, free=%u, tx=%d\n",
    //        written,
    //        test_len,
    //        wifi_i16_ring_buffer_get_used(),
    //        wifi_i16_ring_buffer_get_free(),
    //        tx_ret);

    if ((written == 0U) || (tx_ret != HAL_OK)) {
        return CMD_ERROR_SHELL;
    }

    return CMD_OK;
}

cmd_result_t cmd_write(int argc, char* argv[]) {
    printf("write\n");
    return CMD_OK;
}

cmd_result_t cmd_sys_reset(int argc, char* argv[]) {
    NVIC_SystemReset();
    return CMD_OK;
}

cmd_result_t cmd_torque(int argc, char* argv[]) {
    if (argc < 2) {
        return CMD_INVALID_ARGS;
    }

    if (argc == 2) {
        set_torque_value(atoi(argv[1]));
        printf("torque set to %s\n", argv[1]);
    } else {
        return CMD_INVALID_ARGS;
    }

    return CMD_OK;
}

cmd_result_t cmd_angle(int argc, char* argv[]) {
    if (argc < 2) {
        return CMD_INVALID_ARGS;
    }

    if (argc == 2) {
        set_angle_value(atoi(argv[1]));
        printf("angle set to %d\n", atoi(argv[1]));
    } else {
        return CMD_INVALID_ARGS;
    }

    return CMD_OK;
}

cmd_result_t cmd_clock(int argc, char* argv[]) {
    if (argc < 2) {
        return CMD_INVALID_ARGS;
    }

    if (argc == 2) {
        set_clock_direction(atoi(argv[1]));
    } else {
        return CMD_INVALID_ARGS;
    }

    return CMD_OK;
}

cmd_result_t cmd_show_ip(int argc, char* argv[]) {
    print_connected_ip();
    return CMD_OK;
}

cmd_result_t cmd_wifi(int argc, char* argv[]) {
    if (argc < 2) {
        return CMD_INVALID_ARGS;
    }

    // if (argc == 2) {
    //     if (strcmp(argv[1], "1") == 0)
    //         set_wifi_status_client_connected();
    //     else if (strcmp(argv[1], "0") == 0)
    //         set_wifi_status_client_disconnected();
    // } else {
    //     return CMD_INVALID_ARGS;
    // }

    return CMD_OK;
}

static bool shell_parse_u32(const char *text, uint32_t *value)
{
    char *endptr;
    unsigned long parsed;

    if (text == NULL || value == NULL) {
        return false;
    }

    parsed = strtoul(text, &endptr, 0);
    if (*text == '\0' || *endptr != '\0') {
        return false;
    }

    *value = (uint32_t)parsed;
    return true;
}

static sfud_flash *shell_get_flash(void)
{
    sfud_flash *flash = sfud_get_device(SFUD_SPI2_FLASH_INDEX);

    if (flash == NULL || !flash->init_ok) {
        printf("flash not ready\n");
        return NULL;
    }

    return flash;
}

static void shell_print_hex(const uint8_t *data, uint32_t addr, size_t len)
{
    size_t i;

    for (i = 0; i < len; i++) {
        if ((i % 16U) == 0U) {
            printf("%08lX:", (unsigned long)(addr + i));
        }
        printf(" %02X", data[i]);
        if ((i % 16U) == 15U || i == len - 1U) {
            printf("\n");
        }
    }
}

static const char *shell_data_log_status_text(data_log_status_t status)
{
    switch (status) {
    case DATA_LOG_OK:
        return "ok";
    case DATA_LOG_ERROR:
        return "error";
    case DATA_LOG_FULL:
        return "full";
    case DATA_LOG_NOT_FOUND:
        return "not_found";
    case DATA_LOG_INVALID_PARAM:
        return "invalid_param";
    case DATA_LOG_NOT_READY:
        return "not_ready";
    default:
        return "unknown";
    }
}

cmd_result_t cmd_log(int argc, char* argv[])
{
    data_log_status_t status;

    if (argc < 2 || argv == NULL) {
        printf("usage: log info|erase|write <target> <current>|read <index>|list [max]|del <count>|test\n");
        return CMD_INVALID_ARGS;
    }

    str_tolower(argv[1]);

    if (strcmp(argv[1], "info") == 0) {
        data_log_print_info();
        return CMD_OK;
    }

    if (strcmp(argv[1], "erase") == 0 || strcmp(argv[1], "clear") == 0) {
        status = data_log_clear_all();
        printf("log erase: %s\n", shell_data_log_status_text(status));
        return (status == DATA_LOG_OK) ? CMD_OK : CMD_ERROR_SHELL;
    }

    if (strcmp(argv[1], "write") == 0) {
        int target;
        int current;
        data_log_record_t record;

        if (argc != 4 || str_to_int(argv[2], &target) != 0 || str_to_int(argv[3], &current) != 0) {
            printf("usage: log write <target> <current>\n");
            return CMD_INVALID_ARGS;
        }

        status = data_log_write((int32_t)target, (int32_t)current, &record);
        if (status != DATA_LOG_OK) {
            printf("log write: %s\n", shell_data_log_status_text(status));
            return CMD_ERROR_SHELL;
        }

        printf("log write ok: no=%lu tick=%lu target=%ld current=%ld\n",
               (unsigned long)record.record_no,
               (unsigned long)record.tick,
               (long)record.target_torque,
               (long)record.current_torque);
        return CMD_OK;
    }

    if (strcmp(argv[1], "read") == 0) {
        uint32_t index;

        if (argc != 3 || !shell_parse_u32(argv[2], &index)) {
            printf("usage: log read <index>\n");
            return CMD_INVALID_ARGS;
        }

        data_log_print_record(index);
        return CMD_OK;
    }

    if (strcmp(argv[1], "list") == 0) {
        uint32_t max_count = 0U;

        if (argc == 3) {
            if (!shell_parse_u32(argv[2], &max_count)) {
                printf("usage: log list [max]\n");
                return CMD_INVALID_ARGS;
            }
        } else if (argc != 2) {
            printf("usage: log list [max]\n");
            return CMD_INVALID_ARGS;
        }

        data_log_print_all(max_count);
        return CMD_OK;
    }

    if (strcmp(argv[1], "del") == 0 || strcmp(argv[1], "delete") == 0) {
        uint32_t count;

        if (argc != 3 || !shell_parse_u32(argv[2], &count)) {
            printf("usage: log del <count>\n");
            return CMD_INVALID_ARGS;
        }

        status = data_log_delete_last(count);
        printf("log del: %s\n", shell_data_log_status_text(status));
        return (status == DATA_LOG_OK) ? CMD_OK : CMD_ERROR_SHELL;
    }

    if (strcmp(argv[1], "test") == 0) {
        if (argc != 2) {
            printf("usage: log test\n");
            return CMD_INVALID_ARGS;
        }

        status = data_log_test_write_2000_5ms();
        return (status == DATA_LOG_OK) ? CMD_OK : CMD_ERROR_SHELL;
    }

    printf("usage: log info|erase|write <target> <current>|read <index>|list [max]|del <count>|test\n");
    return CMD_INVALID_ARGS;
}

cmd_result_t cmd_flash(int argc, char* argv[])
{
    sfud_flash *flash;

    if (argc < 2 || argv == NULL) {
        printf("usage: flash info|read <addr> <len>|erase <addr>|test <addr>\n");
        return CMD_INVALID_ARGS;
    }

    flash = shell_get_flash();
    if (flash == NULL) {
        return CMD_ERROR_SHELL;
    }

    str_tolower(argv[1]);

    if (strcmp(argv[1], "info") == 0) {
        printf("flash: %s\n", flash->name ? flash->name : "unknown");
        printf("capacity: %lu bytes\n", (unsigned long)flash->chip.capacity);
        printf("jedec: %02X %02X %02X\n",
               flash->chip.mf_id,
               flash->chip.type_id,
               flash->chip.capacity_id);
        printf("erase_gran: %lu\n", (unsigned long)flash->chip.erase_gran);
        return CMD_OK;
    }

    if (strcmp(argv[1], "read") == 0) {
        uint32_t addr;
        uint32_t len;
        uint8_t data[64];
        sfud_err err;

        if (argc != 4 ||
            !shell_parse_u32(argv[2], &addr) ||
            !shell_parse_u32(argv[3], &len) ||
            len == 0U || len > sizeof(data)) {
            printf("usage: flash read <addr> <len <= 64>\n");
            return CMD_INVALID_ARGS;
        }

        err = sfud_read(flash, addr, len, data);
        if (err != SFUD_SUCCESS) {
            printf("flash read error: %d\n", err);
            return CMD_ERROR_SHELL;
        }

        shell_print_hex(data, addr, len);
        return CMD_OK;
    }

    if (strcmp(argv[1], "erase") == 0) {
        uint32_t addr;
        sfud_err err;

        if (argc != 3 || !shell_parse_u32(argv[2], &addr) || addr == 0U) {
            printf("usage: flash erase <nonzero addr>\n");
            return CMD_INVALID_ARGS;
        }
        if (flash->chip.erase_gran == 0U || (addr % flash->chip.erase_gran) != 0U) {
            printf("addr must align to erase_gran %lu\n", (unsigned long)flash->chip.erase_gran);
            return CMD_INVALID_ARGS;
        }

        err = sfud_erase(flash, addr, flash->chip.erase_gran);
        if (err != SFUD_SUCCESS) {
            printf("flash erase error: %d\n", err);
            return CMD_ERROR_SHELL;
        }

        printf("flash erase ok\n");
        return CMD_OK;
    }

    if (strcmp(argv[1], "test") == 0) {
        uint32_t addr;
        uint8_t write_data[16] = {
            0x53, 0x46, 0x55, 0x44, 0x2D, 0x54, 0x45, 0x53,
            0x54, 0x00, 0x12, 0x34, 0x56, 0x78, 0xAA, 0x55
        };
        uint8_t read_data[sizeof(write_data)];
        sfud_err err;

        if (argc != 3 || !shell_parse_u32(argv[2], &addr) || addr == 0U) {
            printf("usage: flash test <nonzero addr>\n");
            return CMD_INVALID_ARGS;
        }
        if (flash->chip.erase_gran == 0U || (addr % flash->chip.erase_gran) != 0U) {
            printf("addr must align to erase_gran %lu\n", (unsigned long)flash->chip.erase_gran);
            return CMD_INVALID_ARGS;
        }

        err = sfud_erase(flash, addr, flash->chip.erase_gran);
        if (err != SFUD_SUCCESS) {
            printf("flash erase error: %d\n", err);
            return CMD_ERROR_SHELL;
        }

        err = sfud_write(flash, addr, sizeof(write_data), write_data);
        if (err != SFUD_SUCCESS) {
            printf("flash write error: %d\n", err);
            return CMD_ERROR_SHELL;
        }

        memset(read_data, 0, sizeof(read_data));
        err = sfud_read(flash, addr, sizeof(read_data), read_data);
        if (err != SFUD_SUCCESS) {
            printf("flash verify read error: %d\n", err);
            return CMD_ERROR_SHELL;
        }

        if (memcmp(write_data, read_data, sizeof(write_data)) != 0) {
            printf("flash verify failed\n");
            shell_print_hex(read_data, addr, sizeof(read_data));
            return CMD_ERROR_SHELL;
        }

        printf("flash test ok\n");
        return CMD_OK;
    }

    printf("usage: flash info|read <addr> <len>|erase <addr>|test <addr>\n");
    return CMD_INVALID_ARGS;
}
