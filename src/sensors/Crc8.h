#pragma once

#include <stddef.h>
#include <stdint.h>

inline bool crc8Matches(const uint8_t* data, size_t dataLength, uint8_t expected)
{
    uint8_t crc = 0xFF;

    for (size_t i = 0; i < dataLength; ++i)
    {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit)
        {
            crc = (crc & 0x80) != 0 ? static_cast<uint8_t>((crc << 1) ^ 0x31) : static_cast<uint8_t>(crc << 1);
        }
    }

    return crc == expected;
}
