#ifndef CAN1_SPEED_BRIDGE_H
#define CAN1_SPEED_BRIDGE_H
#include "xcanps.h"
#include <stdbool.h>
#include <stdint.h>
/* Reutiliza una instancia CAN1 YA inicializada y en modo normal a 500 kbit/s. */
void can1_speed_start(XCanPs *can);
/* Llamar SOLO desde la tarea LVGL, nunca desde la tarea CAN. */
bool can1_speed_snapshot(uint16_t *speed, bool *valid);
bool can1_rpm_snapshot(uint16_t *rpm, bool *valid);
#endif
