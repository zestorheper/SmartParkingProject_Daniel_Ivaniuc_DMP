#ifndef RFID_READER_H
#define RFID_READER_H

#include <Arduino.h>
#include <SPI.h>

#include <MFRC522v2.h>
#include <MFRC522Driver.h>
#include <MFRC522DriverSPI.h>
#include <MFRC522DriverPinSimple.h>

#include "SoftwareRFIDDriver.h"

struct RFIDCard {

    uint8_t uid[10];

    uint8_t length;
};

class RFIDReader {

private:

    uint8_t csPin;
    uint8_t rstPin;

    bool initialized;

    // Hardware SPI components

    MFRC522DriverPinSimple hardwareCS;

    MFRC522DriverSPI hardwareDriver;

    // Software SPI component

    SoftwareRFIDDriver softwareDriver;

    // Selected communication driver

    MFRC522Driver& activeDriver;

    // RFID reader

    MFRC522 reader;

public:

    // Hardware SPI constructor

    RFIDReader(
        uint8_t cs,
        uint8_t rst
    );

    // Software SPI constructor

    RFIDReader(
        uint8_t cs,
        uint8_t rst,
        uint8_t sck,
        uint8_t mosi,
        uint8_t miso
    );

    void begin();

    bool isReady();

    bool readCard(RFIDCard& card);

    void printVersion();
};

#endif