#pragma once

#include "../sensors/Sensor.h"

class App
{
public:
    App();
    void begin();
    void loop();

private:
    Sensor* sensor_;
    SensorReading reading_;
    bool sensorReady_;
    unsigned long lastReadMs_;

    void readSensorIfDue();
};
