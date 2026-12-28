#pragma once

#include "ClimateReading.h"

class Scd41Sensor
{
public:
    bool begin();
    bool read(SensorReading& reading);
};
