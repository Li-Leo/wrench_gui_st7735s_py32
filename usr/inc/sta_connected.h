#ifndef STA_CONNECTED_H
#define STA_CONNECTED_H

#include "stdlib.h"

// IP地址最大长度（包含结束符）
#define MAX_IP_LENGTH 16

// 连接信息结构
typedef struct {
    char ip[MAX_IP_LENGTH];
    int port;
    int client_id;
} connection_info_t;

int validate_ip_address(const char* ip, size_t length);
int process_sta_connected_message(const char* message);
const char* get_connected_ip(void);
int get_connected_port(void);
int get_connected_client_id(void);
const connection_info_t* get_connection_info(void);
void print_connected_ip(void);

#endif /* STA_CONNECTED_H */
