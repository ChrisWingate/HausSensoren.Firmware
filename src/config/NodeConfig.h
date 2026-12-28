#pragma once

#include <stddef.h>
#include <stdint.h>

#define NODE_CONFIG_STRINGIFY_INNER(value) #value
#define NODE_CONFIG_STRINGIFY(value) NODE_CONFIG_STRINGIFY_INNER(value)

#ifndef NODE_ID
#error "NODE_ID must be defined by the PlatformIO environment"
#endif

#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION "dev"
#endif

#if defined(SENSOR_SCD41) && defined(SENSOR_SHT40)
#error "Only one sensor type can be selected"
#elif !defined(SENSOR_SCD41) && !defined(SENSOR_SHT40)
#error "A sensor type must be selected"
#endif

namespace node_config
{
// The pin numbers below are ESP32 GPIO numbers. They describe the hardware
// wiring of the node, not Arduino pin aliases. The mapping is documented in
// hardware/Sensorknoten Small.kicad_sch.
constexpr char CONFIG_NODE_ID[] = NODE_CONFIG_STRINGIFY(NODE_ID);
constexpr char CONFIG_FIRMWARE_VERSION[] = FIRMWARE_VERSION;

#if defined(SENSOR_SCD41)
constexpr char SENSOR_NAME[] = "scd41";
#else
constexpr char SENSOR_NAME[] = "sht40";
#endif

// RS485 uses UART1. The schema connects:
// RS485_RX to D5_GPIO6, RS485_TX to D4_GPIO5, and RS485_DE to D2_GPIO3.
// RX/TX are viewed from the ESP32.
constexpr int RS485_RX_PIN = 6;
constexpr int RS485_TX_PIN = 5;

// DE/RE control pin of the RS485 transceiver. LOW selects receive mode,
// HIGH selects send mode. Rs485.cpp switches it around every response.
constexpr int RS485_DIRECTION_PIN = 3;
constexpr unsigned long RS485_BAUD_RATE = 9600;

constexpr size_t FIRMWARE_MAX_SIZE = 0x330000;
constexpr uint32_t FIRMWARE_UPDATE_TIMEOUT_MS = 600000;
constexpr uint32_t FIRMWARE_FRAME_TIMEOUT_MS = 2000;

// I2C pins for the climate sensor. The schema connects I2C_SDA to D8_GPIO7
// and I2C_SCL to D9_GPIO8. Wire.begin() uses these GPIOs.
constexpr int I2C_SDA_PIN = 7;
constexpr int I2C_SCL_PIN = 8;

// Radar UART pins. The schema connects RADAR_RX to D1_GPIO2 and RADAR_TX to
// D3_GPIO4. They are reserved for a future serial interface and are currently
// not used by the firmware.
constexpr int RADAR_RX_PIN = 2;
constexpr int RADAR_TX_PIN = 4;

// Digital presence signal from the radar. The schema connects RADAR_OT2 to
// D10_GPIO9. PresenceSensor.cpp reads it directly.
constexpr int RADAR_PRESENCE_PIN = 9;

constexpr unsigned long CLIMATE_READ_INTERVAL_MS = 5000;
}
