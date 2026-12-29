#ifndef PARKING_SESSION_H
#define PARKING_SESSION_H

#include <Arduino.h>

struct ParkingSession {

    bool active;

    uint8_t uid[10];

    uint8_t uidLength;

    uint32_t entryTime;
};

#endif