#include "Rs485Router.h"

#include <Arduino.h>

#include "Rs485.h"
#include "../update/FirmwareUpdateProtocol.h"

Rs485Router::Rs485Router()
{
}

bool Rs485Router::pollLine(
    char* output,
    size_t outputSize,
    firmware_update::FirmwareUpdate& firmwareUpdate)
{
    if (output == nullptr || outputSize < 2)
        return false;

    if (!Serial1.available())
        return false;

    if (binaryMode_ ||
        Serial1.peek() == firmware_update::MAGIC_FIRST)
    {
        binaryMode_ = true;
        while (Serial1.available())
        {
            const uint8_t byte =
                static_cast<uint8_t>(Serial1.read());
            if (firmwareUpdate.feedByte(byte))
                binaryMode_ = false;
        }
        return false;
    }

    if (firmwareUpdate.isActive())
    {
        uint8_t byte = 0;
        while (rs485PollByte(byte))
            firmwareUpdate.feedByte(byte);
        return false;
    }

    const size_t length = Serial1.readBytesUntil(
        '\n',
        output,
        outputSize - 1);

    if (length == 0)
        return false;

    if (length > 0 && output[length - 1] == '\r')
        output[length - 1] = '\0';
    else
        output[length] = '\0';

    return true;
}
