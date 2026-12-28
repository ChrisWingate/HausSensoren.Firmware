#pragma once

#include "FirmwareUpdateProtocol.h"
#include "FirmwareUpdateState.h"

namespace firmware_update
{
enum class FeedResult
{
    None,
    Handled,
    Ignored,
    Invalid
};

class Esp32Backend final : public Backend
{
public:
    BackendResult begin(uint32_t imageSize, const uint8_t sha256[32]) override;
    BackendResult write(const uint8_t* data, size_t length) override;
    BackendResult end() override;
    void abort() override;
};

class FirmwareUpdate
{
public:
    FirmwareUpdate();

    FeedResult feedByte(uint8_t byte);
    void poll();
    bool isActive() const;
    bool isParsingFrame() const;

private:
    Esp32Backend backend_;
    State state_;
    FrameParser parser_;
    uint32_t parserLastActivityMs_ = 0;

    bool handleFrame(const Frame& frame);
    void sendResponse(
        uint32_t sequence,
        const Response& response);
    void sendInvalidFrameResponse();
};
}
