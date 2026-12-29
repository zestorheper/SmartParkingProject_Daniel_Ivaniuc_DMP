#include "Barrier.h"

// ======================================
// CONSTRUCTOR
// ======================================

Barrier::Barrier(
    uint8_t pin,
    uint8_t closedAngle,
    uint8_t openAngle
)
    : servoPin(pin),
      closedAngle(closedAngle),
      openAngle(openAngle),
      opened(false) {
}

// ======================================
// INITIALIZATION
// ======================================

void Barrier::begin(bool initiallyOpen) {

    if (initiallyOpen) {

        open();

    } else {

        close();
    }

    servo.attach(servoPin);
}

// ======================================
// OPEN BARRIER
// ======================================

void Barrier::open() {

    servo.write(openAngle);

    opened = true;
}

// ======================================
// CLOSE BARRIER
// ======================================

void Barrier::close() {

    servo.write(closedAngle);

    opened = false;
}

// ======================================
// BARRIER STATUS
// ======================================

bool Barrier::isOpen() {

    return opened;
}