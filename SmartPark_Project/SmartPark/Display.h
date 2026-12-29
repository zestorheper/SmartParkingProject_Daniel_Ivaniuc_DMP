#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "Config.h"

class Display {

private:

    LiquidCrystal_I2C lcd;

    char previousRows[LCD_ROWS][LCD_COLUMNS + 1];

    void writeRow(uint8_t row, const char* text);

    void showMessage(const char* line1, const char* line2);

    bool adminMode = false;

char normalRows[LCD_ROWS][LCD_COLUMNS + 1] = {};

public:

    Display();

    void begin();

    void showAvailability(uint8_t freeSpaces);

    void showScanCard();

    void showAccessGranted();

    void showAccessDenied();

    void showParkingFull();

    void showVehicleCrossing();

    void showClosing();

    void showAuthenticationTimeout();

    void showObstruction();

    void showAlreadyInside();

void showSystemUnavailable();

void setAdminMode(bool enabled);

bool isAdminMode();

void showAdminMessage(
    const char* row1,
    const char* row2
);
};

#endif