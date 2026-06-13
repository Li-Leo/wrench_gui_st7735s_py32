#ifndef __WIFI_H
#define __WIFI_H

#include "main.h"

// External declarations
extern const uint8_t *wifi_init_list[];
extern multi_timer_t timer_tx_wifi_init;

// Function prototypes
void timer_wifi_init_callback(multi_timer_t *timer, void *user_data);
void wifi_set_server_endpoint(const char *ip, uint16_t port);
HAL_StatusTypeDef wifi_tcp_disconnect(void);
uint16_t wifi_i16_ring_buffer_write(const int16_t *data, uint16_t len);
uint16_t wifi_i16_ring_buffer_read(int16_t *data, uint16_t len);
uint16_t wifi_i16_ring_buffer_get_used(void);
uint16_t wifi_i16_ring_buffer_get_free(void);
void wifi_i16_ring_buffer_reset(void);
HAL_StatusTypeDef wifi_i16_ring_buffer_send_pending_uart3(void);

// "\r\n+STA_CONNECTED:5,10.0.0.100,8349"
// "\r\n+TRDTS:5,10.0.0.100,8349,4,help\r\n"
// \r\n+STA_DISCONNECTED:5,10.0.0.100,1565
// \r\n+WFDST:e4:0d:36:43:89:bf

#endif /* __WIFI_H */
