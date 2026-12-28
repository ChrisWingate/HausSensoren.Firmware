#pragma once

#include <stddef.h>

#include "../sensors/ClimateReading.h"
#include "../sensors/PresenceSensor.h"

enum class ProtocolRequestKind
{
    None,
    Invalid,
    Climate,
    ClimateCo2,
    ClimateTemperature,
    ClimateHumidity,
    Presence,
    PresenceDetected,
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
    bool presenceReady,
    const PresenceReading& presenceReading,
    char* output,
    size_t outputSize);
