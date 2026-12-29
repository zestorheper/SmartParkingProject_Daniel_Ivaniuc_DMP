#ifndef BREAK_BEAM_SENSOR_H
#define BREAK_BEAM_SENSOR_H

#include <Arduino.h>

class BreakBeamSensor {

private:
    uint8_t sensorPin;

public:
    BreakBeamSensor(uint8_t pin);

    void begin();

    bool isBroken();

    bool isClear();
};

#endif