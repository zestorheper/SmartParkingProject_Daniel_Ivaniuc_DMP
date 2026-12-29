#ifndef EVENT_LOGGER_H
#define EVENT_LOGGER_H

#include <Arduino.h>

#include "Config.h"
#include "SDStorage.h"
#include "RealTimeClock.h"
#include "RFIDReader.h"

class EventLogger {

private:

    SDStorage& storage;

    RealTimeClock& realTimeClock;

    const char* eventsFilename;

    const char* historyFilename;

    bool initialized;

    bool ensureHeader(
        const char* filename,
        const char* header
    );

    bool formatTimestamp(
        uint32_t timestamp,
        char* buffer,
        size_t bufferSize
    );

    bool formatUID(
        const RFIDCard* card,
        char* buffer
    );

    bool formatFee(
        uint32_t fee,
        char* buffer,
        size_t bufferSize
    );

    bool isValidField(
        const char* field,
        size_t maxLength
    );

    bool writeEvent(
        const char* timestamp,
        const char* event,
        const RFIDCard* card,
        const char* duration,
        const char* fee,
        const char* details
    );

public:

    EventLogger(
        SDStorage& sdStorage,
        RealTimeClock& clock,
        const char* eventsFile = SD_EVENTS_FILE,
        const char* historyFile = SD_HISTORY_FILE
    );

    bool begin();

    bool isReady();

    bool logEvent(
        const char* event,
        const RFIDCard* card = nullptr,
        const char* details = ""
    );

    bool logEntry(
        const RFIDCard& card,
        uint32_t entryTime
    );

    bool logExit(
        const RFIDCard& card,
        uint32_t exitTime,
        uint32_t duration,
        uint32_t fee
    );

    bool logEventAt(
    uint32_t timestamp,
    const char* event,
    const RFIDCard* card = nullptr,
    const char* details = ""
    );
};

#endif