#ifndef SESSION_STORAGE_H
#define SESSION_STORAGE_H

#include <Arduino.h>

#include "Config.h"
#include "SDStorage.h"
#include "ParkingSession.h"

enum class SessionLoadResult {

    NO_FILES,
    LOADED,
    ERROR
};

class SessionStorage {

private:

    enum class CopyStatus {

        MISSING,
        VALID,
        INVALID
    };

    static constexpr size_t BUFFER_SIZE = 256;

    SDStorage& storage;

    const char* primaryFilename;

    const char* backupFilename;

    uint32_t calculateCRC(
        const char* data
    );

    bool parseNumber(
        const char* text,
        uint32_t& value
    );

    int hexValue(char character);

    bool encodeUID(
        const ParkingSession& session,
        char* buffer
    );

    bool decodeUID(
        const char* text,
        ParkingSession& session
    );

    bool validateSessions(
        const ParkingSession sessions[]
    );

    char* nextField(char*& cursor);

    bool formatSnapshot(
        const ParkingSession sessions[],
        uint32_t generation,
        char* buffer,
        size_t bufferSize
    );

    bool parseSnapshot(
        char* buffer,
        ParkingSession sessions[],
        uint32_t& generation
    );

    CopyStatus readCopy(
        const char* filename,
        ParkingSession sessions[],
        uint32_t& generation
    );

    SessionLoadResult readLatest(
        ParkingSession sessions[],
        uint32_t& generation,
        uint8_t& selectedCopy
    );

    bool recoveryWarning = false;

public:

    SessionStorage(
        SDStorage& sdStorage,
        const char* primaryFile = SD_SESSIONS_FILE,
        const char* backupFile = SD_SESSIONS_BACKUP_FILE
    );

    bool save(
        const ParkingSession sessions[]
    );

    SessionLoadResult load(
        ParkingSession sessions[]
    );

    bool needsReview() const {

    return recoveryWarning;
}
};

#endif