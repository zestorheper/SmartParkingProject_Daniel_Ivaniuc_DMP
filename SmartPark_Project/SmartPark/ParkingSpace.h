#ifndef PARKING_SPACE_H
#define PARKING_SPACE_H

#include <Arduino.h>

class ParkingSpace {

private:
    uint8_t sensorPin;
    uint8_t spaceID;

    uint8_t greenLedPin;
    uint8_t redLedPin;

    bool occupied;

public:
    ParkingSpace(
        uint8_t id,
        uint8_t pin,
        uint8_t green,
        uint8_t red
    );

    void begin();

    void update();

    bool isOccupied();

    bool isFree();

    uint8_t getID();
};

#endif