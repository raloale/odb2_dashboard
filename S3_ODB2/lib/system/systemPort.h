#ifndef _SYSTEM_PORT_
#define _SYSTEM_PORT_

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <freertos/semphr.h>
#include "freertos/queue.h"
#include "esp_err.h"
#include <freertos/timers.h>

#define RTOS_SemType        BaseType_t
#define RTOS_QueueType      BaseType_t
#define RTOS_Tick_t         TickType_t  
#define RTOS_TICK_MAX       0xFFFFFFFF
#define RTOS_SemHandle_t    SemaphoreHandle_t

void systemReset(void);
uint32_t systemGetTicks(void);
void systemDelayMs(uint32_t ms);
BaseType_t systemTaskCreate(TaskFunction_t pxTaskCode,
                            const char * const pcName, /*lint !e971 Unqualified char types are allowed for strings and single characters only. */
                            const configSTACK_DEPTH_TYPE usStackDepth,
                            void * const pvParameters,
                            UBaseType_t uxPriority,
                            TaskHandle_t * const pxCreatedTask );
void systemEnterCritical(void);
void systemExitCritical(void);
RTOS_SemHandle_t systemSemCreate(void);
RTOS_SemHandle_t systemSemCreateBinary(void);
uint8_t systemSemGet(RTOS_SemHandle_t sem, RTOS_Tick_t timeout);
uint8_t systemSemPost(RTOS_SemHandle_t sem);
uint8_t systemSemGet_ISR(RTOS_SemHandle_t sem, BaseType_t *xHigherPriorityTaskWoken);
uint8_t systemSemPost_ISR(RTOS_SemHandle_t sem, BaseType_t *xHigherPriorityTaskWoken);
QueueHandle_t systemQueueCreate( const UBaseType_t uxQueueLength,
                    const UBaseType_t uxItemSize);
                    TimerHandle_t systemTimCreate( const char * const pcTimerName,
                    const TickType_t xTimerPeriod,
                    const UBaseType_t uxAutoReload,
                    void * const pvTimerID,
                    TimerCallbackFunction_t pxCallbackFunction );

TimerHandle_t systemTimCreate( const char * const pcTimerName,
                   const TickType_t xTimerPeriod,
                   const UBaseType_t uxAutoReload,
                   void * const pvTimerID,
                   TimerCallbackFunction_t pxCallbackFunction );

BaseType_t systemTimStart(TimerHandle_t xTimer,TickType_t xBlockTime );

BaseType_t systemTimStop(TimerHandle_t xTimer,TickType_t xBlockTime );

BaseType_t systemTimDelete(TimerHandle_t xTimer,TickType_t xBlockTime );

BaseType_t systemTimRst(TimerHandle_t xTimer,TickType_t xBlockTime );

BaseType_t systemTimStartISR(TimerHandle_t xTimer,BaseType_t *pxHigherPriorityTaskWoken );

BaseType_t systemTimStopISR(TimerHandle_t xTimer,BaseType_t *pxHigherPriorityTaskWoken );



#endif
