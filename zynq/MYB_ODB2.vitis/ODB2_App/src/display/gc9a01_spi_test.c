#include "gc9a01_spi_test.h"
#include "gc9a01_port.h"
#include "gc9a01.h"
#include "FreeRTOS.h"
#include "task.h"
#include "xil_printf.h"
#include "xstatus.h"
#ifndef GC9A01_TEST_SECOND_DISPLAY
#define GC9A01_TEST_SECOND_DISPLAY 1
#endif
void vGc9a01SpiTestTask(void *arg){
    (void)arg;
    int s=gc9a01_port_init();
    xil_printf("GC9A01 port init: %d\r\n",s);
    if(s!=XST_SUCCESS){vTaskDelete(NULL);return;}
    s=gc9a01_init(0);xil_printf("GC9A01 display0 init: %d\r\n",s);
    if(s!=XST_SUCCESS){vTaskDelete(NULL);return;}
#if GC9A01_TEST_SECOND_DISPLAY
    s=gc9a01_init(1);xil_printf("GC9A01 display1 init: %d\r\n",s);
    if(s!=XST_SUCCESS){vTaskDelete(NULL);return;}
#endif
    for(;;){
        s=gc9a01_fill(0,0xF800);xil_printf("Display0 RED: %d\r\n",s);
#if GC9A01_TEST_SECOND_DISPLAY
        s=gc9a01_fill(1,0x001F);xil_printf("Display1 BLUE: %d\r\n",s);
#endif
        vTaskDelay(pdMS_TO_TICKS(5000));
        s=gc9a01_fill(0,0x001F);xil_printf("Display0 BLUE: %d\r\n",s);
#if GC9A01_TEST_SECOND_DISPLAY
        s=gc9a01_fill(1,0xF800);xil_printf("Display1 RED: %d\r\n",s);
#endif
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
