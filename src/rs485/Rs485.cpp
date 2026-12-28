#include "Rs485.h"

#include <Arduino.h>

#include "../config/NodeConfig.h"

namespace
{
size_t lineLength = 0;
bool lineOverflow = false;
}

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

bool rs485PollLine(char* output, size_t outputSize)
{
    if (output == nullptr || outputSize < 2)
        return false;

    while (Serial1.available() > 0)
    {
        const char received = static_cast<char>(Serial1.read());

        if (received == '\r' || received == '\n')
        {
            if (lineOverflow)
            {
                lineOverflow = false;
                lineLength = 0;
                return false;
            }

            if (lineLength == 0)
                continue;

            // Add the string terminator so protocolParseRequest can use
            // normal C string functions.
            output[lineLength] = '\0';
            lineLength = 0;
            return true;
        }

        if (lineOverflow)
            continue;

        if (lineLength + 1 >= outputSize)
        {
            lineOverflow = true;
            lineLength = 0;
            continue;
        }

        output[lineLength++] = received;
    }

    return false;
}

void rs485Send(const char* message)
{
    digitalWrite(node_config::RS485_DIRECTION_PIN, HIGH);
    Serial1.print(message);
    Serial1.print('\n');
    Serial1.flush();
    delayMicroseconds(50);
    digitalWrite(node_config::RS485_DIRECTION_PIN, LOW);
}
