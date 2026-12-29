#ifndef SOFTWARE_RFID_DRIVER_H
#define SOFTWARE_RFID_DRIVER_H

#include <Arduino.h>
#include <MFRC522Driver.h>

class SoftwareRFIDDriver : public MFRC522Driver {

private:

    uint8_t csPin;
    uint8_t sckPin;
    uint8_t mosiPin;
    uint8_t misoPin;

    byte transfer(byte data) {

        byte received = 0;

        for (int i = 7; i >= 0; i--) {

            digitalWrite(
                mosiPin,
                (data >> i) & 1
            );

            delayMicroseconds(2);

            digitalWrite(sckPin, HIGH);

            delayMicroseconds(2);

            received = (received << 1) |
                       digitalRead(misoPin);

            digitalWrite(sckPin, LOW);
        }

        return received;
    }

public:

    SoftwareRFIDDriver(
        uint8_t cs,
        uint8_t sck,
        uint8_t mosi,
        uint8_t miso
    ) {

        csPin = cs;
        sckPin = sck;
        mosiPin = mosi;
        misoPin = miso;
    }

    bool init() override {

        digitalWrite(csPin, HIGH);

        pinMode(csPin, OUTPUT);
        pinMode(sckPin, OUTPUT);
        pinMode(mosiPin, OUTPUT);
        pinMode(misoPin, INPUT);

        digitalWrite(sckPin, LOW);
        digitalWrite(mosiPin, LOW);

        return true;
    }

    // Write one byte

    void PCD_WriteRegister(
        const PCD_Register reg,
        const byte value
    ) override {

        digitalWrite(csPin, LOW);

        transfer((byte)reg << 1);

        transfer(value);

        digitalWrite(csPin, HIGH);
    }

    // Write multiple bytes

    void PCD_WriteRegister(
        const PCD_Register reg,
        const byte count,
        byte* const values
    ) override {

        digitalWrite(csPin, LOW);

        transfer((byte)reg << 1);

        for (byte i = 0; i < count; i++) {

            transfer(values[i]);
        }

        digitalWrite(csPin, HIGH);
    }

    // Read one byte

    byte PCD_ReadRegister(
        const PCD_Register reg
    ) override {

        digitalWrite(csPin, LOW);

        transfer(0x80 | ((byte)reg << 1));

        byte result = transfer(0x00);

        digitalWrite(csPin, HIGH);

        return result;
    }

    // Read multiple bytes

    void PCD_ReadRegister(
        const PCD_Register reg,
        const byte count,
        byte* const values,
        const byte rxAlign = 0
    ) override {

        if (count == 0) {
            return;
        }

        byte address = 0x80 | ((byte)reg << 1);

        digitalWrite(csPin, LOW);

        transfer(address);

        for (byte i = 0; i < count; i++) {

            byte nextAddress = 0x00;

            if (i < count - 1) {

                nextAddress = address;
            }

            byte received = transfer(nextAddress);

            if (i == 0 && rxAlign > 0) {

                byte mask = (byte)(0xFF << rxAlign);

                values[i] =
                    (values[i] & ~mask) |
                    (received & mask);

            } else {

                values[i] = received;
            }
        }

        digitalWrite(csPin, HIGH);
    }
};

#endif