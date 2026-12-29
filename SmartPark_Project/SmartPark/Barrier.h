#ifndef BARRIER_H
#define BARRIER_H

#include <Arduino.h>
#include <Servo.h>

class Barrier {

private:

    Servo servo;

    uint8_t servoPin;

    uint8_t closedAngle;
    uint8_t openAngle;

    bool opened;

public:

    Barrier(
        uint8_t pin,
        uint8_t closedAngle,
        uint8_t openAngle
    );

    void begin(bool initiallyOpen = false);

    void open();

    void close();

    bool isOpen();
};

#endif