#include <stdio.h>
#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_flash.h"
#include "esp_psram.h"

#include "version.h"
#include "trace.h"
#include "shell_cli.h"

static const char *TAG = "ESP32S3";

void app_main(void)
{
    int8_t res;
    
    ESP_LOGI(TAG, "==========================");
    ESP_LOGI(TAG, " ESP32-S3 N16R8 TEST");
    ESP_LOGI(TAG, "==========================");

    uint32_t flash_size = 0;

    if (esp_flash_get_size(NULL, &flash_size) == ESP_OK)
    {
        ESP_LOGI(TAG,
                 "Flash: %" PRIu32 " bytes",
                 flash_size);
    }

    size_t psram_size = esp_psram_get_size();

    ESP_LOGI(TAG,
             "PSRAM: %u bytes",
             (unsigned)psram_size);

    ESP_LOGI(TAG,
             "Heap libre: %u bytes",
             (unsigned)esp_get_free_heap_size());

    trace_init();
    res = shell_cli_init();
    printf("Shell starting ..................................................... %s\n\r", res == 0 ? "OK" : "ERR");

    printf("_______________________________________________________________________\n\r\n\r");

    while (1)
    {
        ESP_LOGI(TAG, "ESP32-S3 funcionando");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}