#include "ParkingSpace.h"
#include "Config.h"

ParkingSpace::ParkingSpace(
    uint8_t id,
    uint8_t pin,
    uint8_t green,
    uint8_t red
) {
    spaceID = id;
    sensorPin = pin;

    greenLedPin = green;
    redLedPin = red;

    occupied = false;
}

void ParkingSpace::begin() {

    pinMode(sensorPin, INPUT);

    pinMode(greenLedPin, OUTPUT);
    pinMode(redLedPin, OUTPUT);

    update();
}

void ParkingSpace::update() {

    occupied = digitalRead(sensorPin) == PARKING_OCCUPIED_STATE;

    if (occupied) {
        digitalWrite(greenLedPin, LOW);
        digitalWrite(redLedPin, HIGH);
    } else {
        digitalWrite(greenLedPin, HIGH);
        digitalWrite(redLedPin, LOW);
    }
}

bool ParkingSpace::isOccupied() {
    return occupied;
}

bool ParkingSpace::isFree() {
    return !occupied;
}

uint8_t ParkingSpace::getID() {
    return spaceID;
}