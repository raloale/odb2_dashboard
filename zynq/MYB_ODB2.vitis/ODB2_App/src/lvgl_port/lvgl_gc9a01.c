#include "lvgl_gc9a01.h"
#include "FreeRTOS.h"
#include "gc9a01.h"
#include "gc9a01_port.h"
#include "task.h"
#include "xil_printf.h"
#include <stdint.h>
#include <string.h>

#include "can1_speed_bridge.h"
#include "dashboard.h"

#define W 240
#define H 240
#define LINES 20
static uint8_t buf0[W * LINES * 2];
static uint8_t buf1[W * LINES * 2];
static uint8_t txline[W * 2];
static lv_display_t *disp[2];

static uint32_t lvgl_get_tick_ms(void) {
  return (uint32_t)xTaskGetTickCount() * (uint32_t)portTICK_PERIOD_MS;
}

static void flush_cb(lv_display_t *d, const lv_area_t *area, uint8_t *px) {
  static uint32_t flush_count = 0;

  flush_count++;

  if ((flush_count % 20) == 0) {
    xil_printf("[FLUSH] count=%lu display=%u "
               "area=(%d,%d)-(%d,%d)\r\n",
               (unsigned long)flush_count,
               (unsigned)(uintptr_t)lv_display_get_user_data(d), area->x1,
               area->y1, area->x2, area->y2);
  }
  unsigned id = (unsigned)(uintptr_t)lv_display_get_user_data(d);
  int rc = -1;
  int x1 = area->x1, y1 = area->y1, x2 = area->x2, y2 = area->y2;
  if (id > 1 || x1 < 0 || y1 < 0 || x2 >= W || y2 >= H || x2 < x1 || y2 < y1)
    goto done;
  rc = gc9a01_set_window((uint8_t)id, x1, y1, x2, y2);
  if (rc != 0)
    goto done;
  rc = gc9a01_port_begin_ramwr((uint8_t)id);
  if (rc != 0)
    goto done;
  unsigned width = (unsigned)(x2 - x1 + 1);
  for (int y = y1; y <= y2; ++y) {
    const uint8_t *src = px + (size_t)(y - y1) * width * 2;
    /* LVGL RGB565 memory order is little-endian on Cortex-A9;
       GC9A01 expects most-significant byte first over SPI. */
    for (unsigned x = 0; x < width; ++x) {
      txline[2 * x] = src[2 * x + 1];
      txline[2 * x + 1] = src[2 * x];
    }
    rc = gc9a01_port_write_raw(txline, width * 2);
    if (rc != 0)
      break;
  }
  int end_rc = gc9a01_port_end();
  if (rc == 0)
    rc = end_rc;
done:
  if (rc != 0)
    xil_printf("LVGL flush error display %u rc=%d\r\n", id, rc);
  lv_display_flush_ready(d);
}

void vLvglGc9a01Task(void *arg) {
  (void)arg;

  xil_printf("[LVGL] Task started\r\n");

  /*
   * Inicializar SPI/GPIO
   */
  xil_printf("[LVGL] Initializing SPI/GPIO...\r\n");

  int rc = gc9a01_port_init();

  xil_printf("[LVGL] SPI/GPIO init result: %d\r\n", rc);

  if (rc != 0) {
    xil_printf("[LVGL] ERROR: port init\r\n");
    vTaskDelete(NULL);
    return;
  }

  /*
   * Inicializar pantalla 0
   */
  xil_printf("[LVGL] Initializing display 0...\r\n");

  rc = gc9a01_init(0);

  xil_printf("[LVGL] Display 0 init result: %d\r\n", rc);

  if (rc != 0) {
    vTaskDelete(NULL);
    return;
  }

  /*
   * Inicializar pantalla 1
   */
  xil_printf("[LVGL] Initializing display 1...\r\n");

  rc = gc9a01_init(1);

  xil_printf("[LVGL] Display 1 init result: %d\r\n", rc);

  if (rc != 0) {
    vTaskDelete(NULL);
    return;
  }

  /*
   * Inicializar LVGL
   */
  xil_printf("[LVGL] Calling lv_init()...\r\n");

  lv_init();
  lv_tick_set_cb(lvgl_get_tick_ms);

  xil_printf("[LVGL] lv_init() OK\r\n");
  for (unsigned i = 0; i < 2; ++i) {
    xil_printf("[LVGL] Creating display %u...\r\n", (unsigned)i);

    disp[i] = lv_display_create(W, H);

    if (!disp[i]) {
      xil_printf("LVGL display allocation failed\r\n");
      vTaskDelete(NULL);
      return;
    }

    xil_printf("[LVGL] Display %u created: %p\r\n", (unsigned)i,
               (void *)disp[i]);

    lv_display_set_color_format(disp[i], LV_COLOR_FORMAT_RGB565);
    lv_display_set_user_data(disp[i], (void *)(uintptr_t)i);
    lv_display_set_flush_cb(disp[i], flush_cb);
    lv_display_set_buffers(disp[i], i == 0 ? buf0 : buf1, NULL, sizeof(buf0),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
  }
  /*
   * Pantalla 0: velocimetro circular
   */
  xil_printf("[LVGL] Creating speedometer...\r\n");
   
  dashboard_speedometer_create(disp[0]);

  xil_printf("[LVGL] Speedometer created\r\n");
  /*
   * Pantalla 1: cuentarrevoluciones
   */
  dashboard_rpm_create(disp[1]);

  xil_printf("[LVGL] Entering main loop\r\n");
  for (;;) {
    static uint16_t previous_speed = 0;
    static uint16_t previous_rpm = 0;
    static bool previous_speed_valid = false;
    static bool previous_rpm_valid = false;
    static bool first_update = true;

    uint16_t kmh = 0;
    uint16_t rpm = 0;
    bool speed_valid = false;
    bool rpm_valid = false;

    can1_speed_snapshot(&kmh, &speed_valid);
    can1_rpm_snapshot(&rpm, &rpm_valid);

    if (first_update || kmh != previous_speed || speed_valid != previous_speed_valid) {
      dashboard_speedometer_set(kmh, speed_valid);

      xil_printf("[LVGL] Speed updated: %u km/h, valid=%u\r\n", (unsigned)kmh,
                 (unsigned)speed_valid);

      previous_speed = kmh;
      previous_speed_valid = speed_valid;
    }
    if (first_update || rpm != previous_rpm || rpm_valid != previous_rpm_valid) {
      dashboard_rpm_set(rpm, rpm_valid);

      xil_printf("[LVGL] RPM updated: %u, valid=%u\r\n", (unsigned)rpm,
                 (unsigned)rpm_valid);

      previous_rpm = rpm;
      previous_rpm_valid = rpm_valid;
    }
    first_update = false;
    (void)lv_timer_handler();
    static unsigned counter = 0;

    if (++counter >= 200) {
      counter = 0;

      xil_printf("[LVGL] Alive\r\n");
    }
    vTaskDelay(pdMS_TO_TICKS(5) > 0 ? pdMS_TO_TICKS(5) : 1);
  }
}
