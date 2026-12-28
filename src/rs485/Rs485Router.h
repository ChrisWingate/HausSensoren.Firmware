#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../update/FirmwareUpdate.h"

class Rs485Router
{
public:
    Rs485Router();
    bool pollLine(
        char* output,
        size_t outputSize,
        firmware_update::FirmwareUpdate& firmwareUpdate);

private:
    bool binaryMode_ = false;
    bool lineOverflow_ = false;
    size_t lineLength_ = 0;
};
