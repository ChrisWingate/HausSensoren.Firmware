#include <unity.h>

#include <cstring>

#include "../../src/update/FirmwareUpdateProtocol.h"
#include "../../src/update/FirmwareUpdateState.h"

namespace
{
using namespace firmware_update;

class FakeBackend final : public Backend
{
public:
    BackendResult beginResult = BackendResult::Ok;
    BackendResult writeResult = BackendResult::Ok;
    BackendResult endResult = BackendResult::Ok;
    uint32_t beginSize = 0;
    size_t writeLength = 0;
    uint32_t writeCalls = 0;
    uint32_t endCalls = 0;
    uint32_t abortCalls = 0;

    BackendResult begin(
        uint32_t imageSize,
        const uint8_t sha256[32]) override
    {
        beginSize = imageSize;
        std::memcpy(expectedSha256, sha256, sizeof(expectedSha256));
        return beginResult;
    }

    BackendResult write(const uint8_t*, size_t length) override
    {
        ++writeCalls;
        writeLength += length;
        return writeResult;
    }

    BackendResult end() override
    {
        ++endCalls;
        return endResult;
    }

    void abort() override
    {
        ++abortCalls;
    }

private:
    uint8_t expectedSha256[32] = {};
};

void setNodeId(Frame& frame, const char* nodeId)
{
    const size_t length = std::strlen(nodeId);
    std::memcpy(frame.nodeId, nodeId, length);
    std::memset(frame.nodeId + length, 0, NODE_ID_SIZE - length);
}

Frame makeBeginFrame(
    const char* nodeId,
    uint32_t imageSize)
{
    Frame frame;
    frame.opcode = Opcode::Begin;
    setNodeId(frame, nodeId);

    uint8_t sha256[32] = {};
    TEST_ASSERT_TRUE(buildBeginPayload(
        imageSize,
        sha256,
        frame.payload,
        sizeof(frame.payload)));
    frame.payloadLength = BEGIN_PAYLOAD_SIZE;
    return frame;
}

void testCrc32KnownVector()
{
    const uint8_t data[] = "123456789";
    TEST_ASSERT_EQUAL_UINT32(0xCBF43926, crc32(data, 9));
}

void testBuildAndParseFrame()
{
    const uint8_t payload[] = {1, 2, 3, 4};
    uint8_t encoded[MAX_FRAME_SIZE];
    size_t encodedLength = 0;

    TEST_ASSERT_TRUE(buildFrame(
        Opcode::Data,
        "wohnzimmer",
        123,
        payload,
        sizeof(payload),
        encoded,
        sizeof(encoded),
        encodedLength));

    FrameParser parser;
    for (size_t index = 0; index < encodedLength; ++index)
    {
        const ParserFeedResult result = parser.feedByte(encoded[index]);
        if (index + 1 < encodedLength)
            TEST_ASSERT_EQUAL(static_cast<int>(ParserFeedResult::None), static_cast<int>(result));
        else
            TEST_ASSERT_EQUAL(static_cast<int>(ParserFeedResult::Complete), static_cast<int>(result));
    }

    TEST_ASSERT_EQUAL(static_cast<int>(Opcode::Data), static_cast<int>(parser.frame().opcode));
    TEST_ASSERT_EQUAL_UINT32(123, parser.frame().sequence);
    TEST_ASSERT_EQUAL_UINT16(sizeof(payload), parser.frame().payloadLength);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(payload, parser.frame().payload, sizeof(payload));
}

void testRejectBadCrc()
{
    uint8_t encoded[MAX_FRAME_SIZE];
    size_t encodedLength = 0;
    TEST_ASSERT_TRUE(buildFrame(
        Opcode::Commit,
        "wohnzimmer",
        0,
        nullptr,
        0,
        encoded,
        sizeof(encoded),
        encodedLength));

    encoded[encodedLength - 1] ^= 0xFF;
    FrameParser parser;
    for (size_t index = 0; index < encodedLength; ++index)
    {
        const ParserFeedResult result = parser.feedByte(encoded[index]);
        if (index + 1 == encodedLength)
            TEST_ASSERT_EQUAL(static_cast<int>(ParserFeedResult::Invalid), static_cast<int>(result));
    }
}

void testBeginDataCommit()
{
    FakeBackend backend;
    State state(backend, "wohnzimmer", 1024, 100);

    Frame begin = makeBeginFrame("wohnzimmer", 4);
    StateResult result = state.handleFrame(begin, 10);
    TEST_ASSERT_TRUE(result.handled);
    TEST_ASSERT_EQUAL(static_cast<int>(ErrorCode::None), static_cast<int>(result.errorCode));
    TEST_ASSERT_EQUAL_UINT32(0, result.nextOffset);

    Frame data;
    data.opcode = Opcode::Data;
    data.sequence = 0;
    data.payloadLength = 4;
    setNodeId(data, "wohnzimmer");
    std::memcpy(data.payload, "test", 4);

    result = state.handleFrame(data, 20);
    TEST_ASSERT_EQUAL(static_cast<int>(ErrorCode::None), static_cast<int>(result.errorCode));
    TEST_ASSERT_EQUAL_UINT32(4, result.nextOffset);

    Frame commit;
    commit.opcode = Opcode::Commit;
    setNodeId(commit, "wohnzimmer");
    result = state.handleFrame(commit, 30);

    TEST_ASSERT_EQUAL(static_cast<int>(ErrorCode::None), static_cast<int>(result.errorCode));
    TEST_ASSERT_EQUAL_UINT32(4, backend.beginSize);
    TEST_ASSERT_EQUAL_UINT32(4, backend.writeLength);
    TEST_ASSERT_EQUAL_UINT32(1, backend.endCalls);
}

void testWrongNodeIsIgnored()
{
    FakeBackend backend;
    State state(backend, "wohnzimmer", 1024, 100);
    Frame begin = makeBeginFrame("kueche", 4);

    const StateResult result = state.handleFrame(begin, 10);
    TEST_ASSERT_FALSE(result.handled);
    TEST_ASSERT_FALSE(state.isActive());
}

void testOffsetMismatch()
{
    FakeBackend backend;
    State state(backend, "wohnzimmer", 1024, 100);
    Frame begin = makeBeginFrame("wohnzimmer", 4);
    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::None),
        static_cast<int>(state.handleFrame(begin, 10).errorCode));

    Frame data;
    data.opcode = Opcode::Data;
    data.sequence = 1;
    data.payloadLength = 1;
    setNodeId(data, "wohnzimmer");
    data.payload[0] = 0xAA;

    const StateResult result = state.handleFrame(data, 20);
    TEST_ASSERT_NOT_EQUAL(
        static_cast<int>(ErrorCode::None),
        static_cast<int>(result.errorCode));
    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::OffsetMismatch),
        static_cast<int>(result.errorCode));
}

void testInvalidSizeAndPayload()
{
    FakeBackend backend;
    State state(backend, "wohnzimmer", 1024, 100);

    Frame tooLarge = makeBeginFrame("wohnzimmer", 1025);
    StateResult result = state.handleFrame(tooLarge, 10);
    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::InvalidSize),
        static_cast<int>(result.errorCode));

    Frame invalidPayload = makeBeginFrame("wohnzimmer", 4);
    invalidPayload.payloadLength = 0;
    result = state.handleFrame(invalidPayload, 20);
    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::InvalidFrame),
        static_cast<int>(result.errorCode));
}

void testHashMismatch()
{
    FakeBackend backend;
    backend.endResult = BackendResult::HashMismatch;
    State state(backend, "wohnzimmer", 1024, 100);

    Frame begin = makeBeginFrame("wohnzimmer", 4);
    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::None),
        static_cast<int>(state.handleFrame(begin, 10).errorCode));

    Frame data;
    data.opcode = Opcode::Data;
    data.sequence = 0;
    data.payloadLength = 4;
    setNodeId(data, "wohnzimmer");
    std::memcpy(data.payload, "test", 4);
    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::None),
        static_cast<int>(state.handleFrame(data, 20).errorCode));

    Frame commit;
    commit.opcode = Opcode::Commit;
    setNodeId(commit, "wohnzimmer");
    const StateResult result = state.handleFrame(commit, 30);

    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::HashMismatch),
        static_cast<int>(result.errorCode));
    TEST_ASSERT_EQUAL_UINT32(1, backend.abortCalls);
}

void testTimeoutAborts()
{
    FakeBackend backend;
    State state(backend, "wohnzimmer", 1024, 100);
    Frame begin = makeBeginFrame("wohnzimmer", 4);
    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::None),
        static_cast<int>(state.handleFrame(begin, 10).errorCode));

    const StateResult result = state.pollTimeout(110);
    TEST_ASSERT_NOT_EQUAL(
        static_cast<int>(ErrorCode::None),
        static_cast<int>(result.errorCode));
    TEST_ASSERT_EQUAL(
        static_cast<int>(ErrorCode::Timeout),
        static_cast<int>(result.errorCode));
    TEST_ASSERT_EQUAL_UINT32(1, backend.abortCalls);
    TEST_ASSERT_FALSE(state.isActive());
}
}

void setUp()
{
}

void tearDown()
{
}

int main(int, char**)
{
    UNITY_BEGIN();
    RUN_TEST(testCrc32KnownVector);
    RUN_TEST(testBuildAndParseFrame);
    RUN_TEST(testRejectBadCrc);
    RUN_TEST(testBeginDataCommit);
    RUN_TEST(testWrongNodeIsIgnored);
    RUN_TEST(testOffsetMismatch);
    RUN_TEST(testInvalidSizeAndPayload);
    RUN_TEST(testHashMismatch);
    RUN_TEST(testTimeoutAborts);
    return UNITY_END();
}
