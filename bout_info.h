#ifndef BOUT_INFO_H
#define BOUT_INFO_H

#include <Arduino.h>

struct Bout {
    uint8_t boutNumber;
    char fencerLeft[32];
    char fencerRight[32];
};

// Declare TOTAL_BOUTS as extern so the .ino file can define it using sizeof()
extern const size_t TOTAL_BOUTS;

// Shared active bout pointers (ensure volatile matches .ino)
extern size_t currentBoutIndex;
extern volatile bool dataChanged;

#endif