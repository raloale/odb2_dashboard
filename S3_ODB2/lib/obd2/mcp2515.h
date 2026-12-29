#ifndef MCP2515_H
#define MCP2515_H

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

typedef struct {
    uint16_t id;
    uint8_t length;
    uint8_t data[8];
} mcp2515_frame_t;

esp_err_t mcp2515_init(void);
esp_err_t mcp2515_send(const mcp2515_frame_t *frame, uint32_t timeout_ms);
esp_err_t mcp2515_receive(mcp2515_frame_t *frame);

#endif
