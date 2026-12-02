#include <gui/screen1_screen/Screen1View.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>

Screen1Presenter::Screen1Presenter(Screen1View& v)
    : view(v)
{

}

void Screen1Presenter::updateTelemetry(SensorData_t data){
	view.updateTelemetry(data);
}

void Screen1Presenter::updateAlarmState(bool isAlarm){
	view.updateAlarmState(isAlarm);
}

void Screen1Presenter::activate()
{
	view.updateThresholdText(model->getThreshold());
}

void Screen1Presenter::deactivate()
{

}

void Screen1Presenter::changeThreshold(float delta){
	float newLimit = model->changeThreshold(delta);
	view.updateThresholdText(newLimit);
}
