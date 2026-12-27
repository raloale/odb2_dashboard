#ifndef DASHBOARD_H
#define DASHBOARD_H
#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>
void dashboard_speedometer_create(lv_display_t *display);
void dashboard_speedometer_set(uint16_t kmh, bool valid);
void dashboard_rpm_create(lv_display_t *display);
void dashboard_rpm_set(uint16_t rpm, bool valid);
#endif
