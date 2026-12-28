#include "systemPort.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;


void systemReset(void)
{
	esp_restart();
}
uint32_t systemGetTicks(void)
{
	return xTaskGetTickCount();
}

void systemDelayMs(uint32_t ms)
{
	vTaskDelay(ms / portTICK_PERIOD_MS);
}

BaseType_t systemTaskCreate(TaskFunction_t pxTaskCode,
                            const char * const pcName, /*lint !e971 Unqualified char types are allowed for strings and single characters only. */
                            const configSTACK_DEPTH_TYPE usStackDepth,
                            void * const pvParameters,
                            UBaseType_t uxPriority,
                            TaskHandle_t * const pxCreatedTask )
							{
								return  xTaskCreate(pxTaskCode, pcName, usStackDepth, pvParameters, uxPriority, pxCreatedTask);

							}

void systemEnterCritical(void)
{
    portENTER_CRITICAL(&mux);
}

void systemExitCritical(void)
{
    portEXIT_CRITICAL(&mux);
}

RTOS_SemHandle_t systemSemCreate(void)
{
    return  xSemaphoreCreateMutex();
}

RTOS_SemHandle_t systemSemCreateBinary(void)
{
    return  xSemaphoreCreateBinary();
}

uint8_t systemSemGet(RTOS_SemHandle_t sem, RTOS_Tick_t timeout)
{
    return xSemaphoreTake(sem, timeout);
}

uint8_t systemSemPost(RTOS_SemHandle_t sem)
{
    return xSemaphoreGive(sem);
}

uint8_t systemSemGet_ISR(RTOS_SemHandle_t sem, BaseType_t *xHigherPriorityTaskWoken)
{
    return xSemaphoreTakeFromISR(sem, xHigherPriorityTaskWoken);
}

uint8_t systemSemPost_ISR(RTOS_SemHandle_t sem, BaseType_t *xHigherPriorityTaskWoken)
{
    return xSemaphoreGiveFromISR(sem, xHigherPriorityTaskWoken);
}

QueueHandle_t systemQueueCreate( const UBaseType_t uxQueueLength,
                                       const UBaseType_t uxItemSize)
{
    return xQueueCreate(uxQueueLength,uxItemSize);
}

TimerHandle_t systemTimCreate( const char * const pcTimerName,
                   const TickType_t xTimerPeriod,
                   const UBaseType_t uxAutoReload,
                   void * const pvTimerID,
                   TimerCallbackFunction_t pxCallbackFunction )
                   {
                        return  xTimerCreate(pcTimerName,xTimerPeriod,uxAutoReload,pvTimerID,pxCallbackFunction);
                   }

BaseType_t systemTimStart(TimerHandle_t xTimer,TickType_t xBlockTime )
{
    return xTimerStart(xTimer,xBlockTime);
}

BaseType_t systemTimStop(TimerHandle_t xTimer,TickType_t xBlockTime )
{
    return xTimerStop(xTimer,xBlockTime);
}

BaseType_t systemTimDelete(TimerHandle_t xTimer,TickType_t xBlockTime )
{
    return xTimerDelete(xTimer,xBlockTime);
}

BaseType_t systemTimRst(TimerHandle_t xTimer,TickType_t xBlockTime )
{
    return xTimerReset(xTimer,xBlockTime);
}

BaseType_t systemTimStartISR(TimerHandle_t xTimer,BaseType_t *pxHigherPriorityTaskWoken )
{
    return xTimerStartFromISR(xTimer,pxHigherPriorityTaskWoken);
}

BaseType_t systemTimStopISR(TimerHandle_t xTimer,BaseType_t *pxHigherPriorityTaskWoken )
{
    return xTimerStopFromISR(xTimer,pxHigherPriorityTaskWoken);
}





                 