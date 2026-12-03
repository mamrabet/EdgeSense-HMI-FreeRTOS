#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>
#include "app_telemetry.h"
class ModelListener
{
public:
    ModelListener() : model(0) {}
    
    virtual ~ModelListener() {}

    virtual void updateTelemetry(SensorData_t data){}
    virtual void updateAlarmState(bool isAlarm){}
    virtual void updateRtosHealth(RtosHealth_t health) {}

    void bind(Model* m)
    {
        model = m;
    }
protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
