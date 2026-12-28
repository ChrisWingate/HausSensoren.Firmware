#pragma once

#include <stddef.h>
#include <stdint.h>

#include "FirmwareUpdateProtocol.h"

namespace firmware_update
{
enum class BackendResult
{
    Ok,
    BeginFailed,
    WriteFailed,
    CommitFailed,
    HashMismatch,
    ActivateFailed
};

class Backend
{
public:
    virtual ~Backend() = default;
    virtual BackendResult begin(uint32_t imageSize, const uint8_t sha256[32]) = 0;
    virtual BackendResult write(const uint8_t* data, size_t length) = 0;
    virtual BackendResult end() = 0;
    virtual void abort() = 0;
};

struct StateResult
{
    bool handled = false;
    ErrorCode errorCode = ErrorCode::None;
    uint32_t nextOffset = 0;
};

class State
{
public:
    State(
        Backend& backend,
        const char* nodeId,
        uint32_t maxImageSize,
        uint32_t timeoutMs);

    StateResult handleFrame(const Frame& frame, uint32_t nowMs);
    StateResult pollTimeout(uint32_t nowMs);
    bool isActive() const;

private:
    enum class Status
    {
        Idle,
        Receiving
    };

    Backend& backend_;
    const char* nodeId_;
    uint32_t maxImageSize_;
    uint32_t timeoutMs_;
    Status status_ = Status::Idle;
    uint32_t expectedSize_ = 0;
    uint32_t receivedSize_ = 0;
    uint32_t lastActivityMs_ = 0;

    StateResult success(uint32_t nextOffset);
    StateResult failure(ErrorCode errorCode, uint32_t nextOffset);
    bool isTargetNode(const Frame& frame) const;
};
}
