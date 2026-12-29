#include "SessionStorage.h"

#include <string.h>
#include <stdio.h>
#include <avr/pgmspace.h>

// ======================================
// CSV HEADER STORED IN FLASH
// ======================================

static const char SESSION_HEADER[] PROGMEM =
    "Generation,UID1,Entry1,UID2,Entry2,"
    "UID3,Entry3,UID4,Entry4,CRC32\n";

// ======================================
// CONSTRUCTOR
// ======================================

SessionStorage::SessionStorage(
    SDStorage& sdStorage,
    const char* primaryFile,
    const char* backupFile
)
    : storage(sdStorage),
      primaryFilename(primaryFile),
      backupFilename(backupFile)
{
}

// ======================================
// CRC32 CHECKSUM
// ======================================

uint32_t SessionStorage::calculateCRC(
    const char* data
) {

    uint32_t crc = 0xFFFFFFFFUL;

    while (*data) {

        crc ^= (uint8_t)*data++;

        for (uint8_t i = 0; i < 8; i++) {

            if (crc & 1UL) {

                crc =
                    (crc >> 1) ^
                    0xEDB88320UL;

            } else {

                crc >>= 1;
            }
        }
    }

    return crc ^ 0xFFFFFFFFUL;
}

// ======================================
// PARSE UNSIGNED INTEGER
// ======================================

bool SessionStorage::parseNumber(
    const char* text,
    uint32_t& value
) {

    value = 0;

    if (text == nullptr || *text == '\0') {

        return false;
    }

    while (*text) {

        if (*text < '0' || *text > '9') {

            return false;
        }

        uint8_t digit = *text - '0';

        // Prevent integer overflow

        if (
            value >
            (UINT32_MAX - digit) / 10UL
        ) {

            return false;
        }

        value = value * 10UL + digit;

        text++;
    }

    return true;
}

// ======================================
// CONVERT HEX CHARACTER
// ======================================

int SessionStorage::hexValue(
    char character
) {

    if (character >= '0' && character <= '9') {

        return character - '0';
    }

    if (character >= 'A' && character <= 'F') {

        return character - 'A' + 10;
    }

    if (character >= 'a' && character <= 'f') {

        return character - 'a' + 10;
    }

    return -1;
}

// ======================================
// ENCODE RFID UID
// ======================================

bool SessionStorage::encodeUID(
    const ParkingSession& session,
    char* buffer
) {

    if (!session.active) {

        buffer[0] = '-';
        buffer[1] = '\0';

        return true;
    }

    if (
        session.uidLength == 0 ||
        session.uidLength > sizeof(session.uid)
    ) {

        return false;
    }

    for (
        uint8_t i = 0;
        i < session.uidLength;
        i++
    ) {

        uint8_t high = session.uid[i] >> 4;

        uint8_t low = session.uid[i] & 0x0F;

        buffer[i * 2] =
            high < 10 ?
            '0' + high :
            'A' + high - 10;

        buffer[i * 2 + 1] =
            low < 10 ?
            '0' + low :
            'A' + low - 10;
    }

    buffer[session.uidLength * 2] = '\0';

    return true;
}

// ======================================
// DECODE RFID UID
// ======================================

bool SessionStorage::decodeUID(
    const char* text,
    ParkingSession& session
) {

    if (text == nullptr) {

        return false;
    }

    memset(
        &session,
        0,
        sizeof(ParkingSession)
    );

    // Empty session slot

    if (text[0] == '-' && text[1] == '\0') {

        return true;
    }

    size_t length = strlen(text);

    if (
        length == 0 ||
        length > 20 ||
        length % 2 != 0
    ) {

        return false;
    }

    session.uidLength = length / 2;

    for (
        uint8_t i = 0;
        i < session.uidLength;
        i++
    ) {

        int high = hexValue(text[i * 2]);

        int low = hexValue(text[i * 2 + 1]);

        if (high < 0 || low < 0) {

            return false;
        }

        session.uid[i] =
            (uint8_t)((high << 4) | low);
    }

    session.active = true;

    return true;
}

// ======================================
// VALIDATE ALL SESSIONS
// ======================================

bool SessionStorage::validateSessions(
    const ParkingSession sessions[]
) {

    for (
        uint8_t i = 0;
        i < PARKING_CAPACITY;
        i++
    ) {

        if (!sessions[i].active) {

            continue;
        }

        if (
            sessions[i].uidLength == 0 ||
            sessions[i].uidLength >
                sizeof(sessions[i].uid)
        ) {

            return false;
        }

        // Supported RTC date range: 2000-2099

        if (
            sessions[i].entryTime < 946684800UL ||
            sessions[i].entryTime >= 4102444800UL
        ) {

            return false;
        }

        // Prevent duplicate active RFID cards

        for (uint8_t j = 0; j < i; j++) {

            if (
                sessions[j].active &&
                sessions[j].uidLength ==
                    sessions[i].uidLength
            ) {

                if (
                    memcmp(
                        sessions[j].uid,
                        sessions[i].uid,
                        sessions[i].uidLength
                    ) == 0
                ) {

                    return false;
                }
            }
        }
    }

    return true;
}

// ======================================
// EXTRACT NEXT CSV FIELD
// ======================================

char* SessionStorage::nextField(
    char*& cursor
) {

    if (cursor == nullptr) {

        return nullptr;
    }

    char* field = cursor;

    char* separator = strchr(cursor, ',');

    if (separator != nullptr) {

        *separator = '\0';

        cursor = separator + 1;

    } else {

        cursor = nullptr;
    }

    return field;
}

// ======================================
// FORMAT SESSION SNAPSHOT
// ======================================

bool SessionStorage::formatSnapshot(
    const ParkingSession sessions[],
    uint32_t generation,
    char* buffer,
    size_t bufferSize
) {

    if (!validateSessions(sessions)) {

        return false;
    }

    size_t headerLength =
        strlen_P(SESSION_HEADER);

    if (headerLength >= bufferSize) {

        return false;
    }

    strcpy_P(buffer, SESSION_HEADER);

    size_t position = headerLength;

    // Format generation number

    int written = snprintf_P(
        buffer + position,
        bufferSize - position,
        PSTR("%lu"),
        (unsigned long)generation
    );

    if (
        written < 0 ||
        (size_t)written >=
            bufferSize - position
    ) {

        return false;
    }

    position += written;

    // Format all four session slots

    for (
        uint8_t i = 0;
        i < PARKING_CAPACITY;
        i++
    ) {

        char uid[21];

        if (!encodeUID(sessions[i], uid)) {

            return false;
        }

        uint32_t entryTime =
            sessions[i].active ?
            sessions[i].entryTime : 0;

        written = snprintf_P(
            buffer + position,
            bufferSize - position,
            PSTR(",%s,%lu"),
            uid,
            (unsigned long)entryTime
        );

        if (
            written < 0 ||
            (size_t)written >=
                bufferSize - position
        ) {

            return false;
        }

        position += written;
    }

    // Calculate checksum over the data row

    uint32_t crc = calculateCRC(
        buffer + headerLength
    );

    written = snprintf_P(
        buffer + position,
        bufferSize - position,
        PSTR(",%08lX\n"),
        (unsigned long)crc
    );

    return written >= 0 &&
           (size_t)written <
               bufferSize - position;
}

// ======================================
// PARSE SESSION SNAPSHOT
// ======================================

bool SessionStorage::parseSnapshot(
    char* buffer,
    ParkingSession sessions[],
    uint32_t& generation
) {

    size_t headerLength =
        strlen_P(SESSION_HEADER);

    // Check CSV header

    if (
        strncmp_P(
            buffer,
            SESSION_HEADER,
            headerLength
        ) != 0
    ) {

        return false;
    }

    char* row = buffer + headerLength;

    size_t rowLength = strlen(row);

    // Require a complete newline-terminated row

    if (
        rowLength == 0 ||
        row[rowLength - 1] != '\n'
    ) {

        return false;
    }

    row[rowLength - 1] = '\0';

    // Locate stored checksum

    char* checksumSeparator =
        strrchr(row, ',');

    if (checksumSeparator == nullptr) {

        return false;
    }

    char* checksumText =
        checksumSeparator + 1;

    if (strlen(checksumText) != 8) {

        return false;
    }

    uint32_t storedCRC = 0;

    for (uint8_t i = 0; i < 8; i++) {

        int value = hexValue(
            checksumText[i]
        );

        if (value < 0) {

            return false;
        }

        storedCRC =
            (storedCRC << 4) |
            (uint32_t)value;
    }

    // Remove checksum from the data row

    *checksumSeparator = '\0';

    if (calculateCRC(row) != storedCRC) {

        Serial.println(
            F("WARNING: Snapshot checksum mismatch")
        );

        return false;
    }

    // Parse generation number

    char* cursor = row;

    if (
        !parseNumber(
            nextField(cursor),
            generation
        ) ||
        generation == 0
    ) {

        return false;
    }

    // Parse all session slots

    for (
        uint8_t i = 0;
        i < PARKING_CAPACITY;
        i++
    ) {

        char* uidText = nextField(cursor);

        char* timestampText = nextField(cursor);

        if (
            !decodeUID(
                uidText,
                sessions[i]
            )
        ) {

            return false;
        }

        uint32_t timestamp;

        if (
            !parseNumber(
                timestampText,
                timestamp
            )
        ) {

            return false;
        }

        if (!sessions[i].active && timestamp != 0) {

            return false;
        }

        sessions[i].entryTime = timestamp;
    }

    // Reject unexpected additional fields

    if (cursor != nullptr) {

        return false;
    }

    return validateSessions(sessions);
}

// ======================================
// READ INDIVIDUAL SNAPSHOT
// ======================================

SessionStorage::CopyStatus
SessionStorage::readCopy(
    const char* filename,
    ParkingSession sessions[],
    uint32_t& generation
) {

    generation = 0;

    if (!storage.isReady()) {

        return CopyStatus::INVALID;
    }

    if (!storage.fileExists(filename)) {

        return CopyStatus::MISSING;
    }

    char buffer[BUFFER_SIZE];

    if (
        !storage.readTextFile(
            filename,
            buffer,
            sizeof(buffer)
        )
    ) {

        return CopyStatus::INVALID;
    }

    if (
        !parseSnapshot(
            buffer,
            sessions,
            generation
        )
    ) {

        return CopyStatus::INVALID;
    }

    return CopyStatus::VALID;
}

// ======================================
// FIND NEWEST VALID SNAPSHOT
// ======================================

SessionLoadResult SessionStorage::readLatest(
    ParkingSession sessions[],
    uint32_t& generation,
    uint8_t& selectedCopy
) {
    recoveryWarning = false;

    ParkingSession backupSessions[
        PARKING_CAPACITY
    ] = {};

    uint32_t primaryGeneration = 0;

    uint32_t backupGeneration = 0;

    CopyStatus primaryStatus = readCopy(
        primaryFilename,
        sessions,
        primaryGeneration
    );

    CopyStatus backupStatus = readCopy(
        backupFilename,
        backupSessions,
        backupGeneration
    );

    generation = 0;

    selectedCopy = 255;

    // Reject ambiguous generation numbers

    if (
        primaryStatus == CopyStatus::VALID &&
        backupStatus == CopyStatus::VALID &&
        primaryGeneration == backupGeneration
    ) {

        return SessionLoadResult::ERROR;
    }

    // Select primary snapshot

if (
    primaryStatus == CopyStatus::VALID &&
    (
        backupStatus != CopyStatus::VALID ||
        primaryGeneration > backupGeneration
    )
) {

    if (backupStatus == CopyStatus::VALID) {

        recoveryWarning =
            primaryGeneration - backupGeneration != 1UL;

    } else {

        // Generation 1 with no backup is normal

        recoveryWarning = !(
            primaryGeneration == 1 &&
            backupStatus == CopyStatus::MISSING
        );
    }

    generation = primaryGeneration;

    selectedCopy = 0;

    return SessionLoadResult::LOADED;
}

    // Select backup snapshot

if (backupStatus == CopyStatus::VALID) {

    recoveryWarning =
        primaryStatus != CopyStatus::VALID ||
        backupGeneration - primaryGeneration != 1UL;

    memcpy(
        sessions,
        backupSessions,
        sizeof(backupSessions)
    );

    generation = backupGeneration;

    selectedCopy = 1;

    return SessionLoadResult::LOADED;
}

    // Neither snapshot has been created yet

    if (
        primaryStatus == CopyStatus::MISSING &&
        backupStatus == CopyStatus::MISSING
    ) {

        memset(
            sessions,
            0,
            sizeof(ParkingSession) *
                PARKING_CAPACITY
        );

        return SessionLoadResult::NO_FILES;
    }

    // Files exist but neither is valid

    return SessionLoadResult::ERROR;
}

// ======================================
// SAVE ACTIVE SESSIONS
// ======================================

bool SessionStorage::save(
    const ParkingSession sessions[]
) {

    if (
        !storage.isReady() ||
        !validateSessions(sessions)
    ) {

        return false;
    }

    ParkingSession previousSessions[
        PARKING_CAPACITY
    ] = {};

    uint32_t generation = 0;

    uint8_t selectedCopy = 255;

    SessionLoadResult result = readLatest(
        previousSessions,
        generation,
        selectedCopy
    );

    if (result == SessionLoadResult::ERROR) {

        Serial.println(
            F("ERROR: No valid session snapshot")
        );

        return false;
    }

    if (generation == UINT32_MAX) {

        return false;
    }

    generation++;

    // Write to the opposite snapshot file

    const char* targetFilename;

    if (selectedCopy == 0) {

        targetFilename = backupFilename;

    } else {

        targetFilename = primaryFilename;
    }

    char buffer[BUFFER_SIZE];

    if (
        !formatSnapshot(
            sessions,
            generation,
            buffer,
            sizeof(buffer)
        )
    ) {

        Serial.println(
            F("ERROR: Cannot format session snapshot")
        );

        return false;
    }

    // Write snapshot to MicroSD

    if (
        !storage.writeTextFile(
            targetFilename,
            buffer
        )
    ) {

        Serial.println(
            F("ERROR: Session snapshot write failed")
        );

        return false;
    }

    // Verify that the written file is readable

    char verificationBuffer[BUFFER_SIZE];

    if (
        !storage.readTextFile(
            targetFilename,
            verificationBuffer,
            sizeof(verificationBuffer)
        )
    ) {

        Serial.println(
            F("ERROR: Snapshot verification failed")
        );

        return false;
    }

    if (
        strcmp(
            buffer,
            verificationBuffer
        ) != 0
    ) {

        Serial.println(
            F("ERROR: Snapshot contents differ")
        );

        return false;
    }

    Serial.print(F("Session snapshot saved: "));

    Serial.println(targetFilename);

    Serial.print(F("Generation: "));

    Serial.println(generation);

    return true;
}

// ======================================
// LOAD ACTIVE SESSIONS
// ======================================

SessionLoadResult SessionStorage::load(
    ParkingSession sessions[]
) {

    uint32_t generation = 0;

    uint8_t selectedCopy = 255;

    SessionLoadResult result = readLatest(
        sessions,
        generation,
        selectedCopy
    );

    switch (result) {

        case SessionLoadResult::NO_FILES:

            Serial.println(
                F("No saved session snapshots")
            );

            break;

        case SessionLoadResult::LOADED:

            Serial.print(
                F("Session snapshot loaded: ")
            );

            Serial.println(
                selectedCopy == 0 ?
                primaryFilename :
                backupFilename
            );

            Serial.print(F("Generation: "));

            Serial.println(generation);

            break;

        case SessionLoadResult::ERROR:

            Serial.println(
                F("ERROR: Session recovery failed")
            );

            break;
    }
    if (
    result == SessionLoadResult::LOADED &&
    recoveryWarning
) {

    Serial.println(
        F("WARNING: Recovered snapshot requires administrator review")
    );
}
    return result;
}