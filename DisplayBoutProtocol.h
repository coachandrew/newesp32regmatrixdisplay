#ifndef DISPLAY_BOUT_PROTOCOL_H
#define DISPLAY_BOUT_PROTOCOL_H

#include <stdint.h>

namespace DisplayBout {
constexpr uint16_t MESSAGE_MAGIC = 0x4442;
constexpr uint8_t PROTOCOL_VERSION = 1;
constexpr uint8_t NAME_LENGTH = 32;

struct __attribute__((packed)) Message {
  uint16_t magic;
  uint8_t version;
  uint8_t targetPisteId;
  uint32_t eventId;
  uint16_t flightNumber;
  uint32_t boutId;
  char stage[8];
  char leftName[NAME_LENGTH];
  char rightName[NAME_LENGTH];
};

inline bool isValid(const Message &message) {
  return message.magic == MESSAGE_MAGIC &&
         message.version == PROTOCOL_VERSION &&
         message.targetPisteId != 0;
}
}

#endif
