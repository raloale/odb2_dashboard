#include "obd2.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mcp2515.h"

#define RESPONSE_TIMEOUT_US 1500000
#define POLL_RESPONSE_TIMEOUT_US 200000
#define POLL_PERIOD_MS 1000
#define FRAME_TIMEOUT_US 1000000
#define TX_TIMEOUT_MS 250
#define RESPONSE_CAPACITY 64

static const char *TAG = "obd2";
static bool initialized;
static SemaphoreHandle_t query_mutex;
static TaskHandle_t poll_task_handle;

static void poll_task(void *arg);

esp_err_t obd2_init(void)
{
    if (poll_task_handle != NULL) return ESP_ERR_INVALID_STATE;
    if (!initialized) {
        query_mutex = xSemaphoreCreateMutex();
        if (query_mutex == NULL) return ESP_ERR_NO_MEM;
        esp_err_t err = mcp2515_init();
        if (err != ESP_OK) {
            vSemaphoreDelete(query_mutex);
            query_mutex = NULL;
            return err;
        }
        initialized = true;
    }
    if (xTaskCreate(poll_task, "obd2_poll", 4096, NULL, 5, &poll_task_handle) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

static esp_err_t receive_until(mcp2515_frame_t *frame, int64_t deadline)
{
    while (esp_timer_get_time() < deadline) {
        esp_err_t err = mcp2515_receive(frame);
        if (err == ESP_OK) return ESP_OK;
        if (err != ESP_ERR_NOT_FOUND) return err;
        vTaskDelay(1);
    }
    return ESP_ERR_TIMEOUT;
}

static esp_err_t query_locked(uint8_t service, int pid, uint8_t *response,
                              size_t *response_len, uint16_t *ecu_id,
                              int64_t response_timeout_us)
{
    mcp2515_frame_t frame;
    esp_err_t err;

    /* Discard stale frames before issuing a new request. */
    int64_t drain_deadline = esp_timer_get_time() + 100000;
    do {
        err = mcp2515_receive(&frame);
    } while (err == ESP_OK && esp_timer_get_time() < drain_deadline);
    if (err == ESP_OK) return ESP_ERR_TIMEOUT;
    if (err != ESP_ERR_NOT_FOUND) return err;

    mcp2515_frame_t request = {
        .id = 0x7DF,
        .length = 8,
        .data = { pid < 0 ? 1 : 2, service, pid < 0 ? 0 : (uint8_t)pid }
    };
    err = mcp2515_send(&request, TX_TIMEOUT_MS);
    if (err != ESP_OK) return err;

    int64_t deadline = esp_timer_get_time() + response_timeout_us;
    bool rejected = false;
    while (true) {
        err = receive_until(&frame, deadline);
        if (err != ESP_OK) {
            return err == ESP_ERR_TIMEOUT && rejected ? ESP_ERR_NOT_SUPPORTED : err;
        }
        if (frame.id < 0x7E8 || frame.id > 0x7EF || frame.length < 2) continue;

        uint8_t type = frame.data[0] >> 4;
        size_t length;
        size_t available;
        size_t offset;
        if (type == 0) {
            length = frame.data[0] & 0x0F;
            offset = 1;
            if (length == 0 || length > 7 || length + offset > frame.length) continue;
        } else if (type == 1) {
            if (frame.length != 8) continue;
            length = ((size_t)(frame.data[0] & 0x0F) << 8) | frame.data[1];
            offset = 2;
            if (length <= 7) continue;
        } else {
            continue;
        }

        available = frame.length - offset;
        if (frame.data[offset] == 0x7F && length >= 3 && available >= 3 &&
            frame.data[offset + 1] == service) {
            if (frame.data[offset + 2] == 0x78) continue;
            rejected = true;
            continue;
        }
        if (frame.data[offset] != (uint8_t)(service + 0x40)) continue;
        if (pid >= 0 && (length < 2 || available < 2 || frame.data[offset + 1] != pid)) continue;
        if (length > *response_len) return ESP_ERR_INVALID_SIZE;

        size_t copied = length < available ? length : available;
        memcpy(response, frame.data + offset, copied);
        *ecu_id = frame.id;
        if (type == 0) {
            *response_len = length;
            return ESP_OK;
        }

        mcp2515_frame_t flow_control = {
            .id = frame.id - 8,
            .length = 8,
            .data = { 0x30, 0x01, 0x00 }
        };
        err = mcp2515_send(&flow_control, TX_TIMEOUT_MS);
        if (err != ESP_OK) return err;
        uint8_t sequence = 1;
        deadline = esp_timer_get_time() + FRAME_TIMEOUT_US;
        while (copied < length) {
            err = receive_until(&frame, deadline);
            if (err != ESP_OK) return err;
            if (frame.id != *ecu_id) continue;
            if (frame.length < 2 || (frame.data[0] >> 4) != 2 ||
                (frame.data[0] & 0x0F) != sequence) {
                return ESP_ERR_INVALID_RESPONSE;
            }
            size_t chunk = frame.length - 1;
            if (chunk < length - copied && frame.length != 8) {
                return ESP_ERR_INVALID_RESPONSE;
            }
            if (chunk > length - copied) chunk = length - copied;
            memcpy(response + copied, frame.data + 1, chunk);
            copied += chunk;
            sequence = (sequence + 1) & 0x0F;
            if (copied < length) {
                err = mcp2515_send(&flow_control, TX_TIMEOUT_MS);
                if (err != ESP_OK) return err;
            }
            deadline = esp_timer_get_time() + FRAME_TIMEOUT_US;
        }
        *response_len = length;
        return ESP_OK;
    }
}

static esp_err_t query(uint8_t service, int pid, uint8_t *response,
                       size_t *response_len, uint16_t *ecu_id,
                       int64_t response_timeout_us)
{
    if (!initialized) return ESP_ERR_INVALID_STATE;
    if (xSemaphoreTake(query_mutex, portMAX_DELAY) != pdTRUE) return ESP_FAIL;
    esp_err_t err = query_locked(service, pid, response, response_len, ecu_id,
                                 response_timeout_us);
    xSemaphoreGive(query_mutex);
    return err;
}

static esp_err_t read_rpm(uint16_t *rpm, uint16_t *ecu_id, int64_t timeout_us)
{
    if (rpm == NULL || ecu_id == NULL) return ESP_ERR_INVALID_ARG;
    uint8_t response[RESPONSE_CAPACITY];
    size_t length = sizeof(response);
    esp_err_t err = query(0x01, 0x0C, response, &length, ecu_id, timeout_us);
    if (err != ESP_OK) return err;
    if (length < 4) return ESP_ERR_INVALID_RESPONSE;
    *rpm = ((uint16_t)response[2] * 256 + response[3]) / 4;
    return ESP_OK;
}

static esp_err_t read_speed(uint8_t *speed, uint16_t *ecu_id, int64_t timeout_us)
{
    if (speed == NULL || ecu_id == NULL) return ESP_ERR_INVALID_ARG;
    uint8_t response[RESPONSE_CAPACITY];
    size_t length = sizeof(response);
    esp_err_t err = query(0x01, 0x0D, response, &length, ecu_id, timeout_us);
    if (err != ESP_OK) return err;
    if (length < 3) return ESP_ERR_INVALID_RESPONSE;
    *speed = response[2];
    return ESP_OK;
}

esp_err_t obd2_read_rpm(uint16_t *rpm, uint16_t *ecu_id)
{
    return read_rpm(rpm, ecu_id, RESPONSE_TIMEOUT_US);
}

esp_err_t obd2_read_speed(uint8_t *speed, uint16_t *ecu_id)
{
    return read_speed(speed, ecu_id, RESPONSE_TIMEOUT_US);
}

static void poll_task(void *arg)
{
    (void)arg;
    const TickType_t period = pdMS_TO_TICKS(POLL_PERIOD_MS);
    while (true) {
        TickType_t start = xTaskGetTickCount();
        uint16_t rpm, ecu_id;
        uint8_t speed;
        esp_err_t err = read_rpm(&rpm, &ecu_id, POLL_RESPONSE_TIMEOUT_US);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "ECU %03X: %u rpm", (unsigned)ecu_id, (unsigned)rpm);
        } else {
            ESP_LOGW(TAG, "RPM: %s", esp_err_to_name(err));
        }
        err = read_speed(&speed, &ecu_id, POLL_RESPONSE_TIMEOUT_US);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "ECU %03X: %u km/h", (unsigned)ecu_id, (unsigned)speed);
        } else {
            ESP_LOGW(TAG, "Speed: %s", esp_err_to_name(err));
        }
        TickType_t elapsed = xTaskGetTickCount() - start;
        if (elapsed < period) {
            vTaskDelay(period - elapsed);
        } else {
            ESP_LOGW(TAG, "Polling cycle exceeded %u ms", POLL_PERIOD_MS);
            vTaskDelay(1);
        }
    }
}

esp_err_t obd2_read_dtcs(obd2_dtcs_t *dtcs)
{
    if (dtcs == NULL) return ESP_ERR_INVALID_ARG;
    uint8_t response[RESPONSE_CAPACITY];
    size_t length = sizeof(response);
    esp_err_t err = query(0x03, -1, response, &length, &dtcs->ecu_id,
                          RESPONSE_TIMEOUT_US);
    if (err != ESP_OK) return err;
    if (length < 2 || (length - 2) % 2 != 0 ||
        response[1] > OBD2_MAX_DTC || (size_t)response[1] * 2 > length - 2) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    dtcs->count = response[1];
    static const char families[] = "PCBU";
    for (size_t i = 0; i < dtcs->count; i++) {
        uint8_t a = response[2 + 2 * i];
        uint8_t b = response[3 + 2 * i];
        if (a == 0 && b == 0) return ESP_ERR_INVALID_RESPONSE;
        snprintf(dtcs->codes[i], sizeof(dtcs->codes[i]), "%c%1X%1X%02X",
                 families[a >> 6], (a >> 4) & 3, a & 15, b);
    }
    return ESP_OK;
}
