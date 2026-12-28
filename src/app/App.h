#pragma once

#include "../sensors/Sensor.h"
#include "../sensors/PresenceSensor.h"

class App
{
public:
    App();
    void begin();
    void loop();

private:
    Sensor* sensor_;
    SensorReading reading_;
    PresenceSensor presenceSensor_;
    PresenceReading presenceReading_;
    bool sensorReady_;
    bool presenceReady_;
    unsigned long lastReadMs_;

    void handleRequest(const char* line);
    void readSensorIfDue();
};
