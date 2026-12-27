#pragma once

#include "Sensor.h"

class Scd41Sensor final : public Sensor
{
public:
    bool begin() override;
    bool read(SensorReading& reading) override;
    SensorKind kind() const override;
};
