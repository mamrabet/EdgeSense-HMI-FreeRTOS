#include <gui/screen1_screen/Screen1View.hpp>

Screen1View::Screen1View()
{

}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();
}

void Screen1View::tearDownScreen()
{
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::updateTelemetry(SensorData_t data){
	Unicode::snprintf(textArea1Buffer, TEXTAREA1_SIZE, "%d",data.rpm);
	textArea1.invalidate();
	Unicode::snprintfFloat( textArea2Buffer ,TEXTAREA2_SIZE, "%.1f",data.temperature_c);
	textArea2.invalidate();
	dynamicGraph1.addDataPoint(data.temperature_c);
}


void Screen1View::updateAlarmState(bool isAlarm){
	if (box2.isVisible() != isAlarm){
		textArea3.invalidate();
		textArea3.setVisible(isAlarm);
		textArea3.invalidate();
		box2.invalidate();
		box2.setVisible(isAlarm);
		box2.invalidate();

	}
}

void Screen1View::onThresholdUp(){
	presenter->changeThreshold(+1.0f);
}

void Screen1View::onThresholdDown(){
	presenter->changeThreshold(-1.0f);
}

void Screen1View::updateThresholdText(float limit){
	Unicode::snprintfFloat(textArea4Buffer, TEXTAREA4_SIZE,  "%.1f",limit);
	textArea4.invalidate();
}
