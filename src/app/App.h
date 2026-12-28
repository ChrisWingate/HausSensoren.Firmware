#pragma once

#include "../sensors/ClimateReading.h"
#include "../sensors/PresenceSensor.h"
#include "../rs485/Rs485Router.h"
#include "../update/FirmwareUpdate.h"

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
    Rs485Router rs485Router_;
    firmware_update::FirmwareUpdate firmwareUpdate_;

    void handleRequest(const char* line);
    void readSensorIfDue();
};
