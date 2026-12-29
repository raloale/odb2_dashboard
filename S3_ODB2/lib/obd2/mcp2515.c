#include "mcp2515.h"

#include <stdbool.h>
#include <string.h>

#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MCP_SPI_HOST SPI2_HOST
#define MCP_SCK 4
#define MCP_MOSI 5
#define MCP_MISO 6
#define MCP_CS 7

#define CMD_RESET 0xC0
#define CMD_READ 0x03
#define CMD_WRITE 0x02
#define CMD_MODIFY 0x05
#define CMD_RTS_TX0 0x81
#define REG_CANSTAT 0x0E
#define REG_CANCTRL 0x0F
#define REG_CNF3 0x28
#define REG_CANINTE 0x2B
#define REG_CANINTF 0x2C
#define REG_EFLG 0x2D
#define REG_TXB0CTRL 0x30
#define REG_TXB0SIDH 0x31
#define REG_RXB0CTRL 0x60
#define REG_RXB0SIDH 0x61
#define REG_RXB1CTRL 0x70
#define REG_RXB1SIDH 0x71
#define MODE_MASK 0xE0
#define MODE_CONFIG 0x80
#define MODE_NORMAL 0x00

static const char *TAG = "mcp2515";
static spi_device_handle_t device;

static esp_err_t transfer(const uint8_t *tx, uint8_t *rx, size_t length)
{
    spi_transaction_t transaction = {
        .length = length * 8,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };
    return spi_device_polling_transmit(device, &transaction);
}

static esp_err_t read_regs(uint8_t address, uint8_t *data, size_t length)
{
    if (length > 13) {
        return ESP_ERR_INVALID_SIZE;
    }
    uint8_t tx[15] = { CMD_READ, address };
    uint8_t rx[15] = { 0 };
    esp_err_t err = transfer(tx, rx, length + 2);
    if (err == ESP_OK) {
        memcpy(data, rx + 2, length);
    }
    return err;
}

static esp_err_t write_regs(uint8_t address, const uint8_t *data, size_t length)
{
    if (length > 13) {
        return ESP_ERR_INVALID_SIZE;
    }
    uint8_t tx[15] = { CMD_WRITE, address };
    memcpy(tx + 2, data, length);
    return transfer(tx, NULL, length + 2);
}

static esp_err_t modify_reg(uint8_t address, uint8_t mask, uint8_t value)
{
    uint8_t tx[] = { CMD_MODIFY, address, mask, value };
    return transfer(tx, NULL, sizeof(tx));
}

static esp_err_t set_mode(uint8_t mode)
{
    esp_err_t err = modify_reg(REG_CANCTRL, MODE_MASK, mode);
    if (err != ESP_OK) {
        return err;
    }
    int64_t deadline = esp_timer_get_time() + 100000;
    do {
        uint8_t status;
        err = read_regs(REG_CANSTAT, &status, 1);
        if (err != ESP_OK) {
            return err;
        }
        if ((status & MODE_MASK) == mode) {
            return ESP_OK;
        }
        vTaskDelay(1);
    } while (esp_timer_get_time() < deadline);
    return ESP_ERR_TIMEOUT;
}

esp_err_t mcp2515_init(void)
{
    if (device != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    spi_bus_config_t bus = {
        .mosi_io_num = MCP_MOSI,
        .miso_io_num = MCP_MISO,
        .sclk_io_num = MCP_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    spi_device_interface_config_t config = {
        .clock_speed_hz = 1000000,
        .mode = 0,
        .spics_io_num = MCP_CS,
        .queue_size = 1,
    };
    esp_err_t err = spi_bus_initialize(MCP_SPI_HOST, &bus, SPI_DMA_DISABLED);
    if (err != ESP_OK) {
        return err;
    }
    err = spi_bus_add_device(MCP_SPI_HOST, &config, &device);
    if (err != ESP_OK) {
        esp_err_t cleanup = spi_bus_free(MCP_SPI_HOST);
        if (cleanup != ESP_OK) {
            ESP_LOGE(TAG, "SPI bus cleanup: %s", esp_err_to_name(cleanup));
        }
        return err;
    }

    const uint8_t reset = CMD_RESET;
    err = transfer(&reset, NULL, 1);
    if (err == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(10) + 1);
        err = set_mode(MODE_CONFIG);
    }
    if (err == ESP_OK) {
        /* 8 MHz oscillator, 500 kbit/s, 8 time quanta, 75% sample point. */
        const uint8_t timing[] = { 0x01, 0x98, 0x00 };
        err = write_regs(REG_CNF3, timing, sizeof(timing));
    }
    if (err == ESP_OK) {
        const uint8_t mask[] = { 0xFF, 0x08, 0, 0 };
        const uint8_t filter[] = { 0xFD, 0x00, 0, 0 };
        const uint8_t masks[] = { 0x20, 0x24 };
        const uint8_t filters[] = { 0x00, 0x04, 0x08, 0x10, 0x14, 0x18 };
        for (size_t i = 0; i < sizeof(masks) && err == ESP_OK; i++) {
            err = write_regs(masks[i], mask, sizeof(mask));
        }
        for (size_t i = 0; i < sizeof(filters) && err == ESP_OK; i++) {
            err = write_regs(filters[i], filter, sizeof(filter));
        }
    }
    if (err == ESP_OK) {
        uint8_t rx0 = 0x04;
        uint8_t rx1 = 0;
        uint8_t interrupts = 0;
        err = write_regs(REG_RXB0CTRL, &rx0, 1);
        if (err == ESP_OK) err = write_regs(REG_RXB1CTRL, &rx1, 1);
        if (err == ESP_OK) err = write_regs(REG_CANINTE, &interrupts, 1);
        if (err == ESP_OK) err = write_regs(REG_CANINTF, &interrupts, 1);
    }
    if (err == ESP_OK) {
        err = set_mode(MODE_NORMAL);
    }
    if (err != ESP_OK) {
        esp_err_t cleanup = spi_bus_remove_device(device);
        if (cleanup == ESP_OK) {
            device = NULL;
            cleanup = spi_bus_free(MCP_SPI_HOST);
        }
        if (cleanup != ESP_OK) {
            ESP_LOGE(TAG, "SPI cleanup: %s", esp_err_to_name(cleanup));
        }
    }
    return err;
}

esp_err_t mcp2515_send(const mcp2515_frame_t *frame, uint32_t timeout_ms)
{
    if (device == NULL) return ESP_ERR_INVALID_STATE;
    if (frame == NULL || frame->id > 0x7FF || frame->length > 8) return ESP_ERR_INVALID_ARG;

    uint8_t ctrl;
    esp_err_t err = read_regs(REG_TXB0CTRL, &ctrl, 1);
    if (err != ESP_OK) return err;
    if (ctrl & 0x08) return ESP_ERR_INVALID_STATE;
    ctrl = 0;
    err = write_regs(REG_TXB0CTRL, &ctrl, 1);
    if (err != ESP_OK) return err;

    uint8_t data[13] = {
        (uint8_t)(frame->id >> 3),
        (uint8_t)(frame->id << 5),
        0, 0, frame->length
    };
    memcpy(data + 5, frame->data, frame->length);
    err = write_regs(REG_TXB0SIDH, data, sizeof(data));
    if (err != ESP_OK) return err;
    err = modify_reg(REG_CANINTF, 0x04, 0);
    if (err != ESP_OK) return err;
    const uint8_t rts = CMD_RTS_TX0;
    err = transfer(&rts, NULL, 1);
    if (err != ESP_OK) return err;

    int64_t deadline = esp_timer_get_time() + (int64_t)timeout_ms * 1000;
    do {
        err = read_regs(REG_TXB0CTRL, &ctrl, 1);
        if (err != ESP_OK) return err;
        if (!(ctrl & 0x08)) {
            return (ctrl & 0x70) ? ESP_FAIL : ESP_OK;
        }
        vTaskDelay(1);
    } while (esp_timer_get_time() < deadline);

    err = modify_reg(REG_TXB0CTRL, 0x08, 0);
    if (err != ESP_OK) return err;
    err = read_regs(REG_TXB0CTRL, &ctrl, 1);
    if (err != ESP_OK) return err;
    return (ctrl & 0x08) ? ESP_FAIL : ESP_ERR_TIMEOUT;
}

esp_err_t mcp2515_receive(mcp2515_frame_t *frame)
{
    if (device == NULL) return ESP_ERR_INVALID_STATE;
    if (frame == NULL) return ESP_ERR_INVALID_ARG;

    uint8_t flags;
    esp_err_t err = read_regs(REG_EFLG, &flags, 1);
    if (err != ESP_OK) return err;
    if (flags & 0xC0) {
        err = modify_reg(REG_EFLG, 0xC0, 0);
        return err == ESP_OK ? ESP_ERR_INVALID_SIZE : err;
    }
    err = read_regs(REG_CANINTF, &flags, 1);
    if (err != ESP_OK) return err;
    if (!(flags & 0x03)) return ESP_ERR_NOT_FOUND;

    uint8_t selected = (flags & 0x01) ? 0x01 : 0x02;
    uint8_t ctrl;
    err = read_regs(selected == 0x01 ? REG_RXB0CTRL : REG_RXB1CTRL, &ctrl, 1);
    if (err != ESP_OK) return err;
    uint8_t data[13];
    err = read_regs(selected == 0x01 ? REG_RXB0SIDH : REG_RXB1SIDH,
                    data, sizeof(data));
    if (err != ESP_OK) return err;
    err = modify_reg(REG_CANINTF, selected, 0);
    if (err != ESP_OK) return err;
    if ((data[1] & 0x08) || (ctrl & 0x08) || (data[4] & 0x0F) > 8) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    frame->id = ((uint16_t)data[0] << 3) | (data[1] >> 5);
    frame->length = data[4] & 0x0F;
    memcpy(frame->data, data + 5, frame->length);
    return ESP_OK;
}
