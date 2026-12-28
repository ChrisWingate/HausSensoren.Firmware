#include "PresenceSensor.h"

#include <Arduino.h>

#include "../config/NodeConfig.h"

bool PresenceSensor::begin()
{
    pinMode(node_config::kRadarPresencePin, INPUT);
    return true;
}

bool PresenceSensor::read(PresenceReading& reading)
{
    reading.valid = true;
    reading.detected = digitalRead(node_config::kRadarPresencePin) == HIGH;
    return true;
}
