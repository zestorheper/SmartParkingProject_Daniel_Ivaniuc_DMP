#include "SDStorage.h"
#include <string.h>

// ======================================
// CONSTRUCTOR
// ======================================

SDStorage::SDStorage() {

    initialized = false;
}

// ======================================
// INITIALIZATION
// ======================================

bool SDStorage::begin() {

    initialized = false;

    digitalWrite(SD_CS_PIN, HIGH);

    pinMode(SD_CS_PIN, OUTPUT);

    SdSpiConfig sdConfig(
        SD_CS_PIN,
        DEDICATED_SPI,
        SD_SCK_MHZ(0),
        &softSpi
    );

    Serial.println(
        F("Initializing SD card...")
    );

    // Initialize card communication

    if (!sd.cardBegin(sdConfig)) {

        Serial.println(
            F("ERROR: SD card communication failed")
        );

        sd.initErrorPrint(&Serial);

        return false;
    }

    // Initialize filesystem

    if (!sd.volumeBegin()) {

        Serial.println(
            F("ERROR: Filesystem initialization failed")
        );

        sd.initErrorPrint(&Serial);

        return false;
    }

    initialized = true;

    Serial.println(
        F("SD card initialized successfully")
    );

    Serial.print(F("Filesystem: FAT"));

    Serial.println(sd.fatType());

    return true;
}

// ======================================
// CHECK INITIALIZATION STATUS
// ======================================

bool SDStorage::isReady() {

    return initialized;
}

// ======================================
// APPEND LINE TO FILE
// ======================================

bool SDStorage::appendLine(
    const char* filename,
    const char* data
) {

    if (!initialized) {

        return false;
    }

    File32 file;

    if (!file.open(
        filename,
        O_WRONLY | O_CREAT | O_APPEND
    )) {

        Serial.print(
            F("ERROR: Cannot open file: ")
        );

        Serial.println(filename);

        return false;
    }

    size_t expected = strlen(data);

    size_t written = file.print(data);

    size_t newlineWritten = file.print("\r\n");

    bool closed = file.close();

    if (
        written != expected ||
        newlineWritten != 2 ||
        !closed
    ) {

        Serial.print(
            F("ERROR: Failed to write file: ")
        );

        Serial.println(filename);

        return false;
    }

    return true;
}

// ======================================
// READ FILE CONTENTS
// ======================================

bool SDStorage::readFile(
    const char* filename,
    Print& output
) {

    if (!initialized) {

        return false;
    }

    File32 file;

    if (!file.open(filename, O_RDONLY)) {

        Serial.print(
            F("ERROR: Cannot read file: ")
        );

        Serial.println(filename);

        return false;
    }

    uint8_t buffer[32];

    int bytesRead;

    bool success = true;

    while (
        (bytesRead = file.read(
            buffer,
            sizeof(buffer)
        )) > 0
    ) {

        if (
            output.write(buffer, bytesRead) !=
            (size_t)bytesRead
        ) {

            success = false;

            break;
        }
    }

    if (bytesRead < 0) {

        success = false;
    }

    bool closed = file.close();

    return success && closed;
}

// ======================================
// GET FILE SIZE
// ======================================

bool SDStorage::getFileSize(
    const char* filename,
    uint32_t& size
) {

    size = 0;

    if (!initialized) {

        return false;
    }

    File32 file;

    if (!file.open(filename, O_RDONLY)) {

        return false;
    }

    size = file.fileSize();

    return file.close();
}

// ======================================
// CHECK IF FILE EXISTS
// ======================================

bool SDStorage::fileExists(
    const char* filename
) {

    if (!initialized) {

        return false;
    }

    return sd.exists(filename);
}


// ======================================
// OVERWRITE TEXT FILE
// ======================================

bool SDStorage::writeTextFile(
    const char* filename,
    const char* data
) {

    if (!initialized || data == nullptr) {

        return false;
    }

    File32 file;

    if (!file.open(
        filename,
        O_WRONLY | O_CREAT | O_TRUNC
    )) {

        Serial.print(F("ERROR: Cannot write file: "));

        Serial.println(filename);

        return false;
    }

    size_t expected = strlen(data);

    size_t written = file.print(data);

    bool closed = file.close();

    if (written != expected || !closed) {

        Serial.print(F("ERROR: File write failed: "));

        Serial.println(filename);

        return false;
    }

    return true;
}

// ======================================
// READ SMALL TEXT FILE
// ======================================

bool SDStorage::readTextFile(
    const char* filename,
    char* buffer,
    size_t bufferSize
) {

    if (
        !initialized ||
        buffer == nullptr ||
        bufferSize == 0
    ) {

        return false;
    }

    buffer[0] = '\0';

    File32 file;

    if (!file.open(filename, O_RDONLY)) {

        return false;
    }

    uint32_t size = file.fileSize();

    // Reserve one byte for the null terminator

    if (size >= bufferSize || size > 32767UL) {

        file.close();

        Serial.println(F("ERROR: File too large"));

        return false;
    }

    int bytesRead = 0;

    if (size > 0) {

        bytesRead = file.read(
            buffer,
            (size_t)size
        );
    }

    bool closed = file.close();

    if (
        bytesRead < 0 ||
        (uint32_t)bytesRead != size ||
        !closed
    ) {

        buffer[0] = '\0';

        return false;
    }

    // Reject unexpected null bytes inside text files

    if (memchr(buffer, '\0', size) != nullptr) {

        buffer[0] = '\0';

        return false;
    }

    buffer[size] = '\0';

    return true;
}