#include "App.h"

#include <Arduino.h>
#include <Wire.h>

#include "../config/NodeConfig.h"
#include "../debug/HausDebug.h"
#include "../protocol/Protocol.h"
#include "../rs485/Rs485.h"
#include "../sensors/Scd41Sensor.h"
#include "../sensors/Sht40Sensor.h"

namespace
{
#if defined(SENSOR_SCD41)
Scd41Sensor selectedClimateSensor;
#else
Sht40Sensor selectedClimateSensor;
#endif

constexpr size_t LINE_SIZE = 64;
constexpr size_t RESPONSE_SIZE = 192;
}

App::App()
    : sensorReady_(false),
      presenceReady_(false),
      lastReadMs_(0)
{
}

void App::begin()
{
    DEBUG_PRINTLN("App: begin");
    DEBUG_PRINT("Node: ");
    DEBUG_PRINTLN(node_config::CONFIG_NODE_ID);

    Wire.begin(node_config::I2C_SDA_PIN, node_config::I2C_SCL_PIN);
    sensorReady_ = selectedClimateSensor.begin();
    DEBUG_PRINT("Climate sensor ready: ");
    DEBUG_PRINTLN(sensorReady_ ? "yes" : "no");
#if defined(SENSOR_PRESENCE)
    presenceReady_ = presenceSensor_.begin();
    DEBUG_PRINT("Presence sensor ready: ");
    DEBUG_PRINTLN(presenceReady_ ? "yes" : "no");
#endif
    rs485Begin();
    lastReadMs_ = millis();
}

void App::loop()
{
    char line[LINE_SIZE];
    if (rs485Router_.pollLine(line, sizeof(line), firmwareUpdate_))
    {
        DEBUG_PRINT("RS485 RX hex:");
        for (const char* byte = line; *byte != '\0'; ++byte)
            DEBUG_PRINT(" %02X", static_cast<unsigned char>(*byte));
        DEBUG_PRINTLN("");
        DEBUG_PRINT("RS485 RX line: ");
        DEBUG_PRINTLN(line);
        handleRequest(line);
    }

    firmwareUpdate_.poll();
    if (!firmwareUpdate_.isActive())
        readSensorIfDue();
}

void App::handleRequest(const char* line)
{
    ProtocolRequest request;
    if (!protocolParseRequest(line, node_config::CONFIG_NODE_ID, request))
        return;

    DEBUG_PRINT("Request: ");
    DEBUG_PRINTLN(line);

#if defined(SENSOR_PRESENCE)
    // Presence is read on demand because it is a digital pin, not a
    // periodically sampled climate value.
    if ((request.kind == ProtocolRequestKind::Presence ||
         request.kind == ProtocolRequestKind::PresenceDetected) &&
        presenceReady_)
    {
        presenceSensor_.read(presenceReading_);
        DEBUG_PRINT("Presence: ");
        DEBUG_PRINTLN(presenceReading_.detected ? "detected" : "clear");
    }
#endif

    char response[RESPONSE_SIZE];
    const bool built = protocolBuildResponse(
        request,
        node_config::CONFIG_NODE_ID,
        node_config::SENSOR_NAME,
        sensorReady_,
        reading_,
        presenceReady_,
        presenceReading_,
        response,
        sizeof(response));

    if (built)
    {
        DEBUG_PRINT("Response: ");
        DEBUG_PRINTLN(response);
        rs485Send(response);
    }
    else
    {
        DEBUG_PRINTLN("Response too long");
        rs485Send("{\"type\":\"error\",\"code\":\"response_too_long\"}");
    }
}

void App::readSensorIfDue()
{
    if (!sensorReady_)
        return;

    // Unsigned subtraction also works correctly when millis() wraps around.
    const unsigned long now = millis();
    if (now - lastReadMs_ < node_config::CLIMATE_READ_INTERVAL_MS)
        return;

    lastReadMs_ = now;
    SensorReading nextReading;
    if (!selectedClimateSensor.read(nextReading))
    {
        reading_.valid = false;
        DEBUG_PRINTLN("Climate read failed");
    }
    else
    {
        reading_ = nextReading;
        DEBUG_PRINT("Climate: ");
        DEBUG_PRINT("%.2f C, %.1f %%", reading_.temperatureC, reading_.humidityPct);
        if (reading_.hasCo2)
            DEBUG_PRINT(", %u ppm", static_cast<unsigned int>(reading_.co2Ppm));
        DEBUG_PRINTLN("");
    }
}
