#include "lvgl_gc9a01.h"
#include "gc9a01.h"
#include "gc9a01_port.h"
#include "FreeRTOS.h"
#include "task.h"
#include "xil_printf.h"
#include <stdint.h>
#include <string.h>

#define W 240
#define H 240
#define LINES 20
static uint8_t buf0[W * LINES * 2];
static uint8_t buf1[W * LINES * 2];
static uint8_t txline[W * 2];
static lv_display_t *disp[2];

static void flush_cb(lv_display_t *d, const lv_area_t *area, uint8_t *px)
{
    unsigned id = (unsigned)(uintptr_t)lv_display_get_user_data(d);
    int rc = -1;
    int x1 = area->x1, y1 = area->y1, x2 = area->x2, y2 = area->y2;
    if (id > 1 || x1 < 0 || y1 < 0 || x2 >= W || y2 >= H || x2 < x1 || y2 < y1) goto done;
    rc = gc9a01_set_window((uint8_t)id, x1, y1, x2, y2);
    if (rc != 0) goto done;
    rc = gc9a01_port_begin_ramwr((uint8_t)id);
    if (rc != 0) goto done;
    unsigned width = (unsigned)(x2 - x1 + 1);
    for (int y = y1; y <= y2; ++y) {
        const uint8_t *src = px + (size_t)(y - y1) * width * 2;
        /* LVGL RGB565 memory order is little-endian on Cortex-A9;
           GC9A01 expects most-significant byte first over SPI. */
        for (unsigned x = 0; x < width; ++x) {
            txline[2*x] = src[2*x + 1];
            txline[2*x + 1] = src[2*x];
        }
        rc = gc9a01_port_write_raw(txline, width * 2);
        if (rc != 0) break;
    }
    int end_rc = gc9a01_port_end();
    if (rc == 0) rc = end_rc;
done:
    if (rc != 0) xil_printf("LVGL flush error display %u rc=%d\r\n", id, rc);
    lv_display_flush_ready(d);
}

static void make_screen(lv_display_t *d, const char *title, uint32_t color)
{
    lv_obj_t *root = lv_display_get_screen_active(d);
    lv_obj_set_style_bg_color(root, lv_color_hex(color), 0);
    lv_obj_t *label = lv_label_create(root);
    lv_label_set_text(label, title);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_style_text_font(label, LV_FONT_DEFAULT, 0);
    lv_obj_center(label);
}

void vLvglGc9a01Task(void *arg)
{
    (void)arg;
    int rc = gc9a01_port_init();
    if (rc != 0) { xil_printf("GC9A01 port error %d\r\n", rc); vTaskDelete(NULL); return; }
    for (unsigned i = 0; i < 2; ++i) {
        rc = gc9a01_init(i);
        if (rc != 0) { xil_printf("GC9A01 init %u error %d\r\n", i, rc); vTaskDelete(NULL); return; }
    }
    lv_init();
    for (unsigned i = 0; i < 2; ++i) {
        disp[i] = lv_display_create(W, H);
        if (!disp[i]) { xil_printf("LVGL display allocation failed\r\n"); vTaskDelete(NULL); return; }
        lv_display_set_color_format(disp[i], LV_COLOR_FORMAT_RGB565);
        lv_display_set_user_data(disp[i], (void *)(uintptr_t)i);
        lv_display_set_flush_cb(disp[i], flush_cb);
        lv_display_set_buffers(disp[i], i == 0 ? buf0 : buf1, NULL,
                               sizeof(buf0), LV_DISPLAY_RENDER_MODE_PARTIAL);
    }
    make_screen(disp[0], "VELOCIDAD", 0x102E55);
    make_screen(disp[1], "RPM", 0x501A30);
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        TickType_t now = xTaskGetTickCount();
        TickType_t delta = now - last;
        last = now;
        lv_tick_inc((uint32_t)delta * (uint32_t)portTICK_PERIOD_MS);
        (void)lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5) > 0 ? pdMS_TO_TICKS(5) : 1);
    }
}
