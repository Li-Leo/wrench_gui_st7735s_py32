#include "sta_connected.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

// Global structure to store connection information
static connection_info_t connection_info = {0};

/**
 * Validate an IP address string
 *
 * @param ip: The IP address string to validate
 * @param length: Length of the IP string
 * @return: 1 if valid, 0 if invalid
 *
 * Validates that:
 * - Each octet is 0-255
 * - Contains exactly 3 dots
 * - Each octet has 1-3 digits
 * - Only contains digits and dots
 */
int validate_ip_address(const char* ip, size_t length) {
    if (!ip || length >= MAX_IP_LENGTH || length < 7) {
        printf("IP validation failed: Invalid length or NULL\r\n");
        return 0;  // Invalid if NULL, too long, or too short
    }

    int dots = 0;   // Count of dots (should be 3)
    int nums = 0;   // Count of digits in current octet
    int value = 0;  // Numeric value of current octet
    
    for (size_t i = 0; i < length; i++) {
        char c = ip[i];
        
        if (c == '.') {
            if (nums == 0 || value > 255) {
                return 0;  // Invalid if empty octet or value > 255
            }
            dots++;
            nums = 0;
            value = 0;
        }
        else if (c >= '0' && c <= '9') {
            nums++;
            if (nums > 3) {
                return 0;  // Invalid if octet has more than 3 digits
            }
            value = value * 10 + (c - '0');
        }
        else {
            return 0;  // Invalid character found
        }
    }
    
    if (nums == 0 || value > 255) {
        printf("IP validation failed: Invalid last octet\r\n");
        return 0;  // Check last octet
    }
    
    if (dots != 3) {
        printf("IP validation failed: Wrong number of dots (%d)\r\n", dots);
        return 0;  // Must have exactly 3 dots
    }
    
    printf("IP address validated successfully\r\n");
    return 1;
}

/**
 * Process STA_CONNECTED message and extract connection information
 *
 * @param message: Input message string in format "\r\n+STA_CONNECTED:id,ip,port"
 * @return: 1 if successfully processed, 0 if invalid format
 * 
 * Example message: "\r\n+STA_CONNECTED:5,10.0.0.100,8349"
 * Extracts:
 * - Client ID (5)
 * - IP address (10.0.0.100)
 * - Port number (8349)
 */
int process_sta_connected_message(const char* message) {
    // Find the start of actual content
    const char* prefix = "+STA_CONNECTED:";
    const char* start = strstr(message, prefix);
    if (!start) {
        return 0;  // Prefix not found
    }
    
    // Skip prefix
    start += strlen(prefix);
    
    // Find and extract client ID
    const char* first_comma = strchr(start, ',');
    if (!first_comma) {
        return 0;  // First comma not found
    }
    
    // Extract client ID
    char temp[8] = {0};
    size_t id_len = first_comma - start;
    if (id_len >= sizeof(temp)) {
        return 0;  // ID too long
    }
    strncpy(temp, start, id_len);
    connection_info.client_id = atoi(temp);
    
    // Find and extract IP address
    start = first_comma + 1;
    const char* second_comma = strchr(start, ',');
    if (!second_comma) {
        return 0;  // Second comma not found
    }
    
    // Validate and store IP address
    size_t ip_len = second_comma - start;
    if (!validate_ip_address(start, ip_len)) {
        return 0;  // Invalid IP address
    }
    
    strncpy(connection_info.ip, start, ip_len);
    connection_info.ip[ip_len] = '\0';
    
    // Extract and store port number
    start = second_comma + 1;
    connection_info.port = atoi(start);
    
    print_connected_ip();
    
    return 1;
}

/**
 * Get the currently stored IP address
 * @return: Pointer to the stored IP address string
 */
const char* get_connected_ip(void) {
    return connection_info.ip;
}

/**
 * Get the currently stored port number
 * @return: The stored port number
 */
int get_connected_port(void) {
    return connection_info.port;
}

int get_connected_client_id(void) {
    return connection_info.client_id;
}

const connection_info_t* get_connection_info(void) {
    return &connection_info;
}

void print_connected_ip(void) {
    printf("Connected - ID:%d IP:%s Port:%d\r\n", 
           connection_info.client_id,
           connection_info.ip,
           connection_info.port);
}
