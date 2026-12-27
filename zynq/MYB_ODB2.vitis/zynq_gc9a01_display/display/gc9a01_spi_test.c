#include "gc9a01_spi_test.h"
#include "gc9a01_port.h"
#include "gc9a01.h"
#include "FreeRTOS.h"
#include "task.h"
#include "xil_printf.h"
#include "xstatus.h"
/* Set to 1 after confirming the physical SPI signals. */
#ifndef GC9A01_TEST_COLORS
#define GC9A01_TEST_COLORS 0
#endif
void vGc9a01SpiTestTask(void *arg){
    (void)arg;
    static const u8 pattern[]={0xAA,0x55,0xF0,0x0F,0xA5,0x5A,0xFF,0x00};
    int s=gc9a01_port_init();
    xil_printf("GC9A01 port init: %d\r\n",s);
    if(s!=XST_SUCCESS){vTaskDelete(NULL);return;}
#if GC9A01_TEST_COLORS
    s=gc9a01_init(0);xil_printf("LCD0 init: %d\r\n",s);
    if(s!=XST_SUCCESS){vTaskDelete(NULL);return;}
    s=gc9a01_init(1);xil_printf("LCD1 init: %d\r\n",s);
    if(s!=XST_SUCCESS){vTaskDelete(NULL);return;}
    for(;;){
        s=gc9a01_fill(0,0xF800);xil_printf("LCD0 red: %d\r\n",s);
        s=gc9a01_fill(1,0x001F);xil_printf("LCD1 blue: %d\r\n",s);
        vTaskDelay(pdMS_TO_TICKS(1000));
        s=gc9a01_fill(0,0x001F);xil_printf("LCD0 blue: %d\r\n",s);
        s=gc9a01_fill(1,0xF800);xil_printf("LCD1 red: %d\r\n",s);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
#else
    (void)gc9a01_port_reset(0);
    (void)gc9a01_port_reset(1);
    for(;;){
        s=gc9a01_port_probe(0,pattern,sizeof(pattern));
        xil_printf("SPI CS0: %d\r\n",s);
        vTaskDelay(pdMS_TO_TICKS(500));
        s=gc9a01_port_probe(1,pattern,sizeof(pattern));
        xil_printf("SPI CS1: %d\r\n",s);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
#endif
}
