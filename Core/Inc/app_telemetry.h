#ifndef APP_TELEMETRY_H
#define APP_TELEMETRY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <math.h>
#include "event_groups.h"
#include "semphr.h"

#define EVT_TEMP_HIGH (1 << 0)

typedef struct {
    float temperature_c;
    uint16_t rpm;
    float current_a;
    uint32_t timestamp_ms;
} SensorData_t;

typedef struct{
	float temp_alarm_threshold;
}SystemConfig_t ;

extern SystemConfig_t g_system_config;
extern SemaphoreHandle_t xConfigMutex;

extern QueueHandle_t xSensorQueue;

extern EventGroupHandle_t xSystemEvents;

#ifdef __cplusplus
}
#endif
#endif
