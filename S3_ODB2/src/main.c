#include <stdio.h>
#include <inttypes.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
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
#include "encoder.h"
#include "led_matrix.h"

static const char *TAG = "ESP32S3";
static QueueHandle_t encoder_events;
static portMUX_TYPE encoder_drop_lock = portMUX_INITIALIZER_UNLOCKED;
static uint32_t encoder_dropped;
static bool matrix_ready;

static void encoder_event(encoder_event_t event, void *context)
{
    QueueHandle_t queue = context;
    if (xQueueSend(queue, &event, 0) != pdTRUE) {
        portENTER_CRITICAL(&encoder_drop_lock);
        encoder_dropped++;
        portEXIT_CRITICAL(&encoder_drop_lock);
    }
}

static void encoder_log_task(void *arg)
{
    QueueHandle_t queue = arg;
    encoder_event_t event;
    for (;;) {
        if (xQueueReceive(queue, &event, portMAX_DELAY) == pdTRUE) {
            portENTER_CRITICAL(&encoder_drop_lock);
            uint32_t dropped = encoder_dropped;
            encoder_dropped = 0;
            portEXIT_CRITICAL(&encoder_drop_lock);
            if (dropped != 0) {
                ESP_LOGW(TAG, "Encoder event queue full: %" PRIu32 " dropped", dropped);
            }
            switch (event) {
            case ENCODER_LEFT: ESP_LOGI(TAG, "Encoder: left"); break;
            case ENCODER_RIGHT: ESP_LOGI(TAG, "Encoder: right"); break;
            case ENCODER_PRESS: ESP_LOGI(TAG, "Encoder: pressed"); break;
            case ENCODER_RELEASE: ESP_LOGI(TAG, "Encoder: released"); break;
            }
            if (matrix_ready && event != ENCODER_RELEASE) {
                led_matrix_encoder_event_t matrix_event;
                switch (event) {
                case ENCODER_LEFT: matrix_event = LED_MATRIX_ENCODER_LEFT; break;
                case ENCODER_RIGHT: matrix_event = LED_MATRIX_ENCODER_RIGHT; break;
                case ENCODER_PRESS: matrix_event = LED_MATRIX_ENCODER_PRESS; break;
                default: continue;
                }
                esp_err_t err = led_matrix_encoder_event(matrix_event);
                if (err != ESP_OK) {
                    ESP_LOGE(TAG, "Matrix encoder event failed: %s", esp_err_to_name(err));
                }
            }
        }
    }
}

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

    esp_err_t matrix_err = led_matrix_init();
    if (matrix_err != ESP_OK)
    {
        ESP_LOGE(TAG, "LED matrix initialization failed: %s", esp_err_to_name(matrix_err));
    }
    matrix_ready = matrix_err == ESP_OK;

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

    encoder_events = xQueueCreate(32, sizeof(encoder_event_t));
    if (encoder_events == NULL)
    {
        ESP_LOGE(TAG, "Encoder event queue creation failed");
    }
    else if (xTaskCreate(encoder_log_task, "encoder_log", 2048, encoder_events, 4, NULL) != pdPASS)
    {
        ESP_LOGE(TAG, "Encoder task creation failed");
        vQueueDelete(encoder_events);
        encoder_events = NULL;
    }
    else
    {
        esp_err_t encoder_err = encoder_init(encoder_event, encoder_events);
        if (encoder_err != ESP_OK)
        {
            ESP_LOGE(TAG, "Encoder initialization failed: %s", esp_err_to_name(encoder_err));
        }
    }

    printf("_______________________________________________________________________\n\r\n\r");

    while (1)
    {
        //ESP_LOGI(TAG, "ESP32-S3 funcionando");
        trace(TRACE_APP, "ESP32-S3 funcionando\n\r");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}