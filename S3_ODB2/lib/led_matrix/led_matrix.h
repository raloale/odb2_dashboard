#ifndef LED_MATRIX_H
#define LED_MATRIX_H

#include <stdint.h>

#include "esp_err.h"

#define LED_MATRIX_MAX_RPM 300

typedef enum {
    LED_MATRIX_ENCODER_LEFT,
    LED_MATRIX_ENCODER_RIGHT,
    LED_MATRIX_ENCODER_PRESS,
} led_matrix_encoder_event_t;

esp_err_t led_matrix_init(void);
esp_err_t led_matrix_set_color(uint8_t red, uint8_t green, uint8_t blue);
esp_err_t led_matrix_off(void);
esp_err_t led_matrix_rotate(uint16_t rpm, uint8_t red, uint8_t green, uint8_t blue);
esp_err_t led_matrix_encoder_start(void);
esp_err_t led_matrix_encoder_event(led_matrix_encoder_event_t event);

#endif
