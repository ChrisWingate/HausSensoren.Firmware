#include "PresenceSensor.h"

#include <Arduino.h>

#include "../config/NodeConfig.h"

bool PresenceSensor::begin()
{
    pinMode(node_config::RADAR_PRESENCE_PIN, INPUT);
    return true;
}

bool PresenceSensor::read(PresenceReading& reading)
{
    reading.valid = true;
    reading.detected = digitalRead(node_config::RADAR_PRESENCE_PIN) == HIGH;
    return true;
}
