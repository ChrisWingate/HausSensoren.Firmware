#include "FirmwareUpdateProtocol.h"

#include <cstring>

namespace firmware_update
{
namespace
{
void writeUint16LittleEndian(uint8_t* output, uint16_t value)
{
    output[0] = static_cast<uint8_t>(value);
    output[1] = static_cast<uint8_t>(value >> 8);
}

void writeUint32LittleEndian(uint8_t* output, uint32_t value)
{
    output[0] = static_cast<uint8_t>(value);
    output[1] = static_cast<uint8_t>(value >> 8);
    output[2] = static_cast<uint8_t>(value >> 16);
    output[3] = static_cast<uint8_t>(value >> 24);
}

uint16_t readUint16LittleEndian(const uint8_t* input)
{
    return static_cast<uint16_t>(input[0]) |
           (static_cast<uint16_t>(input[1]) << 8);
}

uint32_t readUint32LittleEndian(const uint8_t* input)
{
    return static_cast<uint32_t>(input[0]) |
           (static_cast<uint32_t>(input[1]) << 8) |
           (static_cast<uint32_t>(input[2]) << 16) |
           (static_cast<uint32_t>(input[3]) << 24);
}

bool isValidNodeId(const char* nodeId)
{
    if (nodeId == nullptr)
        return false;

    const size_t length = std::strlen(nodeId);
    return length > 0 && length < NODE_ID_SIZE;
}

}

uint32_t crc32(const uint8_t* data, size_t length)
{
    if (data == nullptr)
        return 0;

    uint32_t crc = 0xFFFFFFFF;
    for (size_t index = 0; index < length; ++index)
    {
        crc ^= data[index];
        for (uint8_t bit = 0; bit < 8; ++bit)
        {
            const uint32_t mask = (crc & 1u) ? 0xFFFFFFFFu : 0u;
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }

    return crc ^ 0xFFFFFFFFu;
}

ParserFeedResult FrameParser::feedByte(uint8_t byte)
{
    if (state_ == State::WaitingForMagic)
    {
        if (byte == MAGIC_FIRST)
        {
            frameBytes_[0] = byte;
            frameLength_ = 1;
            state_ = State::WaitingForSecondMagic;
        }
        return ParserFeedResult::None;
    }

    if (state_ == State::WaitingForSecondMagic)
    {
        if (byte == MAGIC_SECOND)
        {
            frameBytes_[1] = byte;
            frameLength_ = 2;
            state_ = State::ReadingHeader;
        }
        else if (byte == MAGIC_FIRST)
        {
            frameBytes_[0] = byte;
            frameLength_ = 1;
        }
        else
        {
            reset();
        }
        return ParserFeedResult::None;
    }

    if (frameLength_ >= MAX_FRAME_SIZE)
    {
        reset();
        return ParserFeedResult::Invalid;
    }

    frameBytes_[frameLength_++] = byte;

    if (state_ == State::ReadingHeader)
    {
        if (frameLength_ < HEADER_SIZE)
            return ParserFeedResult::None;

        const uint8_t version = frameBytes_[2];
        const uint16_t payloadLength = readUint16LittleEndian(frameBytes_ + 40);

        if (version != PROTOCOL_VERSION || payloadLength > MAX_PAYLOAD_SIZE)
        {
            reset();
            return ParserFeedResult::Invalid;
        }

        expectedFrameLength_ = HEADER_SIZE + payloadLength + CRC_SIZE;
        state_ = payloadLength == 0
                     ? State::ReadingCrc
                     : State::ReadingPayload;
        return ParserFeedResult::None;
    }

    if (state_ == State::ReadingPayload)
    {
        if (frameLength_ < expectedFrameLength_ - CRC_SIZE)
            return ParserFeedResult::None;

        state_ = State::ReadingCrc;
        return ParserFeedResult::None;
    }

    if (frameLength_ < expectedFrameLength_)
        return ParserFeedResult::None;

    const uint32_t expectedCrc = readUint32LittleEndian(
        frameBytes_ + expectedFrameLength_ - CRC_SIZE);
    const uint32_t actualCrc = crc32(
        frameBytes_,
        expectedFrameLength_ - CRC_SIZE);

    if (expectedCrc != actualCrc)
    {
        reset();
        return ParserFeedResult::Invalid;
    }

    finishFrame();
    reset();
    return ParserFeedResult::Complete;
}

const Frame& FrameParser::frame() const
{
    return frame_;
}

bool FrameParser::isActive() const
{
    return state_ != State::WaitingForMagic;
}

void FrameParser::reset()
{
    state_ = State::WaitingForMagic;
    frameLength_ = 0;
    expectedFrameLength_ = 0;
}

void FrameParser::finishFrame()
{
    frame_.opcode = static_cast<Opcode>(frameBytes_[3]);
    frame_.sequence = readUint32LittleEndian(frameBytes_ + 36);
    frame_.payloadLength = readUint16LittleEndian(frameBytes_ + 40);
    std::memcpy(frame_.nodeId, frameBytes_ + 4, NODE_ID_SIZE);
    std::memcpy(
        frame_.payload,
        frameBytes_ + HEADER_SIZE,
        frame_.payloadLength);
}

bool buildFrame(
    Opcode opcode,
    const char* nodeId,
    uint32_t sequence,
    const uint8_t* payload,
    size_t payloadLength,
    uint8_t* output,
    size_t outputSize,
    size_t& frameLength)
{
    frameLength = 0;
    if (!isValidNodeId(nodeId) ||
        payloadLength > MAX_PAYLOAD_SIZE ||
        (payloadLength > 0 && payload == nullptr) ||
        output == nullptr)
    {
        return false;
    }

    const size_t requiredSize = HEADER_SIZE + payloadLength + CRC_SIZE;
    if (outputSize < requiredSize)
        return false;

    output[0] = MAGIC_FIRST;
    output[1] = MAGIC_SECOND;
    output[2] = PROTOCOL_VERSION;
    output[3] = static_cast<uint8_t>(opcode);

    const size_t nodeIdLength = std::strlen(nodeId);
    std::memcpy(output + 4, nodeId, nodeIdLength);
    std::memset(output + 4 + nodeIdLength, 0, NODE_ID_SIZE - nodeIdLength);

    writeUint32LittleEndian(output + 36, sequence);
    writeUint16LittleEndian(output + 40, static_cast<uint16_t>(payloadLength));

    if (payloadLength > 0)
        std::memcpy(output + HEADER_SIZE, payload, payloadLength);

    const uint32_t checksum = crc32(output, requiredSize - CRC_SIZE);
    writeUint32LittleEndian(output + requiredSize - CRC_SIZE, checksum);

    frameLength = requiredSize;
    return true;
}

bool buildBeginPayload(
    uint32_t imageSize,
    const char* firmwareVersion,
    const uint8_t sha256[32],
    uint8_t* output,
    size_t outputSize)
{
    if (firmwareVersion == nullptr ||
        sha256 == nullptr ||
        output == nullptr ||
        outputSize < BEGIN_PAYLOAD_SIZE)
    {
        return false;
    }

    const size_t versionLength = std::strlen(firmwareVersion);
    if (versionLength >= 32)
        return false;

    writeUint32LittleEndian(output, imageSize);
    std::memcpy(output + 4, firmwareVersion, versionLength);
    std::memset(output + 4 + versionLength, 0, 32 - versionLength);
    std::memcpy(output + 36, sha256, 32);

    return true;
}

bool parseBeginPayload(
    const uint8_t* payload,
    size_t payloadLength,
    uint32_t& imageSize,
    char firmwareVersion[32],
    uint8_t sha256[32])
{
    if (payload == nullptr ||
        firmwareVersion == nullptr ||
        sha256 == nullptr ||
        payloadLength != BEGIN_PAYLOAD_SIZE)
    {
        return false;
    }

    imageSize = readUint32LittleEndian(payload);
    std::memcpy(firmwareVersion, payload + 4, 32);
    firmwareVersion[31] = '\0';
    std::memcpy(sha256, payload + 36, 32);

    return true;
}
}
