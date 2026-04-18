/**
  ******************************************************************************
  * @file    flash_wear_leveling_example.c
  * @brief   Example usage of flash wear leveling module (Linux-style naming)
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "flash_wear_leveling.h"
#include <stdio.h>
#include <string.h>

/* Private defines -----------------------------------------------------------*/
#define CONFIG_ID_DEVICE_NAME       1
#define CONFIG_ID_SERIAL_NUMBER     2
#define CONFIG_ID_CALIBRATION_DATA  3
#define CONFIG_ID_USER_SETTINGS     4

/* Private typedef -----------------------------------------------------------*/
typedef struct {
    uint32_t brightness;
    uint32_t contrast;
    uint8_t language;
    uint8_t auto_save;
    uint16_t timeout;
} user_settings_t;

typedef struct {
    float offset_x;
    float offset_y;
    float scale_x;
    float scale_y;
    uint32_t checksum;
} calibration_data_t;

/* Private function prototypes -----------------------------------------------*/
void wl_example_basic(void);
void wl_example_config_storage(void);
void wl_example_statistics(void);

/**
  * @brief  Basic wear leveling example
  * @retval None
  */
void wl_example_basic(void)
{
    uint8_t write_data[32] = "Hello, Wear Leveling!";
    uint8_t read_data[32];
    uint16_t read_size;
    wl_status_t status;
    
    printf("=== Basic Wear Leveling Example ===\n");
    
    /* Initialize wear leveling */
    status = wl_init();
    if (status == WL_OK) {
        printf("Wear leveling initialized successfully\n");
    } else {
        printf("Failed to initialize wear leveling: %d\n", status);
        return;
    }
    
    /* Write data */
    status = wl_write(100, write_data, strlen((char*)write_data) + 1);
    if (status == WL_OK) {
        printf("Data written successfully\n");
    } else {
        printf("Failed to write data: %d\n", status);
        return;
    }
    
    /* Read data */
    status = wl_read(100, read_data, &read_size, sizeof(read_data));
    if (status == WL_OK) {
        printf("Data read successfully: %s (size: %d)\n", read_data, read_size);
    } else {
        printf("Failed to read data: %d\n", status);
    }
    
    /* Update data */
    strcpy((char*)write_data, "Updated data!");
    status = wl_write(100, write_data, strlen((char*)write_data) + 1);
    if (status == WL_OK) {
        printf("Data updated successfully\n");
    }
    
    /* Read updated data */
    status = wl_read(100, read_data, &read_size, sizeof(read_data));
    if (status == WL_OK) {
        printf("Updated data: %s\n", read_data);
    }
    
    /* Delete data */
    status = wl_delete(100);
    if (status == WL_OK) {
        printf("Data deleted successfully\n");
    }
    
    /* Try to read deleted data */
    status = wl_read(100, read_data, &read_size, sizeof(read_data));
    if (status == WL_NOT_FOUND) {
        printf("Data not found (as expected after deletion)\n");
    }
    
    printf("\n");
}

/**
  * @brief  Configuration storage example
  * @retval None
  */
void wl_example_config_storage(void)
{
    user_settings_t user_settings = {
        .brightness = 80,
        .contrast = 60,
        .language = 1,  // English
        .auto_save = 1,
        .timeout = 30000
    };
    
    calibration_data_t calibration = {
        .offset_x = 1.25f,
        .offset_y = -0.75f,
        .scale_x = 1.0f,
        .scale_y = 1.0f,
        .checksum = 0x12345678
    };
    
    char device_name[] = "TFT Display Controller";
    char serial_number[] = "TFT-2024-001";
    
    user_settings_t read_settings;
    calibration_data_t read_calibration;
    char read_device_name[32];
    char read_serial[16];
    uint16_t read_size;
    wl_status_t status;
    
    printf("=== Configuration Storage Example ===\n");
    
    /* Store configuration data */
    status = wl_write(CONFIG_ID_DEVICE_NAME, (uint8_t*)device_name, strlen(device_name) + 1);
    printf("Store device name: %s\n", (status == WL_OK) ? "OK" : "FAILED");
    
    status = wl_write(CONFIG_ID_SERIAL_NUMBER, (uint8_t*)serial_number, strlen(serial_number) + 1);
    printf("Store serial number: %s\n", (status == WL_OK) ? "OK" : "FAILED");
    
    status = wl_write(CONFIG_ID_USER_SETTINGS, (uint8_t*)&user_settings, sizeof(user_settings_t));
    printf("Store user settings: %s\n", (status == WL_OK) ? "OK" : "FAILED");
    
    status = wl_write(CONFIG_ID_CALIBRATION_DATA, (uint8_t*)&calibration, sizeof(calibration_data_t));
    printf("Store calibration data: %s\n", (status == WL_OK) ? "OK" : "FAILED");
    
    printf("\n");
    
    /* Read back configuration data */
    status = wl_read(CONFIG_ID_DEVICE_NAME, (uint8_t*)read_device_name, &read_size, sizeof(read_device_name));
    if (status == WL_OK) {
        printf("Device Name: %s\n", read_device_name);
    }
    
    status = wl_read(CONFIG_ID_SERIAL_NUMBER, (uint8_t*)read_serial, &read_size, sizeof(read_serial));
    if (status == WL_OK) {
        printf("Serial Number: %s\n", read_serial);
    }
    
    status = wl_read(CONFIG_ID_USER_SETTINGS, (uint8_t*)&read_settings, &read_size, sizeof(read_settings));
    if (status == WL_OK) {
        printf("User Settings:\n");
        printf("  Brightness: %lu\n", read_settings.brightness);
        printf("  Contrast: %lu\n", read_settings.contrast);
        printf("  Language: %d\n", read_settings.language);
        printf("  Auto Save: %d\n", read_settings.auto_save);
        printf("  Timeout: %d ms\n", read_settings.timeout);
    }
    
    status = wl_read(CONFIG_ID_CALIBRATION_DATA, (uint8_t*)&read_calibration, &read_size, sizeof(read_calibration));
    if (status == WL_OK) {
        printf("Calibration Data:\n");
        printf("  Offset X: %.2f\n", read_calibration.offset_x);
        printf("  Offset Y: %.2f\n", read_calibration.offset_y);
        printf("  Scale X: %.2f\n", read_calibration.scale_x);
        printf("  Scale Y: %.2f\n", read_calibration.scale_y);
        printf("  Checksum: 0x%08lX\n", read_calibration.checksum);
    }
    
    printf("\n");
}

/**
  * @brief  Display wear leveling statistics
  * @retval None
  */
void wl_example_statistics(void)
{
    wl_info_t info;
    wl_status_t status;
    
    printf("=== Wear Leveling Statistics ===\n");
    
    status = wl_get_info(&info);
    if (status == WL_OK) {
        printf("Total Writes: %lu\n", info.total_writes);
        printf("Sector Erases: %lu\n", info.sector_erases);
        printf("Current Sector: %d\n", info.current_sector);
        printf("Next Page: %d\n", info.next_page);
        printf("Sequence Counter: %lu\n", info.sequence_counter);
        
        /* Calculate wear leveling efficiency */
        if (info.sector_erases > 0) {
            uint32_t avg_writes_per_erase = info.total_writes / info.sector_erases;
            printf("Average Writes per Erase: %lu\n", avg_writes_per_erase);
            printf("Wear Leveling Efficiency: %.1f%%\n", 
                   (float)avg_writes_per_erase / (WL_PAGES_PER_SECTOR * WL_SECTOR_COUNT) * 100.0f);
        }
    } else {
        printf("Failed to get wear leveling info\n");
    }
    
    printf("\n");
}

/**
  * @brief  Stress test for wear leveling
  * @retval None
  */
void wl_example_stress_test(void)
{
    char test_data[64];
    uint16_t read_size;
    wl_status_t status;
    uint32_t write_count = 0;
    uint32_t error_count = 0;
    
    printf("=== Wear Leveling Stress Test ===\n");
    printf("Performing 1000 write/read cycles...\n");
    
    for (uint32_t i = 0; i < 1000; i++) {
        /* Prepare test data */
        snprintf(test_data, sizeof(test_data), "Test data cycle %lu", i);
        
        /* Write data */
        status = wl_write(999, (uint8_t*)test_data, strlen(test_data) + 1);
        if (status == WL_OK) {
            write_count++;
        } else {
            error_count++;
            printf("Write error at cycle %lu: %d\n", i, status);
        }
        
        /* Read and verify data */
        char read_buffer[64];
        status = wl_read(999, (uint8_t*)read_buffer, &read_size, sizeof(read_buffer));
        if (status == WL_OK) {
            if (strcmp(test_data, read_buffer) != 0) {
                error_count++;
                printf("Data mismatch at cycle %lu\n", i);
            }
        } else {
            error_count++;
            printf("Read error at cycle %lu: %d\n", i, status);
        }
        
        /* Print progress every 100 cycles */
        if ((i + 1) % 100 == 0) {
            printf("Completed %lu cycles\n", i + 1);
        }
    }
    
    printf("Stress test completed:\n");
    printf("  Successful writes: %lu\n", write_count);
    printf("  Errors: %lu\n", error_count);
    printf("  Success rate: %.1f%%\n", (float)write_count / 1000.0f * 100.0f);
    
    /* Show final statistics */
    wl_example_statistics();
}

/**
  * @brief  Main example function
  * @retval None
  */
void wl_example_main(void)
{
    printf("Flash Wear Leveling Examples (Linux-style naming)\n");
    printf("=================================================\n\n");
    
    /* Run examples */
    wl_example_basic();
    wl_example_config_storage();
    wl_example_statistics();
    
    /* Uncomment for stress test (takes some time) */
    // wl_example_stress_test();
    
    printf("Examples completed.\n");
}

/**
  * @brief  Format flash storage (use with caution!)
  * @retval None
  */
void wl_example_format(void)
{
    printf("WARNING: This will erase all data in the wear leveling area!\n");
    printf("Formatting flash storage...\n");
    
    wl_status_t status = wl_format();
    if (status == WL_OK) {
        printf("Flash storage formatted successfully\n");
    } else {
        printf("Failed to format flash storage: %d\n", status);
    }
}
