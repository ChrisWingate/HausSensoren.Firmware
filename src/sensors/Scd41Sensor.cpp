#include "Scd41Sensor.h"

#include <Arduino.h>
#include <Wire.h>

#include "Crc8.h"

namespace
{
constexpr uint8_t kAddress = 0x62;
constexpr uint8_t kStartPeriodicMeasurement[] = {0x21, 0xB1};
constexpr uint8_t kReadMeasurement[] = {0xEC, 0x05};

float clampPercent(float value)
{
    if (value < 0.0f)
        return 0.0f;
    if (value > 100.0f)
        return 100.0f;
    return value;
}
}

bool Scd41Sensor::begin()
{
    Wire.beginTransmission(kAddress);
    Wire.write(kStartPeriodicMeasurement, sizeof(kStartPeriodicMeasurement));
    return Wire.endTransmission() == 0;
}

bool Scd41Sensor::read(SensorReading& reading)
{
    // Mark the output invalid first. It becomes valid only after the complete
    // measurement has passed its checksum checks.
    reading.valid = false;

    Wire.beginTransmission(kAddress);
    Wire.write(kReadMeasurement, sizeof(kReadMeasurement));
    if (Wire.endTransmission() != 0)
        return false;

    delay(1);

    if (Wire.requestFrom(kAddress, static_cast<uint8_t>(9)) != 9)
        return false;

    // The SCD41 sends three 2-byte values and one CRC byte after each value.
    uint8_t raw[9];
    for (uint8_t i = 0; i < 9; ++i)
        raw[i] = static_cast<uint8_t>(Wire.read());

    if (!crc8Matches(&raw[0], 2, raw[2]) ||
        !crc8Matches(&raw[3], 2, raw[5]) ||
        !crc8Matches(&raw[6], 2, raw[8]))
    {
        return false;
    }

    // Combine the two bytes of each value into one 16-bit number.
    const uint16_t co2 = static_cast<uint16_t>((raw[0] << 8) | raw[1]);
    const uint16_t rawTemperature = static_cast<uint16_t>((raw[3] << 8) | raw[4]);
    const uint16_t rawHumidity = static_cast<uint16_t>((raw[6] << 8) | raw[7]);

    reading.valid = true;
    reading.co2Ppm = co2;
    reading.hasCo2 = true;
    reading.temperatureC = -45.0f + 175.0f * rawTemperature / 65535.0f;
    reading.humidityPct = clampPercent(100.0f * rawHumidity / 65535.0f);
    return true;
}
