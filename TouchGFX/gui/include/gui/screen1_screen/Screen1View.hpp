#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>
#include "app_telemetry.h"


class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    virtual ~Screen1View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void updateTelemetry(SensorData_t data);
    virtual void updateAlarmState(bool isAlarm);
    virtual void onThresholdUp() override;
    virtual void onThresholdDown() override;
    void updateThresholdText(float limit);

protected:
};

#endif // SCREEN1VIEW_HPP
