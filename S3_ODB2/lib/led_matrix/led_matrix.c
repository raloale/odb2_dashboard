#include "led_matrix.h"

#include <stdbool.h>

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "led_strip.h"
#include "led_strip_rmt.h"

#define MATRIX_GPIO 14
#define MATRIX_COLUMNS 12
#define MATRIX_ROWS 4
#define MATRIX_LEDS (MATRIX_COLUMNS * MATRIX_ROWS)
#define MINUTE_US 60000000ULL

static const char *TAG = "led_matrix";
static led_strip_handle_t strip;
static SemaphoreHandle_t mutex;
static TaskHandle_t animation_task;
static bool rotating;
static bool encoder_mode;
static unsigned encoder_column;
static unsigned encoder_color;
static const uint8_t encoder_colors[][3] = {
    { 64, 0, 0 }, { 0, 64, 0 }, { 0, 0, 64 }, { 64, 64, 0 },
    { 0, 64, 64 }, { 64, 0, 64 }, { 64, 64, 64 },
};
#define ENCODER_COLOR_COUNT (sizeof(encoder_colors) / sizeof(encoder_colors[0]))
static uint16_t speed_rpm;
static uint8_t color_red, color_green, color_blue;
static int64_t start_us;
static uint64_t last_step;

static esp_err_t draw(int column, uint8_t red, uint8_t green, uint8_t blue)
{
    for (unsigned i = 0; i < MATRIX_LEDS; i++) {
        bool on = column < 0 || i % MATRIX_COLUMNS == (unsigned)column;
        esp_err_t err = led_strip_set_pixel(strip, i, on ? red : 0,
                                            on ? green : 0, on ? blue : 0);
        if (err != ESP_OK) return err;
    }
    return led_strip_refresh(strip);
}

static void rotate_task(void *arg)
{
    (void)arg;
    for (;;) {
        TickType_t wait = portMAX_DELAY;
        if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) {
            ESP_LOGE(TAG, "Failed to lock animation");
            vTaskDelay(1);
            continue;
        }
        if (rotating) {
            uint64_t elapsed = (uint64_t)(esp_timer_get_time() - start_us);
            uint64_t rate = (uint64_t)speed_rpm * MATRIX_COLUMNS;
            uint64_t step = elapsed * rate / MINUTE_US;
            if (step != last_step) {
                esp_err_t err = draw(step % MATRIX_COLUMNS, color_red, color_green, color_blue);
                if (err != ESP_OK) {
                    rotating = false;
                    ESP_LOGE(TAG, "Animation stopped: %s", esp_err_to_name(err));
                } else {
                    last_step = step;
                }
            }
            if (rotating) {
                uint64_t next_us = ((step + 1) * MINUTE_US + rate - 1) / rate;
                uint64_t remaining_us = next_us > elapsed ? next_us - elapsed : 1;
                wait = (TickType_t)((remaining_us * configTICK_RATE_HZ + 999999) / 1000000);
                if (wait == 0) wait = 1;
            }
        }
        xSemaphoreGive(mutex);
        ulTaskNotifyTake(pdTRUE, wait);
    }
}

esp_err_t led_matrix_init(void)
{
    if (strip != NULL || mutex != NULL) return ESP_ERR_INVALID_STATE;

    mutex = xSemaphoreCreateMutex();
    if (mutex == NULL) return ESP_ERR_NO_MEM;
    const led_strip_config_t config = {
        .strip_gpio_num = MATRIX_GPIO,
        .max_leds = MATRIX_LEDS,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
    };
    const led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10000000,
    };
    esp_err_t err = led_strip_new_rmt_device(&config, &rmt_config, &strip);
    if (err != ESP_OK) goto fail;
    err = led_strip_clear(strip);
    if (err != ESP_OK) goto fail;
    if (xTaskCreate(rotate_task, "matrix_rotate", 3072, NULL, 4, &animation_task) != pdPASS) {
        err = ESP_ERR_NO_MEM;
        goto fail;
    }
    return ESP_OK;

fail:
    if (strip != NULL) {
        esp_err_t cleanup = led_strip_del(strip);
        if (cleanup != ESP_OK) {
            ESP_LOGE(TAG, "Strip cleanup failed: %s", esp_err_to_name(cleanup));
            return err;
        }
        strip = NULL;
    }
    vSemaphoreDelete(mutex);
    mutex = NULL;
    return err;
}

esp_err_t led_matrix_set_color(uint8_t red, uint8_t green, uint8_t blue)
{
    if (animation_task == NULL) return ESP_ERR_INVALID_STATE;
    if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) return ESP_FAIL;
    rotating = false;
    encoder_mode = false;
    esp_err_t err = draw(-1, red, green, blue);
    xSemaphoreGive(mutex);
    xTaskNotifyGive(animation_task);
    return err;
}

esp_err_t led_matrix_off(void)
{
    return led_matrix_set_color(0, 0, 0);
}

esp_err_t led_matrix_rotate(uint16_t rpm, uint8_t red, uint8_t green, uint8_t blue)
{
    if (rpm == 0 || rpm > LED_MATRIX_MAX_RPM) return ESP_ERR_INVALID_ARG;
    if (animation_task == NULL) return ESP_ERR_INVALID_STATE;
    if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) return ESP_FAIL;
    rotating = false;
    encoder_mode = false;
    esp_err_t err = draw(0, red, green, blue);
    if (err == ESP_OK) {
        color_red = red;
        color_green = green;
        color_blue = blue;
        speed_rpm = rpm;
        last_step = 0;
        start_us = esp_timer_get_time();
        rotating = true;
    }
    xSemaphoreGive(mutex);
    xTaskNotifyGive(animation_task);
    return err;
}

esp_err_t led_matrix_encoder_start(void)
{
    if (animation_task == NULL) return ESP_ERR_INVALID_STATE;
    if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) return ESP_FAIL;
    rotating = false;
    encoder_mode = false;
    esp_err_t err = draw(0, encoder_colors[0][0], encoder_colors[0][1], encoder_colors[0][2]);
    if (err == ESP_OK) {
        encoder_column = 0;
        encoder_color = 0;
        encoder_mode = true;
    }
    xSemaphoreGive(mutex);
    xTaskNotifyGive(animation_task);
    return err;
}

esp_err_t led_matrix_encoder_event(led_matrix_encoder_event_t event)
{
    if (event != LED_MATRIX_ENCODER_LEFT && event != LED_MATRIX_ENCODER_RIGHT &&
        event != LED_MATRIX_ENCODER_PRESS) return ESP_ERR_INVALID_ARG;
    if (animation_task == NULL) return ESP_ERR_INVALID_STATE;
    if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) return ESP_FAIL;

    esp_err_t err = ESP_OK;
    if (encoder_mode) {
        unsigned column = encoder_column;
        unsigned color = encoder_color;
        if (event == LED_MATRIX_ENCODER_LEFT) {
            column = (column + MATRIX_COLUMNS - 1) % MATRIX_COLUMNS;
        } else if (event == LED_MATRIX_ENCODER_RIGHT) {
            column = (column + 1) % MATRIX_COLUMNS;
        } else {
            color = esp_random() % (ENCODER_COLOR_COUNT - 1);
            if (color >= encoder_color) color++;
        }
        err = draw(column, encoder_colors[color][0], encoder_colors[color][1],
                   encoder_colors[color][2]);
        if (err == ESP_OK) {
            encoder_column = column;
            encoder_color = color;
        }
    }
    xSemaphoreGive(mutex);
    return err;
}
