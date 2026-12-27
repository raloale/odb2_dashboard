#include "can1_speed_bridge.h"
#include "FreeRTOS.h"
#include "task.h"
#include "xil_printf.h"
#include <string.h>

#define FRAME_WORDS (XCANPS_MAX_FRAME_SIZE / sizeof(u32))
#define PID_RPM 0x0CU
#define PID_SPEED 0x0DU

static XCanPs *device;

typedef struct {
  uint16_t value;
  TickType_t last_rx_tick;
  uint32_t sequence;
  bool has_data;
} can_reading_t;

static volatile can_reading_t speed_reading;
static volatile can_reading_t rpm_reading;

static void can_task(void *arg) {
  (void)arg;
  TickType_t next_tx = xTaskGetTickCount();
  u8 next_pid = PID_SPEED;
  u32 tx[FRAME_WORDS] __attribute__((aligned(4)));
  u32 rx[FRAME_WORDS] __attribute__((aligned(4)));
  for (;;) {
    TickType_t now = xTaskGetTickCount();
    if ((int32_t)(now - next_tx) >= 0) {
      next_tx = now + pdMS_TO_TICKS(500);
      memset(tx, 0, sizeof(tx));
      tx[0] = XCanPs_CreateIdValue(0x7DF, 0, 0, 0, 0);
      tx[1] = XCanPs_CreateDlcValue(8);
      tx[2] = ((u32)next_pid << 16) | 0x00000102U;
      if (XCanPs_Send(device, tx) != XST_SUCCESS)
        xil_printf("CAN1: TX PID %02X failed\r\n", (unsigned)next_pid);
      next_pid = next_pid == PID_SPEED ? PID_RPM : PID_SPEED;
    }
    /* Polling de recepcion; no compartir RX con otra tarea. */
    while (XCanPs_IsRxEmpty(device) == FALSE) {
      memset(rx, 0, sizeof(rx));

      if (XCanPs_Recv(device, rx) != XST_SUCCESS) {
        xil_printf("CAN1: RX failed\r\n");
        break;
      }

      u32 id = (rx[0] >> 21) & 0x7FFU;

      u8 dlc = (u8)((rx[1] >> 28) & 0x0FU);

      u8 b[8];

      for (unsigned i = 0; i < 8; i++) {
        b[i] = (u8)(rx[2 + i / 4] >> (8 * (i % 4)));
      }

      xil_printf("CAN1 RX ID=%03X DLC=%u DATA="
                 "%02X %02X %02X %02X "
                 "%02X %02X %02X %02X\r\n",
                 (unsigned)id, (unsigned)dlc, b[0], b[1], b[2], b[3], b[4],
                 b[5], b[6], b[7]);

      /*
       * Respuestas OBD-II estandar.
       */
      if (id < 0x7E8 || id > 0x7EF)
        continue;

      if (dlc < 4 || dlc > 8 || b[0] < 3 || b[0] > dlc - 1 ||
          b[1] != 0x41)
        continue;

      volatile can_reading_t *reading;
      uint16_t value;
      if (b[2] == PID_SPEED) {
        reading = &speed_reading;
        value = b[3];
      } else if (b[2] == PID_RPM && b[0] >= 4 && dlc >= 5) {
        reading = &rpm_reading;
        value = (uint16_t)(((unsigned)b[3] * 256U + b[4]) / 4U);
      } else {
        continue;
      }

      taskENTER_CRITICAL();

      reading->value = value;
      reading->last_rx_tick = xTaskGetTickCount();
      reading->has_data = true;
      ++reading->sequence;

      taskEXIT_CRITICAL();

      xil_printf("CAN1 PID %02X = %u\r\n", (unsigned)b[2], (unsigned)value);
    }
    vTaskDelay(pdMS_TO_TICKS(10) > 0 ? pdMS_TO_TICKS(10) : 1);
  }
}

void can1_speed_start(XCanPs *can) {
  device = can;
  if (!device) {
    xil_printf("CAN1: instancia NULL\r\n");
    return;
  }
  BaseType_t ok = xTaskCreate(can_task, "OBD_SPEED", 1024, NULL,
                              tskIDLE_PRIORITY + 1, NULL);
  if (ok != pdPASS)
    xil_printf("CAN1: task create failed\r\n");
}

static bool reading_snapshot(const volatile can_reading_t *reading,
                             uint32_t *last_sequence, uint16_t *value,
                             bool *valid)
{
    uint32_t current_sequence;
    TickType_t last_tick;
    uint16_t current_value;
    bool received;

    taskENTER_CRITICAL();

    current_sequence = reading->sequence;
    last_tick = reading->last_rx_tick;
    current_value = reading->value;
    received = reading->has_data;

    taskEXIT_CRITICAL();

    TickType_t now = xTaskGetTickCount();

    bool current_valid =
        received &&
        ((now - last_tick) < pdMS_TO_TICKS(3000));

    if (value != NULL)
        *value = current_value;

    if (valid != NULL)
        *valid = current_valid;

    bool changed =
        (current_sequence != *last_sequence);

    *last_sequence = current_sequence;

    return changed;
}

bool can1_speed_snapshot(uint16_t *speed, bool *valid)
{
    static uint32_t last_sequence;
    return reading_snapshot(&speed_reading, &last_sequence, speed, valid);
}

bool can1_rpm_snapshot(uint16_t *rpm, bool *valid)
{
    static uint32_t last_sequence;
    return reading_snapshot(&rpm_reading, &last_sequence, rpm, valid);
}