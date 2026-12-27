#pragma once

#include <stddef.h>

#include "../sensors/Sensor.h"

enum class ProtocolRequestKind
{
    None,
    Invalid,
    Climate,
    ClimateCo2,
    ClimateTemperature,
    ClimateHumidity,
    Info
};

struct ProtocolRequest
{
    ProtocolRequestKind kind = ProtocolRequestKind::None;
};

bool protocolParseRequest(const char* line, const char* nodeId, ProtocolRequest& request);

bool protocolBuildResponse(
    const ProtocolRequest& request,
    const char* nodeId,
    const char* sensorName,
    bool sensorReady,
    const SensorReading& reading,
    char* output,
    size_t outputSize);
