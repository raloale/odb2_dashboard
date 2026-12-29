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
#include "app_nvs.h"
#include "rgb_led.h"
#include "display.h"

static const char *TAG = "ESP32S3";

void app_main(void)
{
    int8_t res;
    uint16_t debug;
    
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

    esp_err_t led_err = rgb_led_init();
    if (led_err != ESP_OK)
    {
        ESP_LOGE(TAG, "RGB LED initialization failed: %s", esp_err_to_name(led_err));
    }

    res = nvs_Init();
    printf("File system starting ............................................... %s\n\r", res == 0 ? "OK" : "ERR");
    if (nvs_ReadDebug(&debug) < 0)
    {
        debug = 0;
        printf("Trace level set by default to %d\n\r", debug);
    }
    else
    {
        printf("Trace level set to %d\n\r", debug);
    }
    trace_setLevel(debug);

    res = shell_cli_init();
    printf("Shell starting ..................................................... %s\n\r", res == 0 ? "OK" : "ERR");

    esp_err_t display_err = display_init();
    if (display_err != ESP_OK)
    {
        ESP_LOGE(TAG, "Display initialization failed: %s", esp_err_to_name(display_err));
    }

    printf("_______________________________________________________________________\n\r\n\r");

    while (1)
    {
        //ESP_LOGI(TAG, "ESP32-S3 funcionando");
        trace(TRACE_APP, "ESP32-S3 funcionando\n\r");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}