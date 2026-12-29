#include "Display.h"
#include <Wire.h>
#include <string.h>
#include <stdio.h>
#include <string.h>

Display::Display()
    : lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS)
{
}

void Display::begin() {

    Wire.begin();

    lcd.init();

    lcd.backlight();

    lcd.clear();

    for (uint8_t i = 0; i < LCD_ROWS; i++) {
        previousRows[i][0] = '\0';
    }
}

void Display::writeRow(uint8_t row, const char* text) {

    char buffer[LCD_COLUMNS + 1];

    // Fill the entire row with spaces

    memset(buffer, ' ', LCD_COLUMNS);

    buffer[LCD_COLUMNS] = '\0';

    // Limit the text to the LCD width

    size_t length = strlen(text);

    if (length > LCD_COLUMNS) {
        length = LCD_COLUMNS;
    }

    memcpy(buffer, text, length);

    // Update only if the content changed

    if (strcmp(previousRows[row], buffer) != 0) {

        lcd.setCursor(0, row);

        lcd.print(buffer);

        strcpy(previousRows[row], buffer);
    }
}

void Display::showMessage(
    const char* row1,
    const char* row2
) {

    // Save the latest normal display message

    strncpy(
        normalRows[0],
        row1,
        LCD_COLUMNS
    );

    normalRows[0][LCD_COLUMNS] = '\0';

    strncpy(
        normalRows[1],
        row2,
        LCD_COLUMNS
    );

    normalRows[1][LCD_COLUMNS] = '\0';

    // Do not overwrite the administrator screen

    if (adminMode) {

        return;
    }

    writeRow(0, normalRows[0]);

    writeRow(1, normalRows[1]);
}

void Display::showAvailability(uint8_t freeSpaces) {

    char buffer[LCD_COLUMNS + 1];

    snprintf(
        buffer,
        sizeof(buffer),
        "Free spaces: %u/%u",
        (unsigned int)freeSpaces,
        (unsigned int)PARKING_CAPACITY
    );

    showMessage("SMARTPARK", buffer);
}

void Display::showScanCard() {

    showMessage(
        "Welcome!",
        "Scan RFID card"
    );
}

void Display::showAccessGranted() {

    showMessage(
        "Access granted",
        "Please enter"
    );
}

void Display::showAccessDenied() {

    showMessage(
        "Access denied",
        "Invalid card"
    );
}

void Display::showParkingFull() {

    showMessage(
        "PARKING FULL",
        "Please wait"
    );
}

void Display::showVehicleCrossing() {

    showMessage(
        "Please proceed",
        "Drive carefully"
    );
}

void Display::showClosing() {

    showMessage(
        "Please wait",
        "Keep path clear"
    );
}

void Display::showAuthenticationTimeout() {

    showMessage(
        "Time expired",
        "Please try again"
    );
}

void Display::showObstruction() {

    showMessage(
        "Path obstructed",
        "Please wait"
    );
}

void Display::showAlreadyInside() {

    showMessage(
        "Access denied",
        "Already inside"
    );
}

void Display::showSystemUnavailable() {

    showMessage(
        "System error",
        "Contact admin"
    );
}


void Display::setAdminMode(bool enabled) {

    if (adminMode == enabled) {

        return;
    }

    adminMode = enabled;

    // Restore the latest normal message
    // when administrator mode ends

    if (!adminMode) {

        writeRow(0, normalRows[0]);

        writeRow(1, normalRows[1]);
    }
}

bool Display::isAdminMode() {

    return adminMode;
}

void Display::showAdminMessage(
    const char* row1,
    const char* row2
) {

    if (!adminMode) {

        return;
    }

    writeRow(0, row1);

    writeRow(1, row2);
}