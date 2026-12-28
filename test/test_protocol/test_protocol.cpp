#include <unity.h>

#include "../../src/protocol/Protocol.h"

namespace
{
void testParseClimateRequest()
{
    ProtocolRequest request;
    TEST_ASSERT_TRUE(protocolParseRequest("GET wohnzimmer climate", "wohnzimmer", request));
    TEST_ASSERT_EQUAL(static_cast<int>(ProtocolRequestKind::Climate), static_cast<int>(request.kind));
}

void testParseFieldRequest()
{
    ProtocolRequest request;
    TEST_ASSERT_TRUE(protocolParseRequest("GET wohnzimmer climate.co2", "wohnzimmer", request));
    TEST_ASSERT_EQUAL(static_cast<int>(ProtocolRequestKind::ClimateCo2), static_cast<int>(request.kind));
}

void testRejectWrongNode()
{
    ProtocolRequest request;
    TEST_ASSERT_FALSE(protocolParseRequest("GET kueche climate", "wohnzimmer", request));
    TEST_ASSERT_EQUAL(static_cast<int>(ProtocolRequestKind::None), static_cast<int>(request.kind));
}

void testBuildScd41Response()
{
    ProtocolRequest request;
    TEST_ASSERT_TRUE(protocolParseRequest("GET wohnzimmer climate", "wohnzimmer", request));

    SensorReading reading;
    reading.valid = true;
    reading.hasCo2 = true;
    reading.co2Ppm = 842;
    reading.temperatureC = 22.35f;
    reading.humidityPct = 47.6f;

    char response[192];
    TEST_ASSERT_TRUE(protocolBuildResponse(
        request,
        "wohnzimmer",
        "scd41",
        true,
        reading,
        true,
        PresenceReading(),
        response,
        sizeof(response)));

    TEST_ASSERT_EQUAL_STRING(
        "{\"node\":\"wohnzimmer\",\"type\":\"climate\",\"temperature_c\":22.35,\"humidity_pct\":47.6,\"co2_ppm\":842}",
        response);
}

void testBuildInvalidRequestResponse()
{
    ProtocolRequest request;
    TEST_ASSERT_TRUE(protocolParseRequest("GET wohnzimmer unknown", "wohnzimmer", request));

    char response[192];
    TEST_ASSERT_TRUE(protocolBuildResponse(
        request,
        "wohnzimmer",
        "scd41",
        true,
        SensorReading(),
        true,
        PresenceReading(),
        response,
        sizeof(response)));

    TEST_ASSERT_EQUAL_STRING(
        "{\"node\":\"wohnzimmer\",\"type\":\"error\",\"code\":\"invalid_request\"}",
        response);
}

void testBuildInfoErrorStatus()
{
    ProtocolRequest request;
    TEST_ASSERT_TRUE(protocolParseRequest("GET wohnzimmer info", "wohnzimmer", request));

    char response[192];
    TEST_ASSERT_TRUE(protocolBuildResponse(
        request,
        "wohnzimmer",
        "scd41",
        false,
        SensorReading(),
        false,
        PresenceReading(),
        response,
        sizeof(response)));

    TEST_ASSERT_EQUAL_STRING(
        "{\"node\":\"wohnzimmer\",\"type\":\"info\",\"sensor\":\"scd41\",\"status\":\"error\"}",
        response);
}

void testParsePresenceRequest()
{
    ProtocolRequest request;
    TEST_ASSERT_TRUE(protocolParseRequest("GET wohnzimmer presence.detected", "wohnzimmer", request));
    TEST_ASSERT_EQUAL(static_cast<int>(ProtocolRequestKind::PresenceDetected), static_cast<int>(request.kind));
}

void testBuildPresenceResponse()
{
    ProtocolRequest request;
    TEST_ASSERT_TRUE(protocolParseRequest("GET wohnzimmer presence", "wohnzimmer", request));

    PresenceReading presenceReading;
    presenceReading.valid = true;
    presenceReading.detected = true;

    char response[192];
    TEST_ASSERT_TRUE(protocolBuildResponse(
        request,
        "wohnzimmer",
        "scd41",
        true,
        SensorReading(),
        true,
        presenceReading,
        response,
        sizeof(response)));

    TEST_ASSERT_EQUAL_STRING(
        "{\"node\":\"wohnzimmer\",\"type\":\"presence\",\"present\":true}",
        response);
}
}

void setUp()
{
}

void tearDown()
{
}

int main(int, char**)
{
    UNITY_BEGIN();
    RUN_TEST(testParseClimateRequest);
    RUN_TEST(testParseFieldRequest);
    RUN_TEST(testRejectWrongNode);
    RUN_TEST(testBuildScd41Response);
    RUN_TEST(testBuildInvalidRequestResponse);
    RUN_TEST(testBuildInfoErrorStatus);
    RUN_TEST(testParsePresenceRequest);
    RUN_TEST(testBuildPresenceResponse);
    return UNITY_END();
}
