#include "main.h"
#include "sta_connected.h"

#define MSG_BUFFER_SIZE 128

typedef enum {
    MSG_TYPE_NONE,
    MSG_TYPE_TRDTS,
    MSG_TYPE_STA_CONNECTED,
    MSG_TYPE_STA_DISCONNECTED
} message_type_t;

typedef enum {
    STATE_WAIT_HEADER,
    STATE_CHECK_TYPE,
    STATE_WAIT_COLON,
    STATE_CONTENT,
} message_state_t;

#define HEADER_PATTERN "\r\n+"
#define TRDTS_PATTERN "TRDTS"
#define STA_CONNECTED_PATTERN "STA_CONNECTED"
#define STA_DISCONNECTED_PATTERN "STA_DISCONNECTED"

// Message buffer structure
typedef struct {
    char buffer[MSG_BUFFER_SIZE];
    uint16_t pos;
    message_state_t state;
    message_type_t type;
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
    .state = STATE_WAIT_HEADER,
    .pos = 0,
    .type = MSG_TYPE_NONE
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

    msg->state = STATE_WAIT_HEADER;
    msg->pos = 0;
    msg->type = MSG_TYPE_NONE;
    msg->buffer[0] = '\0';
}

static bool process_trdts_message(const char* message, uint16_t message_len, char* command_out, size_t command_size)
{
    uint16_t i = 0U;
    uint16_t content_end = 0U;
    uint16_t cmd_start = 0U;
    uint16_t cmd_len = 0U;

    if (!message || !command_out || command_size == 0U) return false;
    if (message_len < 10U) return false;

    // Must be "+TRDTS:...<cmd>\r\n"
    if (strncmp(message, "+TRDTS:", 7) != 0) return false;
    if (!(message[message_len - 2U] == '\r' && message[message_len - 1U] == '\n')) return false;

    content_end = (uint16_t)(message_len - 2U); // exclude "\r\n"

    // Find last comma before "\r\n"
    for (i = content_end; i > 7U; i--) {
        if (message[i - 1U] == ',') {
            cmd_start = i;
            break;
        }
    }
    if (cmd_start == 0U) return false;

    cmd_len = (uint16_t)(content_end - cmd_start);
    if (cmd_len == 0U || cmd_len >= command_size) return false;

    memcpy(command_out, &message[cmd_start], cmd_len);
    command_out[cmd_len] = '\0';

    while (cmd_len > 0U && isspace((unsigned char)command_out[cmd_len - 1U])) {
        command_out[--cmd_len] = '\0';
    }

    return (cmd_len > 0U);
}

/**
 * Process incoming characters one by one using a state machine
 * Handles two types of messages:
 * 1. TRDTS messages: Format "\r\n+TRDTS:xxx,command\r\n"
 * 2. STA_CONNECTED messages: Format "\r\n+STA_CONNECTED:id,ip,port"
 *
 * @param msg: Message buffer structure containing state and content
 * @param ch: Current character to process
 * @param shell: Shell context for command execution
 *
 * State Machine Flow:
 * 1. STATE_WAIT_HEADER: Wait for "\r\n+" sequence
 * 2. STATE_CHECK_TYPE: Determine message type (TRDTS or STA_CONNECTED)
 * 3. STATE_WAIT_COLON: Wait for ":" after message type
 * 4. STATE_CONTENT: Process message content based on type
 */
static void process_message_char(message_buffer_t *msg, char ch, shell_context_t* shell)
{
    char command_buffer[MAX_CMD_LEN];
    int comma_count = 0;
    if (msg == NULL) return;

    // Strong overflow guard: reset parser state when frame exceeds buffer
    if (msg->pos >= MSG_BUFFER_SIZE - 1U) {
        reset_message_buffer(msg);
    }

    // Save character to buffer and ensure null termination
    if (msg->pos < MSG_BUFFER_SIZE - 1U) {
        msg->buffer[msg->pos++] = ch;
        msg->buffer[msg->pos] = '\0';
    } else {
        reset_message_buffer(msg);
        return;
    }

    // State machine processing
    switch (msg->state) {
        case STATE_WAIT_HEADER:
            // Look for the header sequence "\r\n+"
            // Need at least 3 characters to check for the pattern
            if (msg->pos >= 3) {
                if (msg->buffer[msg->pos-3] == '\r' && 
                    msg->buffer[msg->pos-2] == '\n' && 
                    msg->buffer[msg->pos-1] == '+') {
                    // Header found, transition to type checking
                    msg->state = STATE_CHECK_TYPE;
                    msg->type = MSG_TYPE_NONE;

                    // Reset buffer to start with '+', discarding previous content
                    msg->buffer[0] = '+';
                    msg->pos = 1;
                    msg->buffer[1] = '\0';
                }
            }
            break;
            
        case STATE_CHECK_TYPE:
            // Parse type using prefix checks (lighter and deterministic)
            if (msg->pos >= 6U && strncmp(msg->buffer, "+TRDTS", 6) == 0) {
                msg->type = MSG_TYPE_TRDTS;
                msg->state = STATE_WAIT_COLON;
            }
            else if (strstr(msg->buffer, STA_CONNECTED_PATTERN) != NULL) {
                // STA_CONNECTED message detected
                msg->type = MSG_TYPE_STA_CONNECTED;
                msg->state = STATE_WAIT_COLON;
            } else if (strstr(msg->buffer, STA_DISCONNECTED_PATTERN) != NULL) {
                // STA_DISCONNECTED message detected
                msg->type = MSG_TYPE_STA_DISCONNECTED;
                msg->state = STATE_WAIT_COLON;
            }
            else if (msg->pos > 20U) {
                reset_message_buffer(msg);
            }
            break;
            
        case STATE_WAIT_COLON:
            // Wait for the ':' character after message type
            if (ch == ':') {
                // Found colon, start receiving content
                msg->state = STATE_CONTENT;
            } else {
                // Invalid format, reset state machine
                reset_message_buffer(msg);
            }
            break;
            
        case STATE_CONTENT:
            // Process content based on message type
            switch (msg->type) {
                case MSG_TYPE_TRDTS:
                    // TRDTS messages end with \r\n
                    if (ch == '\n' && msg->pos >= 2U && msg->buffer[msg->pos - 2U] == '\r') {
                        // Ensure buffer is null-terminated
                        msg->buffer[msg->pos] = '\0';

                        // Extract and execute the command from TRDTS message
                        if (process_trdts_message(msg->buffer, msg->pos, command_buffer, sizeof(command_buffer))) {
                            (void)shell_execute(shell, command_buffer);
                        }
                        
                        // Reset state machine for next message
                        reset_message_buffer(msg);
                    } else if (msg->pos >= MSG_BUFFER_SIZE - 2U) {
                        // Prevent parser lockup on incomplete/invalid long frames
                        reset_message_buffer(msg);
                    }
                    break;
                    
                case MSG_TYPE_STA_CONNECTED:
                    // Count commas to check message format (need 2 commas for id,ip,port)
                    
                    for (int i = 0; i < msg->pos; i++) {
                        if (msg->buffer[i] == ',') {
                            comma_count++;
                        }
                    }
                    
                    // Check if we have enough data for a complete message:
                    // 1. At least 2 commas (separating id,ip,port)
                    // 2. Minimum length for a valid message
                    if (comma_count >= 2 && msg->pos >= 20) {
                        char *last_comma = strrchr(msg->buffer, ',');
                        if (last_comma != NULL) {
                            char *second_last_comma = NULL;
                            
                            *last_comma = '\0';
                            second_last_comma = strrchr(msg->buffer, ',');
                            *last_comma = ',';
                            
                            if (second_last_comma != NULL) {
                                int port_len = 0;
                                bool has_port_end = false;
                                
                                for (char *p = last_comma + 1; *p != '\0'; p++) {
                                    if (isdigit(*p)) {
                                        port_len++;
                                    } else {
                                        has_port_end = true;
                                        break;
                                    }
                                }
                                
                                if (port_len > 0 && has_port_end) {
                                    // set_wifi_status_client_connected();
                                    // printf("Processing STA_CONNECTED message: %s\n", msg->buffer);
                                    
                                    if (process_sta_connected_message(msg->buffer)) {
                                        // printf("STA_CONNECTED message processed successfully\n");
                                    } else {
                                        // printf("Failed to process STA_CONNECTED message\n");
                                    }
                                    
                                    // Reset state
                                    reset_message_buffer(msg);
                                }
                            }
                        }
                    }
                    
                    if (msg->pos >= MSG_BUFFER_SIZE - 2) {  // Use defined constant instead of sizeof
                        printf("STA_CONNECTED message too long, discarding\n");
                        reset_message_buffer(msg);
                    }
                    break;
                    
                case MSG_TYPE_STA_DISCONNECTED:
                    // set_wifi_status_client_disconnected();
                    // printf(" STA_DISCONNECTED message: %s\n", msg->buffer);
                    // Reset state machine for next message
                    reset_message_buffer(msg);
                    break;

                default:
                    break;
            }
            break;
    }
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

static void dma_uart_process(uart_manager_t *uart_mgr)
{
    if (uart_mgr == NULL || uart_mgr->huart == NULL) return;

    uint32_t dma_pos = DMA_BUFFER_SIZE - __HAL_DMA_GET_COUNTER(uart_mgr->huart->hdmarx);

    if (dma_pos == uart_mgr->prev_dma_pos) {
        return; // no new data
    }

    if (dma_pos > uart_mgr->prev_dma_pos) {
        // linear copy
        if (ring_buffer_write(&uart_mgr->ring_buffer, 
                            &uart_mgr->dma_rx_buffer[uart_mgr->prev_dma_pos], 
                            dma_pos - uart_mgr->prev_dma_pos) != 0) {
            ;
        }
    } else {
        // wrapped around
        if (ring_buffer_write(&uart_mgr->ring_buffer, 
                            &uart_mgr->dma_rx_buffer[uart_mgr->prev_dma_pos], 
                            DMA_BUFFER_SIZE - uart_mgr->prev_dma_pos) != 0) {
            ;
        }
        if (ring_buffer_write(&uart_mgr->ring_buffer, 
                            &uart_mgr->dma_rx_buffer[0], 
                            dma_pos) != 0) {
            ;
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

    if (argc == 2) {
        if (strcmp(argv[1], "1") == 0)
            set_wifi_status_client_connected();
        else if (strcmp(argv[1], "0") == 0)
            set_wifi_status_client_disconnected();
    } else {
        return CMD_INVALID_ARGS;
    }

    return CMD_OK;
}


