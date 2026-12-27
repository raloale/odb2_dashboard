#include "FreeRTOS.h"
#include "task.h"
#include "xstatus.h"

#include "xil_printf.h"

#include "lvgl_gc9a01.h"
#include "can1_obd.h"


#include "can1_obd.h"


static void vCan1InitTask(void *pvParameters)
{
    (void)pvParameters;

    xil_printf("Initializing CAN1...\r\n");

    int status = CAN1_OBD_Task();

    if (status != XST_SUCCESS)
    {
        xil_printf("ERROR: CAN1 initialization failed\r\n");
    }
    else
    {
        xil_printf("CAN1 service initialized\r\n");
    }

    vTaskDelete(NULL);
}
int main(void)
{
    BaseType_t result;

    xil_printf("\r\n");
    xil_printf("============================\r\n");
    xil_printf(" ZYNQ LVGL + CAN1 DASHBOARD\r\n");
    xil_printf("============================\r\n");

    /* Tarea grafica */
    result = xTaskCreate(
        vLvglGc9a01Task,
        "LVGL",
        4096,
        NULL,
        tskIDLE_PRIORITY + 3,
        NULL
    );

    if (result != pdPASS)
    {
        xil_printf("ERROR: LVGL task creation\r\n");
        for (;;);
    }

    /* Inicializacion del servicio CAN1 */
    result = xTaskCreate(
        vCan1InitTask,
        "CAN1_INIT",
        1024,
        NULL,
        tskIDLE_PRIORITY + 2,
        NULL
    );

    if (result != pdPASS)
    {
        xil_printf("ERROR: CAN1 task creation\r\n");
        for (;;);
    }

    xil_printf("Starting FreeRTOS...\r\n");

    vTaskStartScheduler();

    for (;;);
}

