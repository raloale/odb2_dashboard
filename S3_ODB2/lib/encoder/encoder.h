#ifndef ENCODER_H
#define ENCODER_H

#include "esp_err.h"

typedef enum {
    ENCODER_LEFT,
    ENCODER_RIGHT,
    ENCODER_PRESS,
    ENCODER_RELEASE,
} encoder_event_t;

typedef void (*encoder_callback_t)(encoder_event_t event, void *context);

esp_err_t encoder_init(encoder_callback_t callback, void *context);

#endif
