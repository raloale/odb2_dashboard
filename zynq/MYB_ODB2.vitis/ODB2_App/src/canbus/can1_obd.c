#include "can1_obd.h"
#include "xcanps.h"
#include "xparameters.h"
#include "xstatus.h"
#include "xil_printf.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

#include "can1_speed_bridge.h"

#define CAN1_BASEADDR ((UINTPTR)0xE0009000U)
#define FRAME_WORDS (XCANPS_MAX_FRAME_SIZE / sizeof(u32))
#define PERIOD_MS 5000U
#define RX_TIMEOUT_MS 800U
static XCanPs Can1;
static u32 Tx[FRAME_WORDS] __attribute__((aligned(4)));
static u32 Rx[FRAME_WORDS] __attribute__((aligned(4)));

static XCanPs_Config *lookup(void) {
#ifdef SDT
    return XCanPs_LookupConfig(CAN1_BASEADDR);
#else
    for (u16 i=0; i<2; ++i) {
        XCanPs_Config *c = XCanPs_LookupConfig(i);
        if (c && c->BaseAddr == CAN1_BASEADDR) return c;
    }
    return NULL;
#endif
}
static int wait_mode(u8 mode) {
    TickType_t t=xTaskGetTickCount();
    while (XCanPs_GetMode(&Can1)!=mode) {
        if (xTaskGetTickCount()-t >= pdMS_TO_TICKS(100)) return XST_FAILURE;
        vTaskDelay(1);
    }
    return XST_SUCCESS;
}
static int initialize(void) {
    XCanPs_Config *cfg=lookup();
    if (!cfg || cfg->BaseAddr!=CAN1_BASEADDR) return XST_FAILURE;
    if (XCanPs_CfgInitialize(&Can1,cfg,cfg->BaseAddr)!=XST_SUCCESS) return XST_FAILURE;
    XCanPs_Reset(&Can1);
    XCanPs_EnterMode(&Can1,XCANPS_MODE_CONFIG);
    if (wait_mode(XCANPS_MODE_CONFIG)!=XST_SUCCESS) return XST_FAILURE;
    XCanPs_SetBaudRatePrescaler(&Can1,9);
    XCanPs_SetBitTiming(&Can1,0,3,14);
    XCanPs_EnterMode(&Can1,XCANPS_MODE_NORMAL);
    return wait_mode(XCANPS_MODE_NORMAL);
}
static void diagnostics(void) {
    UINTPTR base=Can1.CanConfig.BaseAddr;
    xil_printf("SR=%08x ESR=%08x ECR=%08x ISR=%08x\r\n",
        (unsigned)XCanPs_ReadReg(base,XCANPS_SR_OFFSET),
        (unsigned)XCanPs_ReadReg(base,XCANPS_ESR_OFFSET),
        (unsigned)XCanPs_ReadReg(base,XCANPS_ECR_OFFSET),
        (unsigned)XCanPs_ReadReg(base,XCANPS_ISR_OFFSET));
}
static void rpm_request(void) {
    memset(Tx,0,sizeof(Tx));
    Tx[0]=XCanPs_CreateIdValue(0x7DF,0,0,0,0);
    Tx[1]=XCanPs_CreateDlcValue(8);
    Tx[2]=0x000C0102U; /* 02 01 0C 00 */
    Tx[3]=0;
    xil_printf("TX: %08x %08x %08x %08x\r\n",
        (unsigned)Tx[0],(unsigned)Tx[1],(unsigned)Tx[2],(unsigned)Tx[3]);
    if (XCanPs_IsTxFifoFull(&Can1) || XCanPs_Send(&Can1,Tx)!=XST_SUCCESS) {
        xil_printf("CAN1: TX busy/failed\r\n"); diagnostics(); return;
    }
    TickType_t start=xTaskGetTickCount();
    while (xTaskGetTickCount()-start < pdMS_TO_TICKS(RX_TIMEOUT_MS)) {
        if (XCanPs_IsRxEmpty(&Can1)) { vTaskDelay(1); continue; }
        memset(Rx,0,sizeof(Rx));
        if (XCanPs_Recv(&Can1,Rx)!=XST_SUCCESS) continue;
        u32 id=(Rx[0]>>21)&0x7FFU;
        if (id<0x7E8 || id>0x7EF || ((Rx[1]>>28)&0xFU)!=8U) continue;
        u8 b[8];
        for (unsigned i=0;i<8;i++) b[i]=(u8)(Rx[2+i/4]>>(8*(i%4)));
        if (b[0]<4 || b[1]!=0x41 || b[2]!=0x0C) continue;
        unsigned rpm=(((unsigned)b[3]<<8)|b[4])/4;
        xil_printf("RX %03x: RPM=%u\r\n",(unsigned)id,rpm);
        return;
    }
    xil_printf("PID 0C: timeout\r\n");
    diagnostics();
}

int CAN1_OBD_Task(void)
{
    xil_printf("\r\n");
    xil_printf("============================\r\n");
    xil_printf(" CAN1 OBD-II SPEED SERVICE\r\n");
    xil_printf("============================\r\n");

    /*
     * Inicializacion CAN1 existente.
     * 500 kbps, modo NORMAL.
     */
    if (initialize() != XST_SUCCESS)
    {
        xil_printf("CAN1 initialization FAILED\r\n");
        diagnostics();
        return XST_FAILURE;
    }

    xil_printf("CAN1 initialized successfully\r\n");
    xil_printf("CAN1 NORMAL 500 kbps\r\n");

    /*
     * Iniciar servicio de velocidad.
     * Reutiliza la instancia CAN1.
     */
    can1_speed_start(&Can1);

    xil_printf("CAN1 speed service started\r\n");

    return XST_SUCCESS;
}