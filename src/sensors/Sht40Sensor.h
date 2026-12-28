#pragma once

#include "ClimateReading.h"

class Sht40Sensor
{
public:
    bool begin();
    bool read(SensorReading& reading);
};
