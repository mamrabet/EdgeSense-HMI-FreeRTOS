#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>
#include "app_telemetry.h"

Model::Model() : modelListener(0)
{

}

void Model::tick()
{

	 SensorData_t data;
	 EventBits_t uxCurrentBits;
	 RtosHealth_t health;
	 bool isAlarm;
	 if(xQueueReceive(xSensorQueue, &data, 0)== pdPASS ){
		 if (modelListener != nullptr) modelListener->updateTelemetry(data);
	 }
	 uxCurrentBits = xEventGroupGetBits( xSystemEvents );
	 if (xSystemEvents != NULL){
		 xEventGroupGetBits(xSystemEvents);
	 }
	 isAlarm = ((uxCurrentBits & EVT_TEMP_HIGH) != 0);
	 if (modelListener != nullptr) modelListener->updateAlarmState(isAlarm);

	 if (xHealthQueue != NULL){
		 if(xQueueReceive(xHealthQueue, &health, 0)== pdPASS ){
			 if (modelListener != nullptr) modelListener->updateRtosHealth(health);
		 }
	 }
}


float Model::changeThreshold(float delta){
	float current = 50.0f;
	if (xConfigMutex != NULL){
		if (xSemaphoreTake(xConfigMutex, pdMS_TO_TICKS(5)) == pdTRUE){

			g_system_config.temp_alarm_threshold += delta;
				if (g_system_config.temp_alarm_threshold < 35.0f) {
					g_system_config.temp_alarm_threshold = 35.0f;
				}

				if( g_system_config.temp_alarm_threshold > 60.0f){
					g_system_config.temp_alarm_threshold = 60.0f;
				}

					current = g_system_config.temp_alarm_threshold;

				xSemaphoreGive(xConfigMutex);
		}
	}
	return current;
}

float Model::getThreshold(){
	float current = 50.0f;
	if (xConfigMutex != NULL){
		if (xSemaphoreTake(xConfigMutex, pdMS_TO_TICKS(5)) == pdTRUE){
				current = g_system_config.temp_alarm_threshold;
				xSemaphoreGive(xConfigMutex);
		}
	}
	return current;
}
