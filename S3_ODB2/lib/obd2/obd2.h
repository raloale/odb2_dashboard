#ifndef OBD2_H
#define OBD2_H

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#define OBD2_MAX_DTC 31

typedef struct {
    uint16_t ecu_id;
    size_t count;
    char codes[OBD2_MAX_DTC][6];
} obd2_dtcs_t;

esp_err_t obd2_init(void);
esp_err_t obd2_read_rpm(uint16_t *rpm, uint16_t *ecu_id);
esp_err_t obd2_read_speed(uint8_t *speed, uint16_t *ecu_id);
esp_err_t obd2_read_dtcs(obd2_dtcs_t *dtcs);

#endif
