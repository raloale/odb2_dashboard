#include "display.h"

#include <stdbool.h>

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
#define DISPLAY_CS 10
#define DISPLAY_DC 9
#define DISPLAY_RESET 8
#define DISPLAY_WIDTH 240
#define DISPLAY_HEIGHT 240
#define DISPLAY_BUFFER_LINES 20

static const char *TAG = "display";

esp_err_t display_init(void)
{
    esp_err_t ret;
    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_handle_t panel = NULL;
    bool bus_ready = false;
    bool lvgl_ready = false;

    const spi_bus_config_t bus_config = GC9A01_PANEL_BUS_SPI_CONFIG(
        DISPLAY_SCLK, DISPLAY_MOSI, DISPLAY_WIDTH * DISPLAY_BUFFER_LINES * sizeof(uint16_t));
    ESP_GOTO_ON_ERROR(spi_bus_initialize(DISPLAY_SPI_HOST, &bus_config, SPI_DMA_CH_AUTO),
                      fail, TAG, "SPI initialization failed");
    bus_ready = true;

    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = DISPLAY_CS,
        .dc_gpio_num = DISPLAY_DC,
        .spi_mode = 0,
        .pclk_hz = 10 * 1000 * 1000,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_io_spi(DISPLAY_SPI_HOST, &io_config, &io),
                      fail, TAG, "LCD IO initialization failed");

    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = DISPLAY_RESET,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_gc9a01(io, &panel_config, &panel),
                      fail, TAG, "GC9A01 creation failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_reset(panel), fail, TAG, "LCD reset failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(panel), fail, TAG, "LCD initialization failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_invert_color(panel, true), fail, TAG, "LCD inversion failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_disp_on_off(panel, true), fail, TAG, "LCD enable failed");

    const lvgl_port_cfg_t lvgl_config = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_GOTO_ON_ERROR(lvgl_port_init(&lvgl_config), fail, TAG, "LVGL initialization failed");
    lvgl_ready = true;

    const lvgl_port_display_cfg_t display_config = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = DISPLAY_WIDTH * DISPLAY_BUFFER_LINES,
        .double_buffer = false,
        .hres = DISPLAY_WIDTH,
        .vres = DISPLAY_HEIGHT,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = {
            .buff_dma = true,
            .swap_bytes = true,
        },
    };
    lv_display_t *display = lvgl_port_add_disp(&display_config);
    ESP_GOTO_ON_FALSE(display != NULL, ESP_ERR_NO_MEM, fail, TAG, "LVGL display creation failed");

    if (!lvgl_port_lock(0)) {
        ESP_LOGE(TAG, "LVGL lock failed");
        return ESP_FAIL;
    }
    lv_obj_t *screen = lv_display_get_screen_active(display);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x000000), 0);
    lv_obj_t *label = lv_label_create(screen);
    if (label == NULL) {
        lvgl_port_unlock();
        ESP_LOGE(TAG, "LVGL label creation failed");
        return ESP_ERR_NO_MEM;
    }
    lv_label_set_text(label, "GC9A01\nLVGL OK");
    lv_obj_set_style_text_color(label, lv_color_hex(0x00FFFF), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(label);
    lvgl_port_unlock();

    ESP_LOGI(TAG, "GC9A01 and LVGL initialized");
    return ESP_OK;

fail:
    if (lvgl_ready) {
        esp_err_t cleanup = lvgl_port_deinit();
        if (cleanup != ESP_OK) ESP_LOGE(TAG, "LVGL cleanup: %s", esp_err_to_name(cleanup));
    }
    if (panel != NULL) {
        esp_err_t cleanup = esp_lcd_panel_del(panel);
        if (cleanup != ESP_OK) ESP_LOGE(TAG, "Panel cleanup: %s", esp_err_to_name(cleanup));
    }
    if (io != NULL) {
        esp_err_t cleanup = esp_lcd_panel_io_del(io);
        if (cleanup != ESP_OK) ESP_LOGE(TAG, "LCD IO cleanup: %s", esp_err_to_name(cleanup));
    }
    if (bus_ready) {
        esp_err_t cleanup = spi_bus_free(DISPLAY_SPI_HOST);
        if (cleanup != ESP_OK) ESP_LOGE(TAG, "SPI cleanup: %s", esp_err_to_name(cleanup));
    }
    return ret;
}
