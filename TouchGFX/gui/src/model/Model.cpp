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
}
