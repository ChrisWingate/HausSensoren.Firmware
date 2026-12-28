#pragma once

#include <stdint.h>

struct SensorReading
{
    bool valid = false;
    float temperatureC = 0.0f;
    float humidityPct = 0.0f;
    bool hasCo2 = false;
    uint16_t co2Ppm = 0;
};

