#include "BreakBeamSensor.h"
#include "Config.h"

BreakBeamSensor::BreakBeamSensor(uint8_t pin) {
    sensorPin = pin;
}

void BreakBeamSensor::begin() {
    pinMode(sensorPin, INPUT_PULLUP);
}

bool BreakBeamSensor::isBroken() {
    return digitalRead(sensorPin) == BEAM_BROKEN_STATE;
}

bool BreakBeamSensor::isClear() {
    return !isBroken();
}