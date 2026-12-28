#include "App.h"

#include <Arduino.h>
#include <Wire.h>

#include "../config/NodeConfig.h"
#include "../protocol/Protocol.h"
#include "../rs485/Rs485.h"
#include "../sensors/Scd41Sensor.h"
#include "../sensors/Sht40Sensor.h"

namespace
{
#if defined(SENSOR_SCD41)
Scd41Sensor selectedSensor;
#else
Sht40Sensor selectedSensor;
#endif

constexpr size_t kLineSize = 64;
constexpr size_t kResponseSize = 192;
}

App::App()
    : sensor_(&selectedSensor),
      sensorReady_(false),
      presenceReady_(false),
      lastReadMs_(0)
{
}

void App::begin()
{
    Wire.begin(node_config::kI2cSdaPin, node_config::kI2cSclPin);
    sensorReady_ = sensor_->begin();
    presenceReady_ = presenceSensor_.begin();
    rs485Begin();
    lastReadMs_ = millis();
}

void App::loop()
{
    char line[kLineSize];
    if (rs485PollLine(line, sizeof(line)))
        handleRequest(line);

    readSensorIfDue();
}

void App::handleRequest(const char* line)
{
    ProtocolRequest request;
    if (!protocolParseRequest(line, node_config::kNodeId, request))
        return;

    // Presence is read on demand because it is a digital pin, not a
    // periodically sampled climate value.
    if (request.kind == ProtocolRequestKind::Presence ||
        request.kind == ProtocolRequestKind::PresenceDetected)
    {
        presenceSensor_.read(presenceReading_);
    }

    char response[kResponseSize];
    const bool built = protocolBuildResponse(
        request,
        node_config::kNodeId,
        node_config::kSensorName,
        sensorReady_,
        reading_,
        presenceReady_,
        presenceReading_,
        response,
        sizeof(response));

    if (built)
        rs485Send(response);
    else
        rs485Send("{\"type\":\"error\",\"code\":\"response_too_long\"}");
}

void App::readSensorIfDue()
{
    if (!sensorReady_)
        return;

    // Unsigned subtraction also works correctly when millis() wraps around.
    const unsigned long now = millis();
    if (now - lastReadMs_ < node_config::kClimateReadIntervalMs)
        return;

    lastReadMs_ = now;
    SensorReading nextReading;
    if (!sensor_->read(nextReading))
        reading_.valid = false;
    else
        reading_ = nextReading;
}
