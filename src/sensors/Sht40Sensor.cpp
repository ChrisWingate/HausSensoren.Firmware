#include "Sht40Sensor.h"

#include <Arduino.h>
#include <Wire.h>

#include "Crc8.h"

namespace
{
constexpr uint8_t kAddress = 0x44;
constexpr uint8_t kMeasureCommand = 0xFD;

float clampPercent(float value)
{
    if (value < 0.0f)
        return 0.0f;
    if (value > 100.0f)
        return 100.0f;
    return value;
}
}

bool Sht40Sensor::begin()
{
    Wire.beginTransmission(kAddress);
    return Wire.endTransmission() == 0;
}

bool Sht40Sensor::read(SensorReading& reading)
{
    // Mark the output invalid first. It becomes valid only after the complete
    // measurement has passed its checksum checks.
    reading.valid = false;

    Wire.beginTransmission(kAddress);
    Wire.write(kMeasureCommand);
    if (Wire.endTransmission() != 0)
        return false;

    delay(20);

    if (Wire.requestFrom(kAddress, static_cast<uint8_t>(6)) != 6)
        return false;

    // The SHT40 sends temperature and humidity as two 2-byte values, each
    // followed by one CRC byte.
    uint8_t raw[6];
    for (uint8_t i = 0; i < 6; ++i)
        raw[i] = static_cast<uint8_t>(Wire.read());

    if (!crc8Matches(&raw[0], 2, raw[2]) ||
        !crc8Matches(&raw[3], 2, raw[5]))
    {
        return false;
    }

    // Combine the two bytes of each value into one 16-bit number.
    const uint16_t rawTemperature = static_cast<uint16_t>((raw[0] << 8) | raw[1]);
    const uint16_t rawHumidity = static_cast<uint16_t>((raw[3] << 8) | raw[4]);

    reading.valid = true;
    reading.hasCo2 = false;
    reading.co2Ppm = 0;
    reading.temperatureC = -45.0f + 175.0f * rawTemperature / 65535.0f;
    reading.humidityPct = clampPercent(-6.0f + 125.0f * rawHumidity / 65535.0f);
    return true;
}
