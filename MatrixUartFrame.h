#ifndef MATRIX_UART_FRAME_H
#define MATRIX_UART_FRAME_H

#include <stddef.h>
#include <stdint.h>

struct __attribute__((packed)) MatrixNameMessage {
    uint8_t version;
    uint8_t present;
    uint32_t pisteId;
    char left[32];
    char right[32];
};
static_assert(sizeof(MatrixNameMessage) == 70, "Unexpected matrix name packet size");
constexpr uint8_t MATRIX_NAME_AUTO_EPEE_MODE_FLAG = 0x04;

constexpr uint16_t matrixUartCrc16(const uint8_t *data, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t index = 0; index < length; ++index) {
        crc ^= data[index];
        for (uint8_t bit = 0; bit < 8; ++bit)
            crc = (crc & 1) ? static_cast<uint16_t>((crc >> 1) ^ 0xA001)
                            : static_cast<uint16_t>(crc >> 1);
    }
    return crc;
}

class MatrixUartFrameParser {
public:
    constexpr MatrixUartFrameParser() : frame{}, length(0), index(0), crc(0), state(0), lastByteAt(0) {}

    constexpr bool feed(uint8_t byte, uint32_t now) {
        if (state != 0 && now - lastByteAt > 250) state = 0;
        lastByteAt = now;
        switch (state) {
        case 0:
            state = byte == 0xA5 ? 1 : 0;
            break;
        case 1:
            state = byte == 0x5A ? 2 : (byte == 0xA5 ? 1 : 0);
            break;
        case 2:
            length = byte;
            index = 0;
            state = length == 16 || length == sizeof(MatrixNameMessage) ? 3 : 0;
            break;
        case 3:
            frame[index++] = byte;
            if (index == length) state = 4;
            break;
        case 4:
            crc = byte;
            state = 5;
            break;
        case 5: {
            crc |= static_cast<uint16_t>(byte) << 8;
            const bool valid = crc == matrixUartCrc16(frame, length);
            state = 0;
            return valid;
        }
        }
        return false;
    }

    uint8_t frame[sizeof(MatrixNameMessage)];
    uint8_t length;

private:
    uint8_t index;
    uint16_t crc;
    uint8_t state;
    uint32_t lastByteAt;
};

#endif