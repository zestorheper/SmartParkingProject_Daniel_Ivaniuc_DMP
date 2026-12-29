#include "EventLogger.h"

#include <stdio.h>
#include <string.h>

// ======================================
// CONSTRUCTOR
// ======================================

EventLogger::EventLogger(
    SDStorage& sdStorage,
    RealTimeClock& clock,
    const char* eventsFile,
    const char* historyFile
)
    : storage(sdStorage),
      realTimeClock(clock),
      eventsFilename(eventsFile),
      historyFilename(historyFile)
{
    initialized = false;
}

// ======================================
// INITIALIZATION
// ======================================

bool EventLogger::begin() {

    initialized = false;

    if (!storage.isReady()) {

        Serial.println(
            F("ERROR: EventLogger - SD unavailable")
        );

        return false;
    }

    if (!ensureHeader(
        eventsFilename,
        "Date,Time,Event,RFID,"
        "DurationSeconds,FeeRON,Details"
    )) {

        return false;
    }

    if (!ensureHeader(
        historyFilename,
        "EntryDate,EntryTime,ExitDate,"
        "ExitTime,RFID,DurationSeconds,FeeRON"
    )) {

        return false;
    }

    initialized = true;

    Serial.println(
        F("EventLogger initialized successfully")
    );

    return true;
}

// ======================================
// CHECK STATUS
// ======================================

bool EventLogger::isReady() {

    return initialized && storage.isReady();
}

// ======================================
// CREATE CSV HEADER IF NECESSARY
// ======================================

bool EventLogger::ensureHeader(
    const char* filename,
    const char* header
) {

    if (storage.fileExists(filename)) {

        uint32_t size = 0;

        if (!storage.getFileSize(
            filename,
            size
        )) {

            return false;
        }

        if (size > 0) {

            return true;
        }
    }

    return storage.appendLine(
        filename,
        header
    );
}

// ======================================
// FORMAT TIMESTAMP
// ======================================

bool EventLogger::formatTimestamp(
    uint32_t timestamp,
    char* buffer,
    size_t bufferSize
) {

    DateTime dateTime(timestamp);

    int written = snprintf(
        buffer,
        bufferSize,
        "%04u-%02u-%02u,%02u:%02u:%02u",

        (unsigned int)dateTime.year(),
        (unsigned int)dateTime.month(),
        (unsigned int)dateTime.day(),

        (unsigned int)dateTime.hour(),
        (unsigned int)dateTime.minute(),
        (unsigned int)dateTime.second()
    );

    return written == 19 &&
           (size_t)written < bufferSize;
}

// ======================================
// FORMAT RFID UID
// ======================================

bool EventLogger::formatUID(
    const RFIDCard* card,
    char* buffer
) {

    buffer[0] = '\0';

    // Some events do not involve an RFID card

    if (card == nullptr) {

        return true;
    }

    if (
        card->length == 0 ||
        card->length > sizeof(card->uid)
    ) {

        return false;
    }

    const char hex[] = "0123456789ABCDEF";

    for (
        uint8_t i = 0;
        i < card->length;
        i++
    ) {

        buffer[i * 2] =
            hex[card->uid[i] >> 4];

        buffer[i * 2 + 1] =
            hex[card->uid[i] & 0x0F];
    }

    buffer[card->length * 2] = '\0';

    return true;
}

// ======================================
// FORMAT PARKING FEE
// ======================================

bool EventLogger::formatFee(
    uint32_t fee,
    char* buffer,
    size_t bufferSize
) {

    int written = snprintf(
        buffer,
        bufferSize,
        "%lu.%02lu",

        (unsigned long)(fee / 100),

        (unsigned long)(fee % 100)
    );

    return written >= 0 &&
           (size_t)written < bufferSize;
}

// ======================================
// VALIDATE CSV FIELD
// ======================================

bool EventLogger::isValidField(
    const char* field,
    size_t maxLength
) {

    if (field == nullptr) {

        return false;
    }

    if (strlen(field) > maxLength) {

        return false;
    }

    // Prevent characters that would break
    // our simple CSV structure

    while (*field) {

        if (
            *field == ',' ||
            *field == '"' ||
            *field == '\r' ||
            *field == '\n'
        ) {

            return false;
        }

        field++;
    }

    return true;
}

// ======================================
// WRITE GENERAL EVENT
// ======================================

bool EventLogger::writeEvent(
    const char* timestamp,
    const char* event,
    const RFIDCard* card,
    const char* duration,
    const char* fee,
    const char* details
) {

    if (!isReady()) {

        return false;
    }

    if (
        !isValidField(event, 24) ||
        !isValidField(details, 40)
    ) {

        return false;
    }

    char uid[21];

    if (!formatUID(card, uid)) {

        return false;
    }

    char line[160];

    int written = snprintf(
        line,
        sizeof(line),

        "%s,%s,%s,%s,%s,%s",

        timestamp,
        event,
        uid,
        duration,
        fee,
        details
    );

    if (
        written < 0 ||
        (size_t)written >= sizeof(line)
    ) {

        return false;
    }

    if (!storage.appendLine(
        eventsFilename,
        line
    )) {

        Serial.println(
            F("ERROR: Event logging failed")
        );

        return false;
    }

    Serial.print(F("EVENT LOGGED: "));

    Serial.println(event);

    return true;
}

// ======================================
// LOG GENERAL SYSTEM EVENT
// ======================================

bool EventLogger::logEvent(
    const char* event,
    const RFIDCard* card,
    const char* details
) {

    char timestamp[20] = ",";

    // Leave date and time empty if
    // the RTC is unavailable

    if (realTimeClock.isReady()) {

        if (!formatTimestamp(
            realTimeClock.getTimestamp(),
            timestamp,
            sizeof(timestamp)
        )) {

            return false;
        }
    }

    return writeEvent(
        timestamp,
        event,
        card,
        "",
        "",
        details
    );
}

// ======================================
// LOG VEHICLE ENTRY
// ======================================

bool EventLogger::logEntry(
    const RFIDCard& card,
    uint32_t entryTime
) {

    char timestamp[20];

    if (!formatTimestamp(
        entryTime,
        timestamp,
        sizeof(timestamp)
    )) {

        return false;
    }

    return writeEvent(
        timestamp,
        "ENTRY",
        &card,
        "",
        "",
        ""
    );
}

// ======================================
// LOG VEHICLE EXIT
// ======================================

bool EventLogger::logExit(
    const RFIDCard& card,
    uint32_t exitTime,
    uint32_t duration,
    uint32_t fee
) {

    if (!isReady()) {

        return false;
    }

    if (exitTime < duration) {

        return false;
    }

    uint32_t entryTime =
        exitTime - duration;

    char entryTimestamp[20];

    char exitTimestamp[20];

    char uid[21];

    char durationText[12];

    char feeText[16];

    if (!formatTimestamp(
        entryTime,
        entryTimestamp,
        sizeof(entryTimestamp)
    )) {

        return false;
    }

    if (!formatTimestamp(
        exitTime,
        exitTimestamp,
        sizeof(exitTimestamp)
    )) {

        return false;
    }

    if (!formatUID(&card, uid)) {

        return false;
    }

    snprintf(
        durationText,
        sizeof(durationText),
        "%lu",
        (unsigned long)duration
    );

    if (!formatFee(
        fee,
        feeText,
        sizeof(feeText)
    )) {

        return false;
    }

    // Record the exit in EVENTS.CSV

    bool eventSaved = writeEvent(
        exitTimestamp,
        "EXIT",
        &card,
        durationText,
        feeText,
        "PAYMENT_SIMULATED"
    );

    // Record the complete transaction
    // in HISTORY.CSV

    char line[120];

    int written = snprintf(
        line,
        sizeof(line),

        "%s,%s,%s,%s,%s",

        entryTimestamp,
        exitTimestamp,
        uid,
        durationText,
        feeText
    );

    if (
        written < 0 ||
        (size_t)written >= sizeof(line)
    ) {

        return false;
    }

    bool historySaved = storage.appendLine(
        historyFilename,
        line
    );

    if (historySaved) {

        Serial.println(
            F("Parking history saved")
        );

    } else {

        Serial.println(
            F("ERROR: History logging failed")
        );
    }

    return eventSaved && historySaved;
}


// ======================================
// LOG EVENT WITH EXPLICIT TIMESTAMP
// ======================================

bool EventLogger::logEventAt(
    uint32_t timestamp,
    const char* event,
    const RFIDCard* card,
    const char* details
) {

    char timestampText[20] = ",";

    // Timestamp 0 indicates an unavailable RTC

    if (timestamp != 0) {

        if (!formatTimestamp(
            timestamp,
            timestampText,
            sizeof(timestampText)
        )) {

            return false;
        }
    }

    return writeEvent(
        timestampText,
        event,
        card,
        "",
        "",
        details
    );
}

