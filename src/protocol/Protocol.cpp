#include "Protocol.h"

#include <cstdio>
#include <cstring>

namespace
{
bool parseToken(const char*& cursor, char* token, size_t tokenSize)
{
    if (*cursor == '\0')
        return false;

    size_t length = 0;
    while (*cursor != '\0' && *cursor != ' ')
    {
        if (length + 1 >= tokenSize)
            return false;
        token[length++] = *cursor++;
    }

    token[length] = '\0';
    return length > 0;
}

bool appendError(
    const char* nodeId,
    const char* code,
    char* output,
    size_t outputSize)
{
    const int length = std::snprintf(
        output,
        outputSize,
        "{\"node\":\"%s\",\"type\":\"error\",\"code\":\"%s\"}",
        nodeId,
        code);

    return length >= 0 && static_cast<size_t>(length) < outputSize;
}
}

bool protocolParseRequest(const char* line, const char* nodeId, ProtocolRequest& request)
{
    request.kind = ProtocolRequestKind::None;

    if (line == nullptr || nodeId == nullptr || std::strncmp(line, "GET ", 4) != 0)
        return false;

    // cursor points to the next unread character in the request line.
    const char* cursor = line + 4;
    char parsedNode[32];
    if (!parseToken(cursor, parsedNode, sizeof(parsedNode)))
        return false;

    if (std::strcmp(parsedNode, nodeId) != 0)
        return false;

    if (*cursor == '\0')
    {
        request.kind = ProtocolRequestKind::Invalid;
        return true;
    }

    if (*cursor != ' ')
    {
        request.kind = ProtocolRequestKind::Invalid;
        return true;
    }

    ++cursor;
    while (*cursor == ' ')
        ++cursor;

    char resource[32];
    if (!parseToken(cursor, resource, sizeof(resource)))
    {
        request.kind = ProtocolRequestKind::Invalid;
        return true;
    }

    if (*cursor != '\0')
    {
        request.kind = ProtocolRequestKind::Invalid;
        return true;
    }

    // Convert the text resource name into an enum value that the rest of the
    // application can compare without parsing text again.
    if (std::strcmp(resource, "climate") == 0)
        request.kind = ProtocolRequestKind::Climate;
    else if (std::strcmp(resource, "climate.co2") == 0)
        request.kind = ProtocolRequestKind::ClimateCo2;
    else if (std::strcmp(resource, "climate.temperature") == 0)
        request.kind = ProtocolRequestKind::ClimateTemperature;
    else if (std::strcmp(resource, "climate.humidity") == 0)
        request.kind = ProtocolRequestKind::ClimateHumidity;
    else if (std::strcmp(resource, "presence") == 0)
        request.kind = ProtocolRequestKind::Presence;
    else if (std::strcmp(resource, "presence.detected") == 0)
        request.kind = ProtocolRequestKind::PresenceDetected;
    else if (std::strcmp(resource, "info") == 0)
        request.kind = ProtocolRequestKind::Info;
    else
        request.kind = ProtocolRequestKind::Invalid;

    return true;
}

bool protocolBuildResponse(
    const ProtocolRequest& request,
    const char* nodeId,
    const char* sensorName,
    bool sensorReady,
    const SensorReading& reading,
    bool presenceReady,
    const PresenceReading& presenceReading,
    char* output,
    size_t outputSize)
{
    if (output == nullptr || outputSize == 0)
        return false;

    output[0] = '\0';

    if (request.kind == ProtocolRequestKind::Invalid)
        return appendError(nodeId, "invalid_request", output, outputSize);

    if (request.kind == ProtocolRequestKind::Info)
    {
        const int length = std::snprintf(
            output,
            outputSize,
            "{\"node\":\"%s\",\"type\":\"info\",\"sensor\":\"%s\",\"status\":\"%s\"}",
            nodeId,
            sensorName,
            sensorReady ? "ok" : "error");
        return length >= 0 && static_cast<size_t>(length) < outputSize;
    }

    if (request.kind == ProtocolRequestKind::Presence ||
        request.kind == ProtocolRequestKind::PresenceDetected)
    {
        if (!presenceReady || !presenceReading.valid)
            return appendError(nodeId, "presence_unavailable", output, outputSize);

        const int length = std::snprintf(
            output,
            outputSize,
            "{\"node\":\"%s\",\"type\":\"presence\",\"present\":%s}",
            nodeId,
            presenceReading.detected ? "true" : "false");
        return length >= 0 && static_cast<size_t>(length) < outputSize;
    }

    if (!reading.valid)
        return appendError(nodeId, "sensor_unavailable", output, outputSize);

    int length = -1;

    switch (request.kind)
    {
    case ProtocolRequestKind::Climate:
        if (reading.hasCo2)
        {
            length = std::snprintf(
                output,
                outputSize,
                "{\"node\":\"%s\",\"type\":\"climate\",\"temperature_c\":%.2f,\"humidity_pct\":%.1f,\"co2_ppm\":%u}",
                nodeId,
                reading.temperatureC,
                reading.humidityPct,
                static_cast<unsigned int>(reading.co2Ppm));
        }
        else
        {
            length = std::snprintf(
                output,
                outputSize,
                "{\"node\":\"%s\",\"type\":\"climate\",\"temperature_c\":%.2f,\"humidity_pct\":%.1f}",
                nodeId,
                reading.temperatureC,
                reading.humidityPct);
        }
        break;

    case ProtocolRequestKind::ClimateCo2:
        if (reading.hasCo2)
        {
            length = std::snprintf(
                output,
                outputSize,
                "{\"node\":\"%s\",\"type\":\"climate\",\"co2_ppm\":%u}",
                nodeId,
                static_cast<unsigned int>(reading.co2Ppm));
        }
        else
        {
            return appendError(nodeId, "field_unavailable", output, outputSize);
        }
        break;

    case ProtocolRequestKind::ClimateTemperature:
        length = std::snprintf(
            output,
            outputSize,
            "{\"node\":\"%s\",\"type\":\"climate\",\"temperature_c\":%.2f}",
            nodeId,
            reading.temperatureC);
        break;

    case ProtocolRequestKind::ClimateHumidity:
        length = std::snprintf(
            output,
            outputSize,
            "{\"node\":\"%s\",\"type\":\"climate\",\"humidity_pct\":%.1f}",
            nodeId,
            reading.humidityPct);
        break;

    case ProtocolRequestKind::Presence:
    case ProtocolRequestKind::PresenceDetected:
    case ProtocolRequestKind::None:
    case ProtocolRequestKind::Invalid:
    case ProtocolRequestKind::Info:
        return appendError(nodeId, "invalid_request", output, outputSize);
    }

    return length >= 0 && static_cast<size_t>(length) < outputSize;
}
