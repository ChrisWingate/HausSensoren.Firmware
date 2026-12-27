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
constexpr char kNodeId[] = NODE_CONFIG_STRINGIFY(NODE_ID);

#if defined(SENSOR_SCD41)
constexpr char kSensorName[] = "scd41";
#else
constexpr char kSensorName[] = "sht40";
#endif

constexpr int kRs485RxPin = 6;
constexpr int kRs485TxPin = 5;
constexpr int kRs485DirectionPin = 3;
constexpr unsigned long kRs485BaudRate = 9600;

constexpr int kI2cSdaPin = 7;
constexpr int kI2cSclPin = 8;

constexpr int kRadarRxPin = 2;
constexpr int kRadarTxPin = 4;
constexpr int kRadarPresencePin = 9;

constexpr unsigned long kClimateReadIntervalMs = 5000;
}
