#include "display.h"

#include <stdbool.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_lcd_gc9a01.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

#define DISPLAY_SPI_HOST SPI3_HOST
#define DISPLAY_SCLK 12
#define DISPLAY_MOSI 11
#define DISPLAY1_CS 10
#define DISPLAY2_CS 13
#define DISPLAY_DC 9
#define DISPLAY_RESET 8
#define DISPLAY_COUNT 2
#define DISPLAY_WIDTH 240
#define DISPLAY_HEIGHT 240
#define DISPLAY_BUFFER_LINES 20

static const char *TAG = "display";

esp_err_t display_init(void)
{
    esp_err_t ret;
    esp_lcd_panel_io_handle_t io[DISPLAY_COUNT] = { NULL };
    esp_lcd_panel_handle_t panel[DISPLAY_COUNT] = { NULL };
    lv_display_t *display[DISPLAY_COUNT] = { NULL };
    const int cs_pins[DISPLAY_COUNT] = { DISPLAY1_CS, DISPLAY2_CS };
    const char *labels[DISPLAY_COUNT] = { "GC9A01 1\nLVGL OK", "GC9A01 2\nLVGL OK" };
    bool cs_ready = false;
    bool bus_ready = false;
    bool lvgl_ready = false;
    bool lvgl_locked = false;

    ESP_GOTO_ON_ERROR(gpio_set_level(DISPLAY1_CS, 1), fail, TAG, "LCD 1 CS level failed");
    ESP_GOTO_ON_ERROR(gpio_set_level(DISPLAY2_CS, 1), fail, TAG, "LCD 2 CS level failed");
    const gpio_config_t cs_config = {
        .pin_bit_mask = (1ULL << DISPLAY1_CS) | (1ULL << DISPLAY2_CS),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_GOTO_ON_ERROR(gpio_config(&cs_config), fail, TAG, "LCD CS initialization failed");
    cs_ready = true;

    const spi_bus_config_t bus_config = GC9A01_PANEL_BUS_SPI_CONFIG(
        DISPLAY_SCLK, DISPLAY_MOSI, DISPLAY_WIDTH * DISPLAY_BUFFER_LINES * sizeof(uint16_t));
    ESP_GOTO_ON_ERROR(spi_bus_initialize(DISPLAY_SPI_HOST, &bus_config, SPI_DMA_CH_AUTO),
                      fail, TAG, "SPI initialization failed");
    bus_ready = true;

    for (size_t i = 0; i < DISPLAY_COUNT; i++) {
        const esp_lcd_panel_io_spi_config_t io_config = {
            .cs_gpio_num = cs_pins[i],
            .dc_gpio_num = DISPLAY_DC,
            .spi_mode = 0,
            .pclk_hz = 10 * 1000 * 1000,
            .trans_queue_depth = 10,
            .lcd_cmd_bits = 8,
            .lcd_param_bits = 8,
        };
        ESP_GOTO_ON_ERROR(esp_lcd_new_panel_io_spi(DISPLAY_SPI_HOST, &io_config, &io[i]),
                          fail, TAG, "LCD %u IO initialization failed", (unsigned)(i + 1));
    }

    for (size_t i = 0; i < DISPLAY_COUNT; i++) {
        const esp_lcd_panel_dev_config_t panel_config = {
            .reset_gpio_num = i == 0 ? DISPLAY_RESET : -1,
            .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
            .bits_per_pixel = 16,
        };
        ESP_GOTO_ON_ERROR(esp_lcd_new_panel_gc9a01(io[i], &panel_config, &panel[i]),
                          fail, TAG, "GC9A01 %u creation failed", (unsigned)(i + 1));
        /* The first reset is shared; the second panel uses an SPI software reset. */
        ESP_GOTO_ON_ERROR(esp_lcd_panel_reset(panel[i]), fail, TAG, "LCD %u reset failed", (unsigned)(i + 1));
        ESP_GOTO_ON_ERROR(esp_lcd_panel_init(panel[i]), fail, TAG, "LCD %u initialization failed", (unsigned)(i + 1));
        ESP_GOTO_ON_ERROR(esp_lcd_panel_invert_color(panel[i], true), fail, TAG, "LCD %u inversion failed", (unsigned)(i + 1));
        ESP_GOTO_ON_ERROR(esp_lcd_panel_disp_on_off(panel[i], true), fail, TAG, "LCD %u enable failed", (unsigned)(i + 1));
    }

    const lvgl_port_cfg_t lvgl_config = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_GOTO_ON_ERROR(lvgl_port_init(&lvgl_config), fail, TAG, "LVGL initialization failed");
    lvgl_ready = true;

    ESP_GOTO_ON_FALSE(lvgl_port_lock(0), ESP_FAIL, fail, TAG, "LVGL lock failed");
    lvgl_locked = true;
    for (size_t i = 0; i < DISPLAY_COUNT; i++) {
        const lvgl_port_display_cfg_t display_config = {
            .io_handle = io[i],
            .panel_handle = panel[i],
            .buffer_size = DISPLAY_WIDTH * DISPLAY_BUFFER_LINES,
            .double_buffer = false,
            .hres = DISPLAY_WIDTH,
            .vres = DISPLAY_HEIGHT,
            .rotation = { .mirror_x = true },
            .color_format = LV_COLOR_FORMAT_RGB565,
            .flags = {
                .buff_dma = true,
                .swap_bytes = true,
            },
        };
        display[i] = lvgl_port_add_disp(&display_config);
        ESP_GOTO_ON_FALSE(display[i] != NULL, ESP_ERR_NO_MEM, fail, TAG,
                          "LVGL display %u creation failed", (unsigned)(i + 1));

        lv_obj_t *screen = lv_display_get_screen_active(display[i]);
        lv_obj_set_style_bg_color(screen, lv_color_hex(0x000000), 0);
        lv_obj_t *label = lv_label_create(screen);
        ESP_GOTO_ON_FALSE(label != NULL, ESP_ERR_NO_MEM, fail, TAG,
                          "LVGL label %u creation failed", (unsigned)(i + 1));
        lv_label_set_text(label, labels[i]);
        lv_obj_set_style_text_color(label, lv_color_hex(0x00FFFF), 0);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(label);
    }
    lvgl_port_unlock();

    ESP_LOGI(TAG, "Both GC9A01 displays and LVGL initialized");
    return ESP_OK;

fail:
    for (size_t i = 0; i < DISPLAY_COUNT; i++) {
        if (display[i] != NULL) {
            const esp_lcd_panel_io_callbacks_t callbacks = { 0 };
            esp_err_t cleanup = esp_lcd_panel_io_register_event_callbacks(io[i], &callbacks, NULL);
            if (cleanup != ESP_OK) ESP_LOGE(TAG, "LCD callback cleanup: %s", esp_err_to_name(cleanup));
            cleanup = lvgl_port_remove_disp(display[i]);
            if (cleanup != ESP_OK) ESP_LOGE(TAG, "LVGL display cleanup: %s", esp_err_to_name(cleanup));
        }
    }
    if (lvgl_locked) lvgl_port_unlock();
    if (lvgl_ready) {
        esp_err_t cleanup = lvgl_port_deinit();
        if (cleanup != ESP_OK) ESP_LOGE(TAG, "LVGL cleanup: %s", esp_err_to_name(cleanup));
    }
    for (size_t i = DISPLAY_COUNT; i > 0; i--) {
        if (panel[i - 1] != NULL) {
            esp_err_t cleanup = esp_lcd_panel_del(panel[i - 1]);
            if (cleanup != ESP_OK) ESP_LOGE(TAG, "Panel cleanup: %s", esp_err_to_name(cleanup));
        }
        if (io[i - 1] != NULL) {
            esp_err_t cleanup = esp_lcd_panel_io_del(io[i - 1]);
            if (cleanup != ESP_OK) ESP_LOGE(TAG, "LCD IO cleanup: %s", esp_err_to_name(cleanup));
        }
    }
    if (bus_ready) {
        esp_err_t cleanup = spi_bus_free(DISPLAY_SPI_HOST);
        if (cleanup != ESP_OK) ESP_LOGE(TAG, "SPI cleanup: %s", esp_err_to_name(cleanup));
    }
    if (cs_ready) {
        for (size_t i = 0; i < DISPLAY_COUNT; i++) {
            esp_err_t cleanup = gpio_reset_pin(cs_pins[i]);
            if (cleanup != ESP_OK) ESP_LOGE(TAG, "LCD CS cleanup: %s", esp_err_to_name(cleanup));
        }
    }
    return ret;
}
