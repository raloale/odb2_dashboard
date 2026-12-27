#include "can1_speed_bridge.h"
#include "FreeRTOS.h"
#include "task.h"
#include "xil_printf.h"
#include <string.h>

static XCanPs *device;
static volatile uint16_t last_kmh;
static volatile TickType_t last_rx_tick;
static volatile uint32_t sequence;
static volatile bool has_data;
static void can_task(void *arg)
{
    (void)arg;
    TickType_t next_tx=xTaskGetTickCount();
    u32 tx[XCANPS_MAX_FRAME_SIZE_IN_WORDS];
    u32 rx[XCANPS_MAX_FRAME_SIZE_IN_WORDS];
    for(;;) {
        TickType_t now=xTaskGetTickCount();
        if((int32_t)(now-next_tx)>=0) {
            next_tx=now+pdMS_TO_TICKS(1000);
            memset(tx,0,sizeof(tx));
            tx[0]=XCanPs_CreateIdValue(0x7DF,0,0,0,0);
            tx[1]=XCanPs_CreateDlcValue(8);
            tx[2]=0x000D0102U; /* 02 01 0D 00 */
            (void)XCanPs_Send(device,tx);
        }
        /* Polling de recepcion; no compartir RX con otra tarea. */
        while(XCanPs_IsRxEmpty(device)==FALSE) {
            if(XCanPs_Recv(device,rx)!=XST_SUCCESS) break;
            u32 id=(rx[0]>>21)&0x7FFU;
            if(id<0x7E8 || id>0x7EF) continue;
            const uint8_t *b=(const uint8_t *)&rx[2];
            if(b[0]>=3 && b[1]==0x41 && b[2]==0x0D) {
                taskENTER_CRITICAL();
                last_kmh=b[3];
                last_rx_tick=xTaskGetTickCount();
                has_data=true;
                ++sequence;
                taskEXIT_CRITICAL();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10)>0 ? pdMS_TO_TICKS(10):1);
    }
}
void can1_speed_start(XCanPs *can)
{
    device=can;
    if(!device) { xil_printf("CAN1: instancia NULL\r\n"); return; }
    BaseType_t ok=xTaskCreate(can_task,"OBD_SPEED",1024,NULL,tskIDLE_PRIORITY+2,NULL);
    if(ok!=pdPASS) xil_printf("CAN1: task create failed\r\n");
}
bool can1_speed_snapshot(uint16_t *speed,bool *valid)
{
    static uint32_t seen;
    uint32_t seq;
    TickType_t t;
    bool had;
    uint16_t v;
    taskENTER_CRITICAL();
    seq=sequence; t=last_rx_tick; had=has_data; v=last_kmh;
    taskEXIT_CRITICAL();
    if(speed) *speed=v;
    if(valid) *valid=had && ((xTaskGetTickCount()-t)<pdMS_TO_TICKS(3000));
    bool changed=(seen!=seq);
    seen=seq;
    return changed;
}
