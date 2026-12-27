#include "can1_loopback.h"
#include "xcanps.h"
#include "xparameters.h"
#include "xstatus.h"
#include "xil_printf.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

#define CAN1_BASE 0xE0009000U
#define CAN_TEST_ID 0x321U
#define CAN_WORDS (XCANPS_MAX_FRAME_SIZE / sizeof(u32))
#define RX_TIMEOUT_MS 1000U
#define TX_TIMEOUT_MS 1000U

/* One owner of CAN1 only. Do not run concurrently with any other CAN task. */
static XCanPs Can1;
static u32 Tx[CAN_WORDS] __attribute__((aligned(4)));
static u32 Rx[CAN_WORDS] __attribute__((aligned(4)));

static int WaitMode(XCanPs *c, u8 mode, unsigned timeoutMs)
{
    TickType_t start = xTaskGetTickCount();
    TickType_t limit = pdMS_TO_TICKS(timeoutMs);
    if (limit == 0) limit = 1;
    while (XCanPs_GetMode(c) != mode) {
        if ((xTaskGetTickCount() - start) >= limit) return XST_FAILURE;
        vTaskDelay(1);
    }
    return XST_SUCCESS;
}

int CAN1_LoopbackRun(void)
{
    XCanPs_Config *cfg;
    int status = XST_FAILURE;
    unsigned i;
    TickType_t start;

    /* Vitis 2024.2 may generate either SDT base-address or classic ID flow. */
#ifdef SDT
    cfg = XCanPs_LookupConfig(CAN1_BASE);
#else
    /* Lookup by base address is not available in classic BSP; scan config IDs. */
    cfg = NULL;
    for (i = 0; i < 2; ++i) {
        XCanPs_Config *candidate = XCanPs_LookupConfig((u16)i);
        if (candidate != NULL && candidate->BaseAddr == CAN1_BASE) {
            cfg = candidate;
            break;
        }
    }
#endif
    if (cfg == NULL || cfg->BaseAddr != CAN1_BASE) {
        xil_printf("CAN1 LB: config for 0xE0009000 not found\r\n");
        return XST_FAILURE;
    }
    if (XCanPs_CfgInitialize(&Can1, cfg, cfg->BaseAddr) != XST_SUCCESS) {
        xil_printf("CAN1 LB: CfgInitialize failed\r\n");
        return XST_FAILURE;
    }
    XCanPs_Reset(&Can1);
    XCanPs_EnterMode(&Can1, XCANPS_MODE_CONFIG);
    if (WaitMode(&Can1, XCANPS_MODE_CONFIG, 100) != XST_SUCCESS) goto done;

    /* 100 MHz / ((9+1) * (1+15+4)) = 500 kbit/s, sample point 80%. */
    XCanPs_SetBaudRatePrescaler(&Can1, 9);
    XCanPs_SetBitTiming(&Can1, 0, 3, 14);
    XCanPs_EnterMode(&Can1, XCANPS_MODE_LOOPBACK);
    if (WaitMode(&Can1, XCANPS_MODE_LOOPBACK, 100) != XST_SUCCESS) goto done;

    memset(Tx, 0, sizeof(Tx)); memset(Rx, 0, sizeof(Rx));
    Tx[0] = XCanPs_CreateIdValue(CAN_TEST_ID, 0, 0, 0, 0);
    Tx[1] = XCanPs_CreateDlcValue(8);
    Tx[2] = 0x44332211U;
    Tx[3] = 0x88776655U;

    start = xTaskGetTickCount();
    while (XCanPs_IsTxFifoFull(&Can1)) {
        if ((xTaskGetTickCount()-start) >= pdMS_TO_TICKS(TX_TIMEOUT_MS)) goto done;
        vTaskDelay(1);
    }
    if (XCanPs_Send(&Can1, Tx) != XST_SUCCESS) goto done;
    start = xTaskGetTickCount();
    while (XCanPs_IsRxEmpty(&Can1)) {
        if ((xTaskGetTickCount()-start) >= pdMS_TO_TICKS(RX_TIMEOUT_MS)) goto done;
        vTaskDelay(1);
    }
    if (XCanPs_Recv(&Can1, Rx) != XST_SUCCESS) goto done;
    if (memcmp(Tx, Rx, sizeof(Tx)) == 0) {
        xil_printf("CAN1 LB: PASS ID=0x321 DLC=8\r\n");
        status = XST_SUCCESS;
    } else {
        xil_printf("CAN1 LB: FAIL frame mismatch\r\n");
        xil_printf("TX: %08lx %08lx %08lx %08lx\r\n",
                   (unsigned long)Tx[0],(unsigned long)Tx[1],(unsigned long)Tx[2],(unsigned long)Tx[3]);
        xil_printf("RX: %08lx %08lx %08lx %08lx\r\n",
                   (unsigned long)Rx[0],(unsigned long)Rx[1],(unsigned long)Rx[2],(unsigned long)Rx[3]);
    }
done:
    if (status != XST_SUCCESS) xil_printf("CAN1 LB: FAIL / timeout\r\n");
    /* Leave peripheral in config mode so it does not transmit on the bus. */
    XCanPs_EnterMode(&Can1, XCANPS_MODE_CONFIG);
    return status;
}
