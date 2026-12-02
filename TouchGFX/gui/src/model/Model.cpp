#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>
#include "app_telemetry.h"

Model::Model() : modelListener(0)
{

}

void Model::tick()
{

	SensorData_t data;
	 if(xQueueReceive(xSensorQueue, &data, 0)== pdPASS ){
		 if (modelListener != nullptr) modelListener->updateTelemetry(data);
	 }
}
