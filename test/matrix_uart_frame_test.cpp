#include "../MatrixUartFrame.h"

static_assert(offsetof(MatrixNameMessage, pisteId) == 2, "piste ID offset changed");
static_assert(offsetof(MatrixNameMessage, left) == 6, "left name offset changed");
static_assert(offsetof(MatrixNameMessage, right) == 38, "right name offset changed");

constexpr uint8_t crcReference[] = {'1','2','3','4','5','6','7','8','9'};
static_assert(matrixUartCrc16(crcReference, sizeof(crcReference)) == 0x4B37,
              "UART CRC must match CRC-16/MODBUS");

constexpr bool checkFrame(uint8_t length, bool corrupt) {
    MatrixUartFrameParser parser;
    uint8_t payload[sizeof(MatrixNameMessage)] = {};
    payload[0] = 1;
    const uint16_t crc = matrixUartCrc16(payload, length);
    parser.feed(0xA5, 0);
    parser.feed(0x5A, 1);
    parser.feed(length, 2);
    for (uint8_t index = 0; index < length; ++index)
        parser.feed(payload[index], 3 + index);
    parser.feed(static_cast<uint8_t>(crc), 3 + length);
    const bool valid = parser.feed(static_cast<uint8_t>((crc >> 8) ^ (corrupt ? 1 : 0)), 4 + length);
    return valid && parser.length == length && parser.frame[0] == 1;
}

constexpr bool checkInterruptedFrame() {
    MatrixUartFrameParser parser;
    parser.feed(0xA5, 0);
    parser.feed(0x5A, 1);
    parser.feed(16, 2);
    parser.feed(0x42, 3);
    uint8_t payload[16] = {};
    const uint16_t crc = matrixUartCrc16(payload, sizeof(payload));
    parser.feed(0xA5, 1000);
    parser.feed(0x5A, 1001);
    parser.feed(16, 1002);
    for (uint8_t index = 0; index < sizeof(payload); ++index)
        parser.feed(payload[index], 1003 + index);
    parser.feed(static_cast<uint8_t>(crc), 1019);
    return parser.feed(static_cast<uint8_t>(crc >> 8), 1020);
}

constexpr bool checkBackToBackFrames() {
    MatrixUartFrameParser parser;
    uint8_t payload[sizeof(MatrixNameMessage)] = {};
    for (uint8_t message = 0; message < 2; ++message) {
        const uint8_t length = message == 0 ? sizeof(MatrixNameMessage) : 16;
        payload[0] = message + 1;
        const uint16_t crc = matrixUartCrc16(payload, length);
        parser.feed(0xA5, 0);
        parser.feed(0x5A, 0);
        parser.feed(length, 0);
        for (uint8_t index = 0; index < length; ++index)
            parser.feed(payload[index], 0);
        parser.feed(static_cast<uint8_t>(crc), 0);
        if (!parser.feed(static_cast<uint8_t>(crc >> 8), 0) ||
            parser.length != length || parser.frame[0] != message + 1)
            return false;
    }
    return true;
}

constexpr bool checkNamePayload() {
    MatrixUartFrameParser parser;
    uint8_t payload[sizeof(MatrixNameMessage)] = {};
    payload[0] = 1;
    payload[1] = 3;
    payload[2] = 6;
    payload[6] = 'L'; payload[7] = 'W';
    payload[38] = 'L'; payload[39] = 'H';
    const uint16_t crc = matrixUartCrc16(payload, sizeof(payload));
    parser.feed(0xA5, 0);
    parser.feed(0x5A, 0);
    parser.feed(sizeof(payload), 0);
    for (uint8_t index = 0; index < sizeof(payload); ++index)
        parser.feed(payload[index], 0);
    parser.feed(static_cast<uint8_t>(crc), 0);
    return parser.feed(static_cast<uint8_t>(crc >> 8), 0) &&
           parser.frame[0] == 1 && parser.frame[1] == 3 && parser.frame[2] == 6 &&
           parser.frame[6] == 'L' && parser.frame[7] == 'W' &&
           parser.frame[38] == 'L' && parser.frame[39] == 'H';
}

static_assert(checkFrame(16, false), "scoring frame must be accepted");
static_assert(checkFrame(sizeof(MatrixNameMessage), false), "name frame must be accepted");
static_assert(!checkFrame(16, true), "corrupt scoring frame must be rejected");
static_assert(!checkFrame(sizeof(MatrixNameMessage), true), "corrupt name frame must be rejected");
static_assert(checkInterruptedFrame(), "parser must recover after an interrupted frame");
static_assert(checkBackToBackFrames(), "name and scoring frames must remain distinct");
static_assert(checkNamePayload(), "name frame must preserve piste and left/right names");