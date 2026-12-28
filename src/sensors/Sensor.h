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

// Common interface for all climate sensors. App only sees this interface and
// does not need to know whether the selected sensor is an SCD41 or SHT40.
class Sensor
{
public:
    virtual ~Sensor() = default;
    virtual bool begin() = 0;
    virtual bool read(SensorReading& reading) = 0;
};
