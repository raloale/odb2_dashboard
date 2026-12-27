#include "can1_obd_sim.h"
#include "xcanps.h"
#include "xparameters.h"
#include "xstatus.h"
#include "xil_printf.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

#define CAN1_BASEADDR ((UINTPTR)0xE0009000U)
#define CAN_FRAME_WORDS (XCANPS_MAX_FRAME_SIZE / sizeof(u32))
#define REQUEST_ID 0x7DFU
#define RESPONSE_ID 0x7E8U
#define RESPONSE_TIMEOUT_MS 900U

static XCanPs Can1;
static u32 Tx[CAN_FRAME_WORDS] __attribute__((aligned(4)));
static u32 Rx[CAN_FRAME_WORDS] __attribute__((aligned(4)));

static int wait_mode(u8 mode, u32 timeout_ms)
{
    TickType_t start = xTaskGetTickCount();
    TickType_t limit = pdMS_TO_TICKS(timeout_ms);
    if (limit == 0) limit = 1;
    while (XCanPs_GetMode(&Can1) != mode) {
        if ((xTaskGetTickCount() - start) >= limit) return XST_FAILURE;
        vTaskDelay(1);
    }
    return XST_SUCCESS;
}

static XCanPs_Config *lookup_can1(void)
{
#ifdef SDT
    return XCanPs_LookupConfig(CAN1_BASEADDR);
#else
    /* BSP classic: do not assume CAN1 is device ID 1. */
    unsigned i;
    for (i = 0; i < 2; ++i) {
        XCanPs_Config *cfg = XCanPs_LookupConfig((u16)i);
        if (cfg && cfg->BaseAddr == CAN1_BASEADDR) return cfg;
    }
    return NULL;
#endif
}

static int init_can1(void)
{
    XCanPs_Config *cfg = lookup_can1();
    if (!cfg || cfg->BaseAddr != CAN1_BASEADDR) {
        xil_printf("CAN1: config not found at 0xE0009000\r\n");
        return XST_FAILURE;
    }
    if (XCanPs_CfgInitialize(&Can1, cfg, cfg->BaseAddr) != XST_SUCCESS)
        return XST_FAILURE;
    XCanPs_Reset(&Can1);
    XCanPs_EnterMode(&Can1, XCANPS_MODE_CONFIG);
    if (wait_mode(XCANPS_MODE_CONFIG, 100) != XST_SUCCESS) return XST_FAILURE;
    /* CAN_REF_CLK = 100 MHz, 20 TQ, 80% sample point: 500 kbit/s */
    XCanPs_SetBaudRatePrescaler(&Can1, 9);
    XCanPs_SetBitTiming(&Can1, 0, 3, 14);
    /* Disable acceptance filters for this isolated bench test: accept all frames. */
    /* Reset leaves acceptance filters disabled on the test controller. */
    XCanPs_EnterMode(&Can1, XCANPS_MODE_NORMAL);
    if (wait_mode(XCANPS_MODE_NORMAL, 100) != XST_SUCCESS) return XST_FAILURE;
    return XST_SUCCESS;
}

static void pack_request(u8 pid)
{
    memset(Tx, 0, sizeof(Tx));
    Tx[0] = XCanPs_CreateIdValue(REQUEST_ID, 0, 0, 0, 0);
    Tx[1] = XCanPs_CreateDlcValue(8);
    /* CAN frame data bytes 02 01 PID 00 00 00 00 00, little-endian in u32 words. */
    Tx[2] = 0x00010002U | ((u32)pid << 16);
    Tx[3] = 0;
}

static void unpack_bytes(const u32 *frame, u8 out[8])
{
    unsigned i;
    for (i=0; i<8; ++i) out[i] = (u8)((frame[2+i/4] >> (8*(i%4))) & 0xFFU);
}

static int query_pid(u8 pid, u32 *value)
{
    TickType_t start;
    u8 bytes[8];
    pack_request(pid);
    start = xTaskGetTickCount();
    while (XCanPs_IsTxFifoFull(&Can1)) {
        if ((xTaskGetTickCount()-start) >= pdMS_TO_TICKS(200)) {
            xil_printf("PID %02x: TX FIFO full\r\n", pid); return XST_FAILURE;
        }
        vTaskDelay(1);
    }
    if (XCanPs_Send(&Can1, Tx) != XST_SUCCESS) {
        xil_printf("PID %02x: send failed\r\n", pid); return XST_FAILURE;
    }
    start = xTaskGetTickCount();
    while ((xTaskGetTickCount()-start) < pdMS_TO_TICKS(RESPONSE_TIMEOUT_MS)) {
        if (XCanPs_IsRxEmpty(&Can1)) { vTaskDelay(1); continue; }
        memset(Rx, 0, sizeof(Rx));
        if (XCanPs_Recv(&Can1, Rx) != XST_SUCCESS) continue;
        /* ID is in bits 31:21 for standard frames; IDE must be zero. */
        if ((Rx[0] & 0x00080000U) != 0) continue;
        if (((Rx[0] >> 21) & 0x7FFU) != RESPONSE_ID) continue;
        if (((Rx[1] >> 28) & 0xFU) != 8U) continue;
        unpack_bytes(Rx, bytes);
        if ((bytes[0] & 0xF0U) != 0 || bytes[0] < 3 || bytes[0] > 7) continue;
        if (bytes[1] != 0x41 || bytes[2] != pid) continue;
        xil_printf("RX 7E8: ");
        for (unsigned i=0;i<8;i++) xil_printf("%02x ", bytes[i]);
        xil_printf("\r\n");
        if (pid == 0x0C || pid == 0x10 || pid == 0x23) {
            if (bytes[0] < 4) continue;
            *value = ((u32)bytes[3] << 8) | bytes[4];
        } else *value = bytes[3];
        return XST_SUCCESS;
    }
    xil_printf("PID %02x: timeout (check wiring, ACK, bitrate, simulator)\r\n", pid);
    return XST_FAILURE;
}

int CAN1_OBD_SimulatorTest(void)
{
    static const u8 pids[] = {0x0C, 0x0D, 0x05, 0x0B, 0x10, 0x23};
    unsigned i;
    unsigned ok = 0;
    xil_printf("CAN1 OBD simulator test: NORMAL 500 kbps\r\n");
    if (init_can1() != XST_SUCCESS) {
        xil_printf("CAN1 init FAILED\r\n"); return XST_FAILURE;
    }
    for (i=0; i<sizeof(pids); ++i) {
        u32 raw=0;
        u8 pid=pids[i];
        if (query_pid(pid, &raw) == XST_SUCCESS) {
            ++ok;
            switch(pid) {
                case 0x0C: xil_printf("RPM = %lu\r\n", (unsigned long)(raw/4)); break;
                case 0x0D: xil_printf("Speed = %lu km/h\r\n", (unsigned long)raw); break;
                case 0x05: xil_printf("Coolant = %ld C\r\n", (long)raw-40L); break;
                case 0x0B: xil_printf("MAP = %lu kPa\r\n", (unsigned long)raw); break;
                case 0x10: xil_printf("MAF = %lu.%02lu g/s\r\n", (unsigned long)(raw/100), (unsigned long)(raw%100)); break;
                case 0x23: xil_printf("Rail = %lu.%01lu bar\r\n", (unsigned long)(raw/10), (unsigned long)(raw%10)); break;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    xil_printf("CAN1 OBD test: %u/%u PIDs OK\r\n", ok, (unsigned)sizeof(pids));
    /* Do not leave normal-mode CAN running after the bench diagnostic. */
    XCanPs_EnterMode(&Can1, XCANPS_MODE_CONFIG);
    return ok == sizeof(pids) ? XST_SUCCESS : XST_FAILURE;
}
