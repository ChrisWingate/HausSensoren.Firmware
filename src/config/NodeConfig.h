#pragma once

#include <stdint.h>

#define NODE_CONFIG_STRINGIFY_INNER(value) #value
#define NODE_CONFIG_STRINGIFY(value) NODE_CONFIG_STRINGIFY_INNER(value)

#ifndef NODE_ID
#error "NODE_ID must be defined by the PlatformIO environment"
#endif

#if defined(SENSOR_SCD41) && defined(SENSOR_SHT40)
#error "Only one sensor type can be selected"
#elif !defined(SENSOR_SCD41) && !defined(SENSOR_SHT40)
#error "A sensor type must be selected"
#endif

namespace node_config
{
constexpr char CONFIG_NODE_ID[] = NODE_CONFIG_STRINGIFY(NODE_ID);

#if defined(SENSOR_SCD41)
constexpr char SENSOR_NAME[] = "scd41";
#else
constexpr char SENSOR_NAME[] = "sht40";
#endif

constexpr int RS485_RX_PIN = 6;
constexpr int RS485_TX_PIN = 5;
constexpr int RS485_DIRECTION_PIN = 3;
constexpr unsigned long RS485_BAUD_RATE = 9600;

constexpr int I2C_SDA_PIN = 7;
constexpr int I2C_SCL_PIN = 8;

constexpr int RADAR_RX_PIN = 2;
constexpr int RADAR_TX_PIN = 4;
constexpr int RADAR_PRESENCE_PIN = 9;

constexpr unsigned long CLIMATE_READ_INTERVAL_MS = 5000;
}
