#ifndef SD_STORAGE_H
#define SD_STORAGE_H

#include <Arduino.h>
#include <SdFat.h>
#include "Config.h"

class SDStorage {

private:

    SoftSpiDriver<
        SD_MISO_PIN,
        SD_MOSI_PIN,
        SD_SCK_PIN
    > softSpi;

    SdFat32 sd;

    bool initialized;

public:

    SDStorage();

    bool begin();

    bool isReady();

    bool appendLine(
        const char* filename,
        const char* data
    );

    bool readFile(
        const char* filename,
        Print& output
    );

    bool getFileSize(
        const char* filename,
        uint32_t& size
    );

    bool fileExists(
        const char* filename
    );

    bool writeTextFile(
    const char* filename,
    const char* data
    );

    bool readTextFile(
    const char* filename,
    char* buffer,
    size_t bufferSize
    );
};

#endif