#ifndef ADMIN_KEYPAD_H
#define ADMIN_KEYPAD_H

#include <Arduino.h>
#include <Keypad.h>

// Prevent conflict with gate state machines
#ifdef CLOSED
#undef CLOSED
#endif

#include "Config.h"

class AdminKeypad {

private:

    char keys[KEYPAD_ROWS][KEYPAD_COLUMNS];

    byte rowPins[KEYPAD_ROWS];

    byte columnPins[KEYPAD_COLUMNS];

    Keypad keypad;

public:

    AdminKeypad();

    char getKey();
};

#endif