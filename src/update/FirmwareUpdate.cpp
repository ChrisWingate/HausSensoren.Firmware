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
          node_config::FIRMWARE_MAX_SIZE,
          node_config::FIRMWARE_UPDATE_TIMEOUT_MS)
{
}

bool FirmwareUpdate::feedByte(uint8_t byte)
{
    parserLastActivityMs_ = millis();
    const ParserFeedResult parserResult = parser_.feedByte(byte);

    if (parserResult == ParserFeedResult::None)
        return false;

    if (parserResult == ParserFeedResult::Invalid)
    {
        sendInvalidFrameResponse();
        return true;
    }

    handleFrame(parser_.frame());
    return true;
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
    if (result.handled)
        sendResponse(0, result.errorCode, result.nextOffset);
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

    sendResponse(frame.sequence, result.errorCode, result.nextOffset);

    if (frame.opcode == Opcode::Commit &&
        result.errorCode == ErrorCode::None)
    {
        delay(50);
        ESP.restart();
    }

    return true;
}

void FirmwareUpdate::sendResponse(
    uint32_t sequence,
    ErrorCode errorCode,
    uint32_t nextOffset)
{
    uint8_t payload[ACK_PAYLOAD_SIZE];
    payload[0] = errorCode == ErrorCode::None ? 0u : 1u;
    payload[1] = static_cast<uint8_t>(errorCode);
    payload[2] = static_cast<uint8_t>(nextOffset);
    payload[3] = static_cast<uint8_t>(nextOffset >> 8);
    payload[4] = static_cast<uint8_t>(nextOffset >> 16);
    payload[5] = static_cast<uint8_t>(nextOffset >> 24);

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
    sendResponse(0, ErrorCode::InvalidFrame, 0);
}
}
