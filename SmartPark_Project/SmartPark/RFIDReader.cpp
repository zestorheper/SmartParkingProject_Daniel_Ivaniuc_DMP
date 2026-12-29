#include "RFIDReader.h"

// ======================================
// HARDWARE SPI CONSTRUCTOR
// ======================================

RFIDReader::RFIDReader(
    uint8_t cs,
    uint8_t rst
)
    : csPin(cs),
      rstPin(rst),
      initialized(false),
      hardwareCS(cs),
      hardwareDriver(hardwareCS),
      softwareDriver(cs, 0, 0, 0),
      activeDriver(hardwareDriver),
      reader(activeDriver)
{
}

// ======================================
// SOFTWARE SPI CONSTRUCTOR
// ======================================

RFIDReader::RFIDReader(
    uint8_t cs,
    uint8_t rst,
    uint8_t sck,
    uint8_t mosi,
    uint8_t miso
)
    : csPin(cs),
      rstPin(rst),
      initialized(false),
      hardwareCS(cs),
      hardwareDriver(hardwareCS),
      softwareDriver(cs, sck, mosi, miso),
      activeDriver(softwareDriver),
      reader(activeDriver)
{
}

// ======================================
// INITIALIZATION
// ======================================

void RFIDReader::begin() {

    initialized = false;

    // Deselect reader

    digitalWrite(csPin, HIGH);

    pinMode(csPin, OUTPUT);

    // Hardware reset

    pinMode(rstPin, OUTPUT);

    digitalWrite(rstPin, LOW);

    delay(10);

    digitalWrite(rstPin, HIGH);

    delay(100);

    // Initialize selected communication driver

    if (!reader.PCD_Init()) {

        Serial.println(
            F("ERROR: RFID initialization failed")
        );

        return;
    }

    byte version = activeDriver.PCD_ReadRegister(
        MFRC522::PCD_Register::VersionReg
    );

    if (version == 0x00 || version == 0xFF) {

        Serial.println(
            F("ERROR: RFID communication failed")
        );

        return;
    }

    initialized = true;
}

// ======================================
// INITIALIZATION STATUS
// ======================================

bool RFIDReader::isReady() {

    return initialized;
}

// ======================================
// READ RFID CARD
// ======================================

bool RFIDReader::readCard(RFIDCard& card) {

    card.length = 0;

    if (!initialized) {
        return false;
    }

    // Check whether a card is present

    if (!reader.PICC_IsNewCardPresent()) {

        return false;
    }

    // Read the card UID

    if (!reader.PICC_ReadCardSerial()) {

        return false;
    }

    // Validate UID length

    if (
        reader.uid.size == 0 ||
        reader.uid.size > sizeof(card.uid)
    ) {

        reader.PICC_HaltA();

        reader.PCD_StopCrypto1();

        return false;
    }

    card.length = reader.uid.size;

    // Copy UID bytes

    for (uint8_t i = 0; i < card.length; i++) {

        card.uid[i] = reader.uid.uidByte[i];
    }

    // Finish card communication

    reader.PICC_HaltA();

    reader.PCD_StopCrypto1();

    return true;
}

// ======================================
// PRINT FIRMWARE VERSION
// ======================================

void RFIDReader::printVersion() {

    if (!initialized) {

        Serial.println(F("RFID reader unavailable"));

        return;
    }

    byte version = activeDriver.PCD_ReadRegister(
        MFRC522::PCD_Register::VersionReg
    );

    Serial.print(F("Firmware Version: 0x"));

    Serial.print(version, HEX);

    switch (version) {

        case 0x91:

            Serial.println(F(" = v1.0"));
            break;

        case 0x92:

            Serial.println(F(" = v2.0"));
            break;

        case 0x00:
        case 0xFF:

            Serial.println(F(" - Communication error"));
            break;

        default:

            Serial.println(F(" - Unknown version"));
            break;
    }
}