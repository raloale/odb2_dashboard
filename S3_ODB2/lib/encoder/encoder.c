#include "encoder.h"

#include "button_gpio.h"
#include "esp_log.h"
#include "iot_button.h"
#include "iot_knob.h"

#define ENCODER_CLK_GPIO 16
#define ENCODER_DT_GPIO 17
#define ENCODER_SW_GPIO 18

static const char *TAG = "encoder";
static knob_handle_t knob;
static button_handle_t button;
static encoder_callback_t event_callback;
static void *event_context;

static void on_left(void *handle, void *context)
{
    (void)handle;
    (void)context;
    event_callback(ENCODER_LEFT, event_context);
}

static void on_right(void *handle, void *context)
{
    (void)handle;
    (void)context;
    event_callback(ENCODER_RIGHT, event_context);
}

static void on_press(void *handle, void *context)
{
    (void)handle;
    (void)context;
    event_callback(ENCODER_PRESS, event_context);
}

static void on_release(void *handle, void *context)
{
    (void)handle;
    (void)context;
    event_callback(ENCODER_RELEASE, event_context);
}

esp_err_t encoder_init(encoder_callback_t callback, void *context)
{
    if (callback == NULL) return ESP_ERR_INVALID_ARG;
    if (knob != NULL || button != NULL) return ESP_ERR_INVALID_STATE;

    event_callback = callback;
    event_context = context;
    const knob_config_t knob_config = {
        .gpio_encoder_a = ENCODER_CLK_GPIO,
        .gpio_encoder_b = ENCODER_DT_GPIO,
        .default_direction = 0,
    };
    knob = iot_knob_create(&knob_config);
    if (knob == NULL) {
        ESP_LOGE(TAG, "Failed to create rotary encoder");
        return ESP_FAIL;
    }

    esp_err_t err = iot_knob_register_cb(knob, KNOB_LEFT, on_left, NULL);
    if (err != ESP_OK) goto fail;
    err = iot_knob_register_cb(knob, KNOB_RIGHT, on_right, NULL);
    if (err != ESP_OK) goto fail;

    const button_config_t button_config = { 0 };
    const button_gpio_config_t gpio_config = {
        .gpio_num = ENCODER_SW_GPIO,
        .active_level = 0,
    };
    err = iot_button_new_gpio_device(&button_config, &gpio_config, &button);
    if (err != ESP_OK) goto fail;
    err = iot_button_register_cb(button, BUTTON_PRESS_DOWN, NULL, on_press, NULL);
    if (err != ESP_OK) goto fail;
    err = iot_button_register_cb(button, BUTTON_PRESS_UP, NULL, on_release, NULL);
    if (err != ESP_OK) goto fail;
    return ESP_OK;

fail:
    ESP_LOGE(TAG, "Encoder initialization failed: %s", esp_err_to_name(err));
    if (button != NULL) {
        esp_err_t cleanup = iot_button_delete(button);
        if (cleanup == ESP_OK) button = NULL;
        else ESP_LOGE(TAG, "Button cleanup failed: %s", esp_err_to_name(cleanup));
    }
    if (knob != NULL) {
        esp_err_t cleanup = iot_knob_delete(knob);
        if (cleanup == ESP_OK) knob = NULL;
        else ESP_LOGE(TAG, "Knob cleanup failed: %s", esp_err_to_name(cleanup));
    }
    return err;
}
