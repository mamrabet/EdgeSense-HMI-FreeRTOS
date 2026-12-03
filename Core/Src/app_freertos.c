/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : app_freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_freertos.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <math.h>
#include "app_telemetry.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

volatile const char *g_overflow_task = NULL;
volatile uint32_t g_malloc_failed_count = 0;

volatile uint32_t g_heartbeat_count = 0;
static uint32_t tick_div = 0;

QueueHandle_t xSensorQueue = NULL;
QueueHandle_t xHealthQueue = NULL;
volatile uint32_t g_queue_sent_count = 0; // For Live Expressions
volatile uint32_t g_alarm_triggers = 0;


RtosHealth_t g_rtos_health = {
    .free_heap        = 0,
    .min_heap         = SIZE_MAX,
    .sensor_stack_hwm = 0,
    .alarm_stack_hwm  = 0,
    .uptime_sec       = 0
};

TaskHandle_t xSensorTaskHandle = NULL;
TaskHandle_t xAlarmTaskHandle = NULL;

SystemConfig_t g_system_config = { .temp_alarm_threshold = 50.0f };
SemaphoreHandle_t xConfigMutex = NULL;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
/* Definitions for TouchGFXTask */
osThreadId_t TouchGFXTaskHandle;
const osThreadAttr_t TouchGFXTask_attributes = {
  .name = "TouchGFXTask",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 8192 * 4
};
EventGroupHandle_t xSystemEvents;

StreamBufferHandle_t xLogStreamBuffer = NULL;
volatile char g_last_log[64];
volatile uint32_t g_log_lines_rx = 0;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

void vApplicationTickHook(void){
	tick_div++;
	if(tick_div >= 100){
		tick_div = 0;
		if (xSensorTaskHandle != NULL){
			BaseType_t xHigherPriorityTaskWoken = pdFALSE;
			vTaskNotifyGiveFromISR(xSensorTaskHandle, &xHigherPriorityTaskWoken);
			portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
		}
	}
}
void HeartbeatTask(void *argument)
{
    for (;;)
    {
        g_heartbeat_count++;
        vTaskDelay(pdMS_TO_TICKS(500)); // Block for 500 ms (lets TouchGFX_Task run)
    }
}

void SensorTask(void *argument)
{
    SensorData_t data;
    float phase = 0.0f;
    float limit = 50.0f;
    char logBuf[48];
    for (;;)
    {
        // Simulate smooth industrial sensor data
        phase += 0.1f;
        data.temperature_c = 45.0f + 10.0f * sinf(phase);
        data.rpm           = (uint16_t)(1500 + 200 * cosf(phase));
        data.current_a     = 3.2f + 0.5f * sinf(phase * 2.0f);
        data.timestamp_ms  = xTaskGetTickCount();

        int t10 = (int)(data.temperature_c * 10.0f);

        int len = snprintf(logBuf, sizeof(logBuf),"T=%d.%d,RPM=%u\r\n",t10 / 10, t10 % 10, data.rpm);
        if (xLogStreamBuffer != NULL && len > 0) xStreamBufferSend(xLogStreamBuffer, logBuf, (size_t)len, 0);

        // Send to queue (wait up to 10 ms if full)
        if (xQueueSend(xSensorQueue, &data, pdMS_TO_TICKS(10)) == pdPASS)
        {
            g_queue_sent_count++;
        }
        if( xSystemEvents != NULL )
        {

        	if (xSemaphoreTake(xConfigMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        	            limit = g_system_config.temp_alarm_threshold;

        	            xSemaphoreGive(xConfigMutex);
        	        }

        if(data.temperature_c > limit){
        	xEventGroupSetBits( xSystemEvents, EVT_TEMP_HIGH );
        } else {
        	xEventGroupClearBits( xSystemEvents, EVT_TEMP_HIGH );
        }

        }
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
}

void LoggerTask(void *argument)
{
	char rxBuf[64];
	for (;;){
		size_t n = xStreamBufferReceive(xLogStreamBuffer, rxBuf, sizeof(rxBuf) - 1, portMAX_DELAY);
		if (n>0){
			rxBuf[n] = '\0';
			memcpy ((void *)g_last_log, rxBuf, n + 1);
			g_log_lines_rx++;
		}
	}
}

void AlarmTask(void *argument)
    {
	EventBits_t uxBits;

        for (;;)
        {

            uxBits = xEventGroupWaitBits(
                xSystemEvents,
				EVT_TEMP_HIGH,
				pdFALSE ,
                pdTRUE,
				portMAX_DELAY
            );

            g_alarm_triggers++;

            vTaskDelay(pdMS_TO_TICKS(500));
        }
    }

void HealthTimerCallback(TimerHandle_t xTimer){

	g_rtos_health= (RtosHealth_t){
	    .free_heap        = xPortGetFreeHeapSize(),
	    .min_heap         = xPortGetMinimumEverFreeHeapSize(),
	    .sensor_stack_hwm = uxTaskGetStackHighWaterMark(xSensorTaskHandle),
	    .alarm_stack_hwm  = uxTaskGetStackHighWaterMark(xAlarmTaskHandle),
	    .uptime_sec       = xTaskGetTickCount() / configTICK_RATE_HZ
	};

	xQueueOverwrite(xHealthQueue, &g_rtos_health);


}
/* USER CODE END FunctionPrototypes */

/* USER CODE BEGIN 5 */
void vApplicationMallocFailedHook(void)
{
   /* vApplicationMallocFailedHook() will only be called if
   configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h. It is a hook
   function that will get called if a call to pvPortMalloc() fails.
   pvPortMalloc() is called internally by the kernel whenever a task, queue,
   timer or semaphore is created. It is also called by various parts of the
   demo application. If heap_1.c or heap_2.c are used, then the size of the
   heap available to pvPortMalloc() is defined by configTOTAL_HEAP_SIZE in
   FreeRTOSConfig.h, and the xPortGetFreeHeapSize() API function can be used
   to query the size of free heap space that remains (although it does not
   provide information on how the remaining heap might be fragmented). */
   g_malloc_failed_count++;
   taskDISABLE_INTERRUPTS();
   for(;;);
}
/* USER CODE END 5 */

/* USER CODE BEGIN 2 */
void vApplicationIdleHook( void )
{
   /* vApplicationIdleHook() will only be called if configUSE_IDLE_HOOK is set
   to 1 in FreeRTOSConfig.h. It will be called on each iteration of the idle
   task. It is essential that code added to this hook function never attempts
   to block in any way (for example, call xQueueReceive() with a block time
   specified, or call vTaskDelay()). If the application makes use of the
   vTaskDelete() API function (as this demo application does) then it is also
   important that vApplicationIdleHook() is permitted to return to its calling
   function, because it is the responsibility of the idle task to clean up
   memory allocated by the kernel to any task that has since been deleted. */
}
/* USER CODE END 2 */

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, char *pcTaskName)
{
   /* Run time stack overflow checking is performed if
   configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook function is
   called if a stack overflow is detected. */

	g_overflow_task = pcTaskName;
	taskDISABLE_INTERRUPTS();
	for(;;);
}
/* USER CODE END 4 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
   xConfigMutex = xSemaphoreCreateMutex();
   xLogStreamBuffer = xStreamBufferCreate(256, 16);
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */

   TimerHandle_t xTimer = xTimerCreate(
      "HealthTimer",
      pdMS_TO_TICKS(1000),
      pdTRUE,
      ( void * ) 0,
	  HealthTimerCallback
   );

   if ( xTimer != NULL ) {
       xTimerStart( xTimer, 0 );
   }
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */

   xHealthQueue = xQueueCreate(1, sizeof(RtosHealth_t));
  /* USER CODE END RTOS_QUEUES */
  /* creation of defaultTask */
   defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of TouchGFXTask */
   TouchGFXTaskHandle = osThreadNew(TouchGFX_Task, NULL, &TouchGFXTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
	xTaskCreate(HeartbeatTask, "Heartbeat", 256, NULL, tskIDLE_PRIORITY + 1, NULL);
	xSensorQueue = xQueueCreate(10, sizeof(SensorData_t));
	xTaskCreate(SensorTask, "SensorTask", 512, NULL, tskIDLE_PRIORITY + 2, &xSensorTaskHandle);
	xTaskCreate(AlarmTask, "AlarmTask", 512, NULL, tskIDLE_PRIORITY + 3, &xAlarmTaskHandle);
	xTaskCreate(LoggerTask, "LoggerTask", 512, NULL, tskIDLE_PRIORITY + 1, NULL);
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
	xSystemEvents = xEventGroupCreate();


  /* USER CODE END RTOS_EVENTS */

}
/* USER CODE BEGIN Header_StartDefaultTask */
/**
* @brief Function implementing the defaultTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN defaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END defaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

