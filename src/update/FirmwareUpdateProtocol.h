#pragma once

#include <stddef.h>
#include <stdint.h>

namespace firmware_update
{
constexpr uint8_t MAGIC_FIRST = 0xA5;
constexpr uint8_t MAGIC_SECOND = 0x5A;
constexpr uint8_t PROTOCOL_VERSION = 1;
constexpr size_t NODE_ID_SIZE = 32;
constexpr size_t MAX_PAYLOAD_SIZE = 256;
constexpr size_t BEGIN_PAYLOAD_SIZE = 68;
constexpr size_t ACK_PAYLOAD_SIZE = 6;
constexpr size_t HEADER_SIZE = 42;
constexpr size_t CRC_SIZE = 4;
constexpr size_t MAX_FRAME_SIZE = HEADER_SIZE + MAX_PAYLOAD_SIZE + CRC_SIZE;

enum class Opcode : uint8_t
{
    Begin = 0x01,
    Data = 0x02,
    Commit = 0x03,
    Abort = 0x04,
    Ack = 0x10
};

enum class ErrorCode : uint8_t
{
    None = 0,
    InvalidFrame = 1,
    WrongNode = 2,
    InvalidSize = 3,
    InvalidVersion = 4,
    HashMismatch = 5,
    BeginFailed = 6,
    OffsetMismatch = 7,
    WriteFailed = 8,
    CommitFailed = 9,
    Timeout = 10,
    InvalidState = 11,
    InvalidOpcode = 12,
    InvalidPayload = 13,
    ActivateFailed = 14
};

struct Frame
{
    Opcode opcode = Opcode::Abort;
    uint32_t sequence = 0;
    uint16_t payloadLength = 0;
    uint8_t nodeId[NODE_ID_SIZE] = {};
    uint8_t payload[MAX_PAYLOAD_SIZE] = {};
};

enum class ParserFeedResult
{
    None,
    Complete,
    Invalid
};

class FrameParser
{
public:
    ParserFeedResult feedByte(uint8_t byte);
    const Frame& frame() const;
    bool isActive() const;
    void reset();

private:
    enum class State
    {
        WaitingForMagic,
        WaitingForSecondMagic,
        ReadingHeader,
        ReadingPayload,
        ReadingCrc
    };

    State state_ = State::WaitingForMagic;
    size_t frameLength_ = 0;
    size_t expectedFrameLength_ = 0;
    uint8_t frameBytes_[MAX_FRAME_SIZE] = {};
    Frame frame_;

    void finishFrame();
};

uint32_t crc32(const uint8_t* data, size_t length);

bool buildFrame(
    Opcode opcode,
    const char* nodeId,
    uint32_t sequence,
    const uint8_t* payload,
    size_t payloadLength,
    uint8_t* output,
    size_t outputSize,
    size_t& frameLength);

bool buildBeginPayload(
    uint32_t imageSize,
    const char* firmwareVersion,
    const uint8_t sha256[32],
    uint8_t* output,
    size_t outputSize);

bool parseBeginPayload(
    const uint8_t* payload,
    size_t payloadLength,
    uint32_t& imageSize,
    char firmwareVersion[32],
    uint8_t sha256[32]);
}
