#include "ParkingLot.h"

ParkingLot::ParkingLot()
    : spaces {
        ParkingSpace(
            1,
            PARKING_IR_PINS[0],
            PARKING_GREEN_LED_PINS[0],
            PARKING_RED_LED_PINS[0]
        ),

        ParkingSpace(
            2,
            PARKING_IR_PINS[1],
            PARKING_GREEN_LED_PINS[1],
            PARKING_RED_LED_PINS[1]
        ),

        ParkingSpace(
            3,
            PARKING_IR_PINS[2],
            PARKING_GREEN_LED_PINS[2],
            PARKING_RED_LED_PINS[2]
        ),

        ParkingSpace(
            4,
            PARKING_IR_PINS[3],
            PARKING_GREEN_LED_PINS[3],
            PARKING_RED_LED_PINS[3]
        )
    }
{
}

void ParkingLot::begin() {

    for (uint8_t i = 0; i < PARKING_CAPACITY; i++) {
        spaces[i].begin();
    }
}

void ParkingLot::update() {

    for (uint8_t i = 0; i < PARKING_CAPACITY; i++) {
        spaces[i].update();
    }
}

uint8_t ParkingLot::getOccupiedSpaces() {

    uint8_t occupiedCount = 0;

    for (uint8_t i = 0; i < PARKING_CAPACITY; i++) {

        if (spaces[i].isOccupied()) {
            occupiedCount++;
        }
    }

    return occupiedCount;
}

uint8_t ParkingLot::getFreeSpaces() {

    return PARKING_CAPACITY - getOccupiedSpaces();
}

bool ParkingLot::hasFreeSpace() {

    return getFreeSpaces() > 0;
}

bool ParkingLot::isFull() {

    return getFreeSpaces() == 0;
}

ParkingSpace& ParkingLot::getSpace(uint8_t index) {

    return spaces[index];
}