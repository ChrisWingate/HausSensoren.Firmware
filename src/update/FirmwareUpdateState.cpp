#include "FirmwareUpdateState.h"

#include <cstring>

namespace firmware_update
{
State::State(
    Backend& backend,
    const char* nodeId,
    const char* firmwareVersion,
    uint32_t maxImageSize,
    uint32_t timeoutMs)
    : backend_(backend),
      nodeId_(nodeId),
      firmwareVersion_(firmwareVersion),
      maxImageSize_(maxImageSize),
      timeoutMs_(timeoutMs)
{
}

StateResult State::handleFrame(const Frame& frame, uint32_t nowMs)
{
    if (!isTargetNode(frame))
        return StateResult();

    lastActivityMs_ = nowMs;

    if (frame.opcode == Opcode::Begin)
    {
        if (frame.sequence != 0)
            return failure(ErrorCode::OffsetMismatch, 0);

        if (status_ == Status::Receiving)
            backend_.abort();

        status_ = Status::Idle;
        receivedSize_ = 0;
        expectedSize_ = 0;

        uint32_t imageSize = 0;
        char firmwareVersion[32] = {};
        uint8_t sha256[32] = {};
        if (!parseBeginPayload(
                frame.payload,
                frame.payloadLength,
                imageSize,
                firmwareVersion,
                sha256))
        {
            return failure(ErrorCode::InvalidPayload, 0);
        }

        if (imageSize == 0 || imageSize > maxImageSize_)
            return failure(ErrorCode::InvalidSize, 0);

        if (!versionMatches(firmwareVersion))
            return failure(ErrorCode::InvalidVersion, 0);

        const BackendResult result = backend_.begin(imageSize, sha256);
        if (result != BackendResult::Ok)
        {
            backend_.abort();
            return failure(ErrorCode::BeginFailed, 0);
        }

        expectedSize_ = imageSize;
        receivedSize_ = 0;
        status_ = Status::Receiving;
        return success(0);
    }

    if (frame.opcode == Opcode::Data)
    {
        if (status_ != Status::Receiving)
            return failure(ErrorCode::InvalidState, receivedSize_);

        if (frame.sequence != receivedSize_)
            return failure(ErrorCode::OffsetMismatch, receivedSize_);

        if (frame.payloadLength == 0 ||
            frame.payloadLength > 256 ||
            receivedSize_ + frame.payloadLength > expectedSize_)
        {
            return failure(ErrorCode::InvalidSize, receivedSize_);
        }

        const BackendResult result = backend_.write(
            frame.payload,
            frame.payloadLength);
        if (result != BackendResult::Ok)
        {
            backend_.abort();
            status_ = Status::Idle;
            return failure(ErrorCode::WriteFailed, receivedSize_);
        }

        receivedSize_ += frame.payloadLength;
        return success(receivedSize_);
    }

    if (frame.opcode == Opcode::Commit)
    {
        if (frame.sequence != 0)
            return failure(ErrorCode::OffsetMismatch, receivedSize_);

        if (status_ != Status::Receiving)
            return failure(ErrorCode::InvalidState, receivedSize_);

        if (frame.payloadLength != 0)
            return failure(ErrorCode::InvalidPayload, receivedSize_);

        if (receivedSize_ != expectedSize_)
            return failure(ErrorCode::InvalidState, receivedSize_);

        const BackendResult result = backend_.end();
        if (result != BackendResult::Ok)
        {
            backend_.abort();
            status_ = Status::Idle;

            if (result == BackendResult::HashMismatch)
                return failure(ErrorCode::HashMismatch, receivedSize_);
            if (result == BackendResult::ActivateFailed)
                return failure(ErrorCode::ActivateFailed, receivedSize_);

            return failure(ErrorCode::CommitFailed, receivedSize_);
        }

        status_ = Status::Committed;
        restartRequested_ = true;
        return success(receivedSize_);
    }

    if (frame.opcode == Opcode::Abort)
    {
        if (frame.sequence != 0)
            return failure(ErrorCode::OffsetMismatch, receivedSize_);

        if (frame.payloadLength != 0)
            return failure(ErrorCode::InvalidPayload, receivedSize_);

        if (status_ == Status::Receiving)
            backend_.abort();

        status_ = Status::Idle;
        receivedSize_ = 0;
        expectedSize_ = 0;
        return success(0);
    }

    return failure(ErrorCode::InvalidOpcode, receivedSize_);
}

StateResult State::pollTimeout(uint32_t nowMs)
{
    if (status_ != Status::Receiving ||
        static_cast<uint32_t>(nowMs - lastActivityMs_) < timeoutMs_)
    {
        return StateResult();
    }

    backend_.abort();
    status_ = Status::Idle;
    receivedSize_ = 0;
    expectedSize_ = 0;
    return failure(ErrorCode::Timeout, 0);
}

bool State::isActive() const
{
    return status_ == Status::Receiving;
}

bool State::restartRequested() const
{
    return restartRequested_;
}

void State::clearRestartRequest()
{
    restartRequested_ = false;
}

StateResult State::success(uint32_t nextOffset)
{
    StateResult result;
    result.handled = true;
    result.responseNeeded = true;
    result.response.success = true;
    result.response.errorCode = ErrorCode::None;
    result.response.nextOffset = nextOffset;
    return result;
}

StateResult State::failure(ErrorCode errorCode, uint32_t nextOffset)
{
    StateResult result;
    result.handled = true;
    result.responseNeeded = true;
    result.response.success = false;
    result.response.errorCode = errorCode;
    result.response.nextOffset = nextOffset;
    return result;
}

bool State::isTargetNode(const Frame& frame) const
{
    if (nodeId_ == nullptr)
        return false;

    const size_t nodeIdLength = std::strlen(nodeId_);
    if (nodeIdLength >= NODE_ID_SIZE)
        return false;

    return std::memcmp(frame.nodeId, nodeId_, nodeIdLength) == 0 &&
           frame.nodeId[nodeIdLength] == '\0';
}

bool State::versionMatches(const char* version) const
{
    if (firmwareVersion_ == nullptr || version == nullptr)
        return false;

    const size_t versionLength = std::strlen(firmwareVersion_);
    if (versionLength >= 32 ||
        std::memcmp(firmwareVersion_, version, versionLength) != 0)
    {
        return false;
    }

    for (size_t index = versionLength; index < 32; ++index)
    {
        if (version[index] != '\0')
            return false;
    }

    return true;
}
}
