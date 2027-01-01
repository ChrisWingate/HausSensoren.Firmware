#include "Rs485.h"

#include <Arduino.h>

#include <cstring>

#include "../config/NodeConfig.h"

void rs485Begin()
{
    pinMode(node_config::RS485_DIRECTION_PIN, OUTPUT);
    digitalWrite(node_config::RS485_DIRECTION_PIN, LOW);
    Serial1.begin(
        node_config::RS485_BAUD_RATE,
        SERIAL_8N1,
        node_config::RS485_RX_PIN,
        node_config::RS485_TX_PIN);
}

bool rs485PollByte(uint8_t& output)
{
    if (Serial1.available() <= 0)
        return false;

    output = static_cast<uint8_t>(Serial1.read());
    return true;
}

void rs485Send(const char* message)
{
    if (message == nullptr)
        return;

    rs485SendBytes(
        reinterpret_cast<const uint8_t*>(message),
        std::strlen(message));
}

void rs485SendBytes(const uint8_t* data, size_t length)
{
    if (data == nullptr || length == 0)
        return;

    digitalWrite(node_config::RS485_DIRECTION_PIN, HIGH);
    Serial1.write(data, length);
    Serial1.write('\n');
    Serial1.flush();
    delayMicroseconds(200);
    digitalWrite(node_config::RS485_DIRECTION_PIN, LOW);
}
