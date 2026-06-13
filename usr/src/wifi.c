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
static uint16_t g_wifi_server_port = 2345;
static char g_wifi_cipserver_cmd[40];

// Structure to store parsed data
typedef struct {
    uint16_t data_length;
    char data_content[256];  // Adjust size as needed
} wifi_data_t;


const uint8_t *wifi_init_list[] = {
    // (uint8_t *)"AT+CWSAP=abc,12345678\r\n",  //ssid,password, default:WF24,12345678
    (uint8_t *)"AT+CWMODE=1\r\n",
    (uint8_t *)"AT+CIPMODE=1\r\n",
    (uint8_t *)"AT+CIPSERVER=1,2345,TCP,2\r\n",
    (uint8_t *)"AT+CIPSEND\r\n",
};

multi_timer_t timer_tx_wifi_init;

void wifi_set_server_endpoint(const char *ip, uint16_t port)
{
    if (ip != NULL) {
        strncpy(g_wifi_server_ip, ip, sizeof(g_wifi_server_ip) - 1);
        g_wifi_server_ip[sizeof(g_wifi_server_ip) - 1] = '\0';
    }

    g_wifi_server_port = port;
}

HAL_StatusTypeDef wifi_tcp_disconnect(void)
{
    static const uint8_t cmd[] = "AT+CIPSERVER=0\r\n";

    return HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, (uint16_t)(sizeof(cmd) - 1U));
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
        if (init_step == 2) {
            snprintf(g_wifi_cipserver_cmd, sizeof(g_wifi_cipserver_cmd),
                     "AT+CIPSERVER=1,%u,TCP,2\r\n", (unsigned int)g_wifi_server_port);
            cmd = (const uint8_t *)g_wifi_cipserver_cmd;
        }
        uint16_t cmd_len = strlen((const char *)cmd);
        HAL_UART_Transmit_DMA(&huart3, (uint8_t *)cmd, cmd_len);
        init_step++;
        multi_timer_start_once(&timer_tx_wifi_init, 100, timer_wifi_init_callback, NULL);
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

