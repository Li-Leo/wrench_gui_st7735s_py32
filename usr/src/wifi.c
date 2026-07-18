#include "main.h"

// #define WIFI_RX_BUFFER_SIZE 512
// static uint8_t wifi_rx_buffer[WIFI_RX_BUFFER_SIZE];
// static uint16_t wifi_rx_count = 0;
// static uint8_t wifi_rx_temp;

extern multi_timer_t timer_tx_dma_uart;
void dma_uart_tx_timer_callback(multi_timer_t *timer, void *user_data);

#define WIFI_I16_RING_BUFFER_CAPACITY   (2048U)
typedef struct {
    int16_t data[WIFI_I16_RING_BUFFER_CAPACITY];
    uint16_t head;
    uint16_t tail;
    uint16_t used;
} wifi_i16_ring_buffer_t;

static wifi_i16_ring_buffer_t g_wifi_i16_ring_buffer = {0};
static char g_wifi_server_ip[20] = "192.168.001.001";
// static uint16_t g_wifi_server_port = 2345;
// static char g_wifi_cipserver_cmd[40];

// Structure to store parsed data
typedef struct {
    uint16_t data_length;
    char data_content[256];  // Adjust size as needed
} wifi_data_t;

typedef enum {
    WIFI_PENDING_NONE = 0,
    WIFI_PENDING_TCP_CONNECT,
    WIFI_PENDING_TCP_DISCONNECT,
} wifi_pending_action_t;

typedef enum {
    WIFI_QUEUED_NONE = 0,
    WIFI_QUEUED_TCP_CONNECT,
    WIFI_QUEUED_TCP_DISCONNECT,
} wifi_queued_action_t;

static wifi_pending_action_t g_wifi_pending_action = WIFI_PENDING_NONE;
static wifi_queued_action_t g_wifi_queued_action = WIFI_QUEUED_NONE;
static bool g_wifi_pending_cipstart_ok = false;
static bool g_wifi_pending_closed = false;
static bool g_wifi_pending_ok = false;
static bool g_wifi_tcp_connected = false;
static multi_timer_t timer_wifi_tcp_action_timeout;
static multi_timer_t timer_wifi_tcp_retry;
static char g_wifi_connected_ip[20] = "";
static uint16_t g_wifi_connected_port = 0;
static char g_wifi_pending_connect_ip[20] = "";
static uint16_t g_wifi_pending_connect_port = 0;
static char g_wifi_queued_connect_ip[20] = "";
static uint16_t g_wifi_queued_connect_port = 0;

#define WIFI_TCP_ACTION_TIMEOUT_MS 5000U

static void wifi_tcp_action_timeout_callback(multi_timer_t *timer, void *user_data);
static void wifi_tcp_retry_callback(multi_timer_t *timer, void *user_data);
static void wifi_run_queued_action(void);

static void wifi_set_tcp_connected(bool connected)
{
    g_wifi_tcp_connected = connected;
    if (connected) {
        set_wifi_status_client_connected();
    } else {
        set_wifi_status_client_disconnected();
    }
}

static void wifi_clear_pending_action(void)
{
    multi_timer_stop(&timer_wifi_tcp_action_timeout);
    g_wifi_pending_action = WIFI_PENDING_NONE;
    g_wifi_pending_cipstart_ok = false;
    g_wifi_pending_closed = false;
    g_wifi_pending_ok = false;
    g_wifi_pending_connect_ip[0] = '\0';
    g_wifi_pending_connect_port = 0;
}

static void wifi_start_pending_action(wifi_pending_action_t action)
{
    g_wifi_pending_action = action;
    g_wifi_pending_cipstart_ok = false;
    g_wifi_pending_closed = false;
    g_wifi_pending_ok = false;
    multi_timer_start_once(&timer_wifi_tcp_action_timeout,
                           WIFI_TCP_ACTION_TIMEOUT_MS,
                           wifi_tcp_action_timeout_callback,
                           NULL);
}

static void wifi_clear_connected_endpoint(void)
{
    g_wifi_connected_ip[0] = '\0';
    g_wifi_connected_port = 0;
    wifi_set_tcp_connected(false);
}

static bool wifi_tcp_endpoint_equal(const char *ip, uint16_t port)
{
    if (ip == NULL) {
        return false;
    }

    return g_wifi_tcp_connected &&
           g_wifi_connected_port == port &&
           strcmp(g_wifi_connected_ip, ip) == 0;
}

static void wifi_set_pending_connect_endpoint(const char *ip, uint16_t port)
{
    if (ip != NULL) {
        strncpy(g_wifi_pending_connect_ip, ip, sizeof(g_wifi_pending_connect_ip) - 1);
        g_wifi_pending_connect_ip[sizeof(g_wifi_pending_connect_ip) - 1] = '\0';
    } else {
        g_wifi_pending_connect_ip[0] = '\0';
    }

    g_wifi_pending_connect_port = port;
}

static void wifi_queue_connect(const char *ip, uint16_t port)
{
    if (ip == NULL) {
        return;
    }

    strncpy(g_wifi_queued_connect_ip, ip, sizeof(g_wifi_queued_connect_ip) - 1);
    g_wifi_queued_connect_ip[sizeof(g_wifi_queued_connect_ip) - 1] = '\0';
    g_wifi_queued_connect_port = port;
    g_wifi_queued_action = WIFI_QUEUED_TCP_CONNECT;
}

static void wifi_queue_disconnect(void)
{
    g_wifi_queued_action = WIFI_QUEUED_TCP_DISCONNECT;
    g_wifi_queued_connect_ip[0] = '\0';
    g_wifi_queued_connect_port = 0;
}

static void wifi_clear_queued_action(void)
{
    multi_timer_stop(&timer_wifi_tcp_retry);
    g_wifi_queued_action = WIFI_QUEUED_NONE;
    g_wifi_queued_connect_ip[0] = '\0';
    g_wifi_queued_connect_port = 0;
}

static void wifi_start_retry_timer(void)
{
    multi_timer_start_once(&timer_wifi_tcp_retry, 100, wifi_tcp_retry_callback, NULL);
}

static void wifi_tcp_connect_succeeded(void)
{
    strncpy(g_wifi_connected_ip, g_wifi_pending_connect_ip, sizeof(g_wifi_connected_ip) - 1);
    g_wifi_connected_ip[sizeof(g_wifi_connected_ip) - 1] = '\0';
    g_wifi_connected_port = g_wifi_pending_connect_port;
    wifi_set_tcp_connected(true);
    wifi_clear_pending_action();
    wifi_run_queued_action();
}

static void wifi_tcp_connect_failed(void)
{
    wifi_clear_connected_endpoint();
    wifi_clear_pending_action();
    wifi_run_queued_action();
}

static void wifi_tcp_disconnect_succeeded(void)
{
    wifi_clear_connected_endpoint();
    wifi_clear_pending_action();
    wifi_run_queued_action();
}

static void wifi_tcp_action_timeout_callback(multi_timer_t *timer, void *user_data)
{
    (void)timer;
    (void)user_data;

    if (g_wifi_pending_action == WIFI_PENDING_TCP_CONNECT ||
        g_wifi_pending_action == WIFI_PENDING_TCP_DISCONNECT) {
        wifi_clear_connected_endpoint();
        wifi_clear_pending_action();
        wifi_run_queued_action();
    }
}

static void wifi_tcp_retry_callback(multi_timer_t *timer, void *user_data)
{
    (void)timer;
    (void)user_data;

    wifi_run_queued_action();
}

static void wifi_run_queued_action(void)
{
    wifi_queued_action_t action = g_wifi_queued_action;
    char ip[sizeof(g_wifi_queued_connect_ip)];
    uint16_t port = g_wifi_queued_connect_port;

    if (g_wifi_pending_action != WIFI_PENDING_NONE || action == WIFI_QUEUED_NONE) {
        return;
    }

    strncpy(ip, g_wifi_queued_connect_ip, sizeof(ip) - 1);
    ip[sizeof(ip) - 1] = '\0';
    g_wifi_queued_action = WIFI_QUEUED_NONE;
    g_wifi_queued_connect_ip[0] = '\0';
    g_wifi_queued_connect_port = 0;

    if (action == WIFI_QUEUED_TCP_CONNECT) {
        if (wifi_tcp_connect(ip, port) == HAL_BUSY) {
            wifi_start_retry_timer();
        }
    } else if (action == WIFI_QUEUED_TCP_DISCONNECT) {
        if (wifi_tcp_disconnect() == HAL_BUSY) {
            wifi_start_retry_timer();
        }
    }
}

const uint8_t *wifi_init_list[] = {
    // (uint8_t *)"AT+CWSAP=abc,12345678\r\n",  //ssid,password, default:WF24,12345678
    (uint8_t *)"AT+CWMODE=0\r\n",
    (uint8_t *)"AT+CIPMODE=1\r\n",
    // (uint8_t *)"AT+CWJAP=" WIFI_DEFAULT_AP_SSID "," WIFI_DEFAULT_AP_PASSWORD "\r\n",
    // (uint8_t *)"AT+CIPSTART=TCP,192.168.1.41,2345\r\n",
    // (uint8_t *)"AT+CIPSEND\r\n",
};

multi_timer_t timer_tx_wifi_init;

HAL_StatusTypeDef wifi_scan_ap(void)
{
    static const uint8_t cmd[] = "AT+CWLAP\r\n";

    return HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, (uint16_t)(sizeof(cmd) - 1U));
}

HAL_StatusTypeDef wifi_query_sta(void)
{
    static const uint8_t cmd[] = "AT+CIPSTA?\r\n";

    return HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, (uint16_t)(sizeof(cmd) - 1U));
}

void wifi_set_server_endpoint(const char *ip, uint16_t port)
{
    if (ip != NULL) {
        strncpy(g_wifi_server_ip, ip, sizeof(g_wifi_server_ip) - 1);
        g_wifi_server_ip[sizeof(g_wifi_server_ip) - 1] = '\0';
    }

    // g_wifi_server_port = port;
}

HAL_StatusTypeDef wifi_ap_connect(const char *ssid, const char *password)
{
    static char cmd[96];
    uint16_t cmd_len;

    if (ssid == NULL || password == NULL) {
        return HAL_ERROR;
    }

    cmd_len = (uint16_t)snprintf(cmd, sizeof(cmd),
                                 "AT+CWJAP=%s,%s\r\n",
                                 ssid,
                                 password);
    if (cmd_len >= sizeof(cmd)) {
        return HAL_ERROR;
    }

    return HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, cmd_len);
}

HAL_StatusTypeDef wifi_tcp_connect(const char *ip, uint16_t port)
{
    static char cmd[48];
    uint16_t cmd_len;
    HAL_StatusTypeDef ret;

    if (ip == NULL) {
        return HAL_ERROR;
    }

    if (g_wifi_pending_action != WIFI_PENDING_NONE) {
        wifi_queue_connect(ip, port);
        return HAL_BUSY;
    }

    if (wifi_tcp_endpoint_equal(ip, port)) {
        wifi_clear_queued_action();
        wifi_set_tcp_connected(true);
        return HAL_OK;
    }

    cmd_len = (uint16_t)snprintf(cmd, sizeof(cmd),
                                 "AT+CIPSTART=TCP,%s,%u\r\n",
                                 ip,
                                 (unsigned int)port);
    if (cmd_len >= sizeof(cmd)) {
        return HAL_ERROR;
    }

    ret = HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, cmd_len);
    if (ret == HAL_OK) {
        wifi_clear_queued_action();
        wifi_start_pending_action(WIFI_PENDING_TCP_CONNECT);
        wifi_set_pending_connect_endpoint(ip, port);
        wifi_clear_connected_endpoint();
    } else if (ret == HAL_BUSY) {
        wifi_queue_connect(ip, port);
        wifi_clear_connected_endpoint();
        wifi_start_retry_timer();
    } else {
        wifi_tcp_connect_failed();
    }

    return ret;
}

HAL_StatusTypeDef wifi_tcp_disconnect(void)
{
    static const uint8_t cmd[] = "AT+CIPCLOSE\r\n";
    HAL_StatusTypeDef ret;

    if (g_wifi_pending_action != WIFI_PENDING_NONE) {
        wifi_queue_disconnect();
        return HAL_BUSY;
    }

    ret = HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, (uint16_t)(sizeof(cmd) - 1U));
    if (ret == HAL_OK) {
        wifi_clear_queued_action();
        wifi_start_pending_action(WIFI_PENDING_TCP_DISCONNECT);
        wifi_clear_connected_endpoint();
    } else if (ret == HAL_BUSY) {
        wifi_queue_disconnect();
        wifi_clear_connected_endpoint();
        wifi_start_retry_timer();
    } else {
        wifi_clear_pending_action();
    }

    return ret;
}

void wifi_handle_cipstart_line(const char *line)
{
    if (g_wifi_pending_action != WIFI_PENDING_TCP_CONNECT || line == NULL) {
        return;
    }

    if (strncmp(line, "+CIPSTART:1", 11) == 0) {
        g_wifi_pending_cipstart_ok = true;
        if (g_wifi_pending_ok) {
            wifi_tcp_connect_succeeded();
        }
    } else {
        wifi_tcp_connect_failed();
    }
}

void wifi_handle_closed_line(void)
{
    if (g_wifi_pending_action == WIFI_PENDING_TCP_DISCONNECT) {
        g_wifi_pending_closed = true;
        wifi_tcp_disconnect_succeeded();
        return;
    }

    if (g_wifi_pending_action == WIFI_PENDING_NONE) {
        wifi_clear_connected_endpoint();
    }
}

void wifi_handle_at_ok(void)
{
    switch (g_wifi_pending_action) {
        case WIFI_PENDING_TCP_CONNECT:
            if (g_wifi_pending_cipstart_ok) {
                wifi_tcp_connect_succeeded();
            } else {
                g_wifi_pending_ok = true;
            }
            break;

        case WIFI_PENDING_TCP_DISCONNECT:
            g_wifi_pending_ok = true;
            wifi_tcp_disconnect_succeeded();
            break;

        default:
            break;
    }
}

void wifi_handle_at_error(void)
{
    if (g_wifi_pending_action == WIFI_PENDING_TCP_CONNECT) {
        wifi_tcp_connect_failed();
        return;
    } else if (g_wifi_pending_action == WIFI_PENDING_TCP_DISCONNECT) {
        wifi_tcp_disconnect_succeeded();
        return;
    }

    wifi_clear_pending_action();
}

HAL_StatusTypeDef wifi_ttm_set(bool enabled)
{
    static const uint8_t cmd_on[] = "AT+CIPSEND\r\n";
    static const uint8_t cmd_off[] = "+++";
    const uint8_t *cmd = enabled ? cmd_on : cmd_off;
    uint16_t cmd_len = enabled ? (uint16_t)(sizeof(cmd_on) - 1U) : (uint16_t)(sizeof(cmd_off) - 1U);

    return HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, cmd_len);
}

uint16_t wifi_i16_ring_buffer_write(const int16_t *data, uint16_t len)
{
    uint16_t i = 0U;
    uint16_t available = WIFI_I16_RING_BUFFER_CAPACITY - g_wifi_i16_ring_buffer.used;
    uint16_t write_len = (len > available) ? available : len;

    if ((data == NULL) || (write_len == 0U)) {
        return 0U;
    }

    for (i = 0U; i < write_len; i++) {
        g_wifi_i16_ring_buffer.data[g_wifi_i16_ring_buffer.head] = data[i];
        g_wifi_i16_ring_buffer.head++;
        if (g_wifi_i16_ring_buffer.head >= WIFI_I16_RING_BUFFER_CAPACITY) {
            g_wifi_i16_ring_buffer.head = 0U;
        }
    }
    g_wifi_i16_ring_buffer.used += write_len;

    return write_len;
}

uint16_t wifi_i16_ring_buffer_read(int16_t *data, uint16_t len)
{
    uint16_t i = 0U;
    uint16_t read_len = (len > g_wifi_i16_ring_buffer.used) ? g_wifi_i16_ring_buffer.used : len;

    if ((data == NULL) || (read_len == 0U)) {
        return 0U;
    }

    for (i = 0U; i < read_len; i++) {
        data[i] = g_wifi_i16_ring_buffer.data[g_wifi_i16_ring_buffer.tail];
        g_wifi_i16_ring_buffer.tail++;
        if (g_wifi_i16_ring_buffer.tail >= WIFI_I16_RING_BUFFER_CAPACITY) {
            g_wifi_i16_ring_buffer.tail = 0U;
        }
    }
    g_wifi_i16_ring_buffer.used -= read_len;

    return read_len;
}

uint16_t wifi_i16_ring_buffer_get_used(void)
{
    return g_wifi_i16_ring_buffer.used;
}

uint16_t wifi_i16_ring_buffer_get_free(void)
{
    return (WIFI_I16_RING_BUFFER_CAPACITY - g_wifi_i16_ring_buffer.used);
}

void wifi_i16_ring_buffer_reset(void)
{
    g_wifi_i16_ring_buffer.head = 0U;
    g_wifi_i16_ring_buffer.tail = 0U;
    g_wifi_i16_ring_buffer.used = 0U;
}


HAL_StatusTypeDef wifi_i16_ring_buffer_send_pending_uart3(void)
{
    HAL_StatusTypeDef ret = HAL_OK;
    int16_t tx_cache[128];
    uint8_t tx_bytes[256];
    uint16_t i = 0U;

    while (g_wifi_i16_ring_buffer.used > 0U) {
        uint16_t chunk = wifi_i16_ring_buffer_read(tx_cache, (uint16_t)(sizeof(tx_cache) / sizeof(tx_cache[0])));
        uint16_t byte_len = 0U;

        if (chunk == 0U) {
            break;
        }

        byte_len = (uint16_t)(chunk * sizeof(int16_t));
        for (i = 0U; i < chunk; i++) {
            uint16_t raw = (uint16_t)tx_cache[i];
            tx_bytes[(uint16_t)(2U * i)] = (uint8_t)(raw >> 8);
            tx_bytes[(uint16_t)(2U * i + 1U)] = (uint8_t)(raw & 0x00FFU);
        }

        ret = HAL_UART_Transmit(&huart3, tx_bytes, byte_len, 100U);
        if (ret != HAL_OK) {
            return ret;
        }
    }

    return HAL_OK;
}

void timer_wifi_init_callback(multi_timer_t *timer, void *user_data)
{
    static uint8_t init_step = 0;
    if (init_step < sizeof(wifi_init_list) / sizeof(wifi_init_list[0])) {
        const uint8_t *cmd = wifi_init_list[init_step];
        uint16_t cmd_len = strlen((const char *)cmd);
        HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, cmd_len);
        init_step++;
        multi_timer_start_once(&timer_tx_wifi_init, 1000, timer_wifi_init_callback, NULL);
    } else {
        // Initialization complete
        init_step = 0; // Reset for potential future use
    }
}

#if 0

void wifi_uart_init(void)
{
    HAL_UART_Receive_IT(&huart3, &wifi_rx_temp, 1);
}


// Function to parse TRDTS data frame with specified total frame length
bool parse_trdts_frame(const char* frame, uint16_t frame_len, wifi_data_t* result) {
    if (!frame || !result || frame_len < 7) {
        return false;
    }

    // Verify frame starts with "+TRDTS:"
    if (frame_len < 7 || memcmp(frame, "+TRDTS:", 7) != 0) {
        return false;
    }

    // Count commas to find the right position
    int comma_count = 0;
    const char* start = frame;
    const char* frame_end = frame + frame_len;  // Points to end of frame
    const char* length_start = NULL;
    const char* data_start = NULL;
    uint16_t length_str_len = 0;

    while (start < frame_end) {
        if (*start == ',') {
            comma_count++;
            if (comma_count == 3) {
                length_start = start + 1;
            } else if (comma_count == 4) {
                // Calculate length string size
                length_str_len = start - length_start;
                // Temporary buffer for length conversion
                char length_buf[8] = {0};
                memcpy(length_buf, length_start, (length_str_len > 7) ? 7 : length_str_len);
                
                // Convert length string to number
                result->data_length = atoi(length_buf);
                data_start = start + 1;
                break;
            }
        }
        start++;
    }

    if (!data_start || !length_start || data_start >= frame_end) {
        return false;
    }

    // Calculate actual available data length
    uint16_t available_data_len = frame_end - data_start;
    uint16_t copy_len = result->data_length;
    
    // Make sure we don't overflow
    if (copy_len > sizeof(result->data_content) - 1) {
        copy_len = sizeof(result->data_content) - 1;
    }
    if (copy_len > available_data_len) {
        copy_len = available_data_len;
    }

    // Copy data content with known length
    memcpy(result->data_content, data_start, copy_len);
    result->data_content[copy_len] = '\0';  // Add null terminator

    return true;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART3)
    {
        if (wifi_rx_count < WIFI_RX_BUFFER_SIZE) {
            wifi_rx_buffer[wifi_rx_count++] = wifi_rx_temp;
            
            if (wifi_rx_count >= 2 && 
                wifi_rx_buffer[wifi_rx_count-2] == '\r' && 
                wifi_rx_buffer[wifi_rx_count-1] == '\n') {
                if (wifi_rx_count > 7 && memcmp(wifi_rx_buffer, "+TRDTS:", 7) == 0) {
                    wifi_data_t parsed_data;
                    if (parse_trdts_frame((char*)wifi_rx_buffer, wifi_rx_count, &parsed_data))
                    {
                        // 这里处理解析后的数据
                        // parsed_data.data_length 包含数据长度
                        // parsed_data.data_content 包含数据内容
                    }
                }

                wifi_rx_count = 0;
            }
        } else {
            wifi_rx_count = 0;
        }

        HAL_UART_Receive_IT(&huart3, &wifi_rx_temp, 1);
    }
}
#endif

