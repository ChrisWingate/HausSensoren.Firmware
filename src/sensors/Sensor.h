#pragma once

#include <stdint.h>

enum class SensorKind
{
    Scd41,
    Sht40
};

struct SensorReading
{
    bool valid = false;
    float temperatureC = 0.0f;
    float humidityPct = 0.0f;
    bool hasCo2 = false;
    uint16_t co2Ppm = 0;
};

class Sensor
{
public:
    virtual ~Sensor() = default;
    virtual bool begin() = 0;
    virtual bool read(SensorReading& reading) = 0;
    virtual SensorKind kind() const = 0;
};
