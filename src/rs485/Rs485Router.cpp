#include "Rs485Router.h"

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

    uint8_t byte = 0;
    while (rs485PollByte(byte))
    {
        if (binaryMode_ && !firmwareUpdate.isParsingFrame())
            binaryMode_ = false;

        if (binaryMode_)
        {
            const firmware_update::FeedResult result =
                firmwareUpdate.feedByte(byte);
            if (result != firmware_update::FeedResult::None)
                binaryMode_ = false;
            continue;
        }

        if (byte == firmware_update::MAGIC_FIRST)
        {
            binaryMode_ = true;
            lineLength_ = 0;
            lineOverflow_ = false;
            firmwareUpdate.feedByte(byte);
            continue;
        }

        if (firmwareUpdate.isActive())
            continue;

        if (byte == '\r' || byte == '\n')
        {
            if (lineOverflow_)
            {
                lineOverflow_ = false;
                lineLength_ = 0;
                continue;
            }

            if (lineLength_ == 0)
                continue;

            output[lineLength_] = '\0';
            lineLength_ = 0;
            return true;
        }

        if (lineOverflow_)
            continue;

        if (lineLength_ + 1 >= outputSize)
        {
            lineOverflow_ = true;
            lineLength_ = 0;
            continue;
        }

        output[lineLength_++] = static_cast<char>(byte);
    }

    return false;
}
