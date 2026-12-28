#pragma once

#include "../sensors/ClimateReading.h"
#include "../sensors/PresenceSensor.h"

class App
{
public:
    App();
    void begin();
    void loop();

private:
    SensorReading reading_;
    PresenceReading presenceReading_;
#if defined(SENSOR_PRESENCE)
    PresenceSensor presenceSensor_;
#endif
    bool sensorReady_;
    bool presenceReady_;
    unsigned long lastReadMs_;

    void handleRequest(const char* line);
    void readSensorIfDue();
};
