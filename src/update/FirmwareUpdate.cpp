#include "FirmwareUpdate.h"

#include <Arduino.h>
#include <Update.h>

#include "../config/NodeConfig.h"
#include "../debug/HausDebug.h"
#include "../rs485/Rs485.h"

namespace firmware_update
{
namespace
{
bool sha256ToHex(const uint8_t sha256[32], char output[65])
{
    if (sha256 == nullptr || output == nullptr)
        return false;

    static constexpr char HEX_DIGITS[] = "0123456789abcdef";
    for (size_t index = 0; index < 32; ++index)
    {
        output[index * 2] = HEX_DIGITS[sha256[index] >> 4];
        output[index * 2 + 1] = HEX_DIGITS[sha256[index] & 0x0F];
    }
    output[64] = '\0';
    return true;
}
}

BackendResult Esp32Backend::begin(
    uint32_t imageSize,
    const uint8_t sha256[32])
{
    if (Update.isRunning())
        Update.abort();

    Update.clearError();
    if (!Update.begin(imageSize, U_FLASH))
        return BackendResult::BeginFailed;

    char sha256Hex[65];
    if (!sha256ToHex(sha256, sha256Hex) ||
        !Update.setSHA256(sha256Hex))
    {
        Update.abort();
        return BackendResult::BeginFailed;
    }

    return BackendResult::Ok;
}

BackendResult Esp32Backend::write(
    const uint8_t* data,
    size_t length)
{
    if (data == nullptr || length == 0)
        return BackendResult::WriteFailed;

    return Update.write(
               const_cast<uint8_t*>(data),
               length) == length
               ? BackendResult::Ok
               : BackendResult::WriteFailed;
}

BackendResult Esp32Backend::end()
{
    if (!Update.end())
    {
        if (Update.getError() == UPDATE_ERROR_SHA256 ||
            Update.getError() == UPDATE_ERROR_MD5)
        {
            return BackendResult::HashMismatch;
        }
        if (Update.getError() == UPDATE_ERROR_ACTIVATE)
            return BackendResult::ActivateFailed;

        return BackendResult::CommitFailed;
    }

    return BackendResult::Ok;
}

void Esp32Backend::abort()
{
    if (Update.isRunning())
        Update.abort();
}

FirmwareUpdate::FirmwareUpdate()
    : state_(
          backend_,
          node_config::CONFIG_NODE_ID,
          node_config::CONFIG_FIRMWARE_VERSION,
          node_config::FIRMWARE_MAX_SIZE,
          node_config::FIRMWARE_UPDATE_TIMEOUT_MS)
{
}

FeedResult FirmwareUpdate::feedByte(uint8_t byte)
{
    parserLastActivityMs_ = millis();
    const ParserFeedResult parserResult = parser_.feedByte(byte);

    if (parserResult == ParserFeedResult::None)
        return FeedResult::None;

    if (parserResult == ParserFeedResult::Invalid)
    {
        sendInvalidFrameResponse();
        return FeedResult::Invalid;
    }

    return handleFrame(parser_.frame())
               ? FeedResult::Handled
               : FeedResult::Ignored;
}

void FirmwareUpdate::poll()
{
    const uint32_t nowMs = millis();

    if (parser_.isActive() &&
        static_cast<uint32_t>(nowMs - parserLastActivityMs_) >=
            node_config::FIRMWARE_FRAME_TIMEOUT_MS)
    {
        parser_.reset();
        sendInvalidFrameResponse();
    }

    const StateResult result = state_.pollTimeout(nowMs);
    if (result.responseNeeded)
        sendResponse(0, result.response);
}

bool FirmwareUpdate::isActive() const
{
    return state_.isActive();
}

bool FirmwareUpdate::isParsingFrame() const
{
    return parser_.isActive();
}

bool FirmwareUpdate::handleFrame(const Frame& frame)
{
    const StateResult result = state_.handleFrame(frame, millis());
    if (!result.handled)
        return false;

    if (result.responseNeeded)
        sendResponse(frame.sequence, result.response);

    if (state_.restartRequested())
    {
        state_.clearRestartRequest();
        delay(50);
        ESP.restart();
    }

    return true;
}

void FirmwareUpdate::sendResponse(
    uint32_t sequence,
    const Response& response)
{
    uint8_t payload[ACK_PAYLOAD_SIZE];
    payload[0] = response.success ? 0u : 1u;
    payload[1] = static_cast<uint8_t>(response.errorCode);
    payload[2] = static_cast<uint8_t>(response.nextOffset);
    payload[3] = static_cast<uint8_t>(response.nextOffset >> 8);
    payload[4] = static_cast<uint8_t>(response.nextOffset >> 16);
    payload[5] = static_cast<uint8_t>(response.nextOffset >> 24);

    uint8_t frame[MAX_FRAME_SIZE];
    size_t frameLength = 0;
    if (!buildFrame(
            Opcode::Ack,
            node_config::CONFIG_NODE_ID,
            sequence,
            payload,
            sizeof(payload),
            frame,
            sizeof(frame),
            frameLength))
    {
        DEBUG_PRINTLN("Firmware update: response frame too long");
        return;
    }

    rs485SendBytes(frame, frameLength);
}

void FirmwareUpdate::sendInvalidFrameResponse()
{
    Response response;
    response.success = false;
    response.errorCode = ErrorCode::InvalidFrame;
    sendResponse(0, response);
}
}
