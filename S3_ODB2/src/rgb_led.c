#include "rgb_led.h"

#include "esp_log.h"
#include "led_strip.h"
#include "led_strip_rmt.h"

#define RGB_LED_GPIO 48

static led_strip_handle_t rgb_led;

esp_err_t rgb_led_init(void)
{
    if (rgb_led != NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    const led_strip_config_t led_config = {
        .strip_gpio_num = RGB_LED_GPIO,
        .max_leds = 1,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
    };
    const led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10000000,
    };

    led_strip_handle_t new_led = NULL;
    esp_err_t err = led_strip_new_rmt_device(&led_config, &rmt_config, &new_led);
    if (err != ESP_OK)
    {
        return err;
    }

    err = led_strip_clear(new_led);
    if (err != ESP_OK)
    {
        esp_err_t cleanup_err = led_strip_del(new_led);
        if (cleanup_err != ESP_OK)
        {
            ESP_LOGE("rgb_led", "LED cleanup failed: %s", esp_err_to_name(cleanup_err));
        }
        return err;
    }

    rgb_led = new_led;
    return ESP_OK;
}

esp_err_t rgb_led_set_color(uint8_t red, uint8_t green, uint8_t blue)
{
    if (rgb_led == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = led_strip_set_pixel(rgb_led, 0, red, green, blue);
    if (err != ESP_OK)
    {
        return err;
    }

    return led_strip_refresh(rgb_led);
}
