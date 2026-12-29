#ifndef PARKING_LOT_H
#define PARKING_LOT_H

#include <Arduino.h>
#include "Config.h"
#include "ParkingSpace.h"

class ParkingLot {

private:

    ParkingSpace spaces[PARKING_CAPACITY];

public:

    ParkingLot();

    void begin();

    void update();

    uint8_t getOccupiedSpaces();

    uint8_t getFreeSpaces();

    bool hasFreeSpace();

    bool isFull();

    ParkingSpace& getSpace(uint8_t index);
};

#endif