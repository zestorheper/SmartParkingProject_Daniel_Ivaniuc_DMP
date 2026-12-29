#ifndef SMART_PARK_LINK_H
#define SMART_PARK_LINK_H

#include <Arduino.h>
#include <string.h>

// ======================================
// PARKING STATUS DATA
// ======================================

struct ParkingStatusMessage {

    uint32_t sequence;

    uint8_t occupiedMask;

    uint8_t activeSessions;

    uint8_t availableSpaces;
};

// ======================================
// SYSTEM HEALTH DATA
// ======================================

struct SystemHealthMessage {

    uint32_t sequence;

    uint8_t entranceState;

    uint8_t exitState;

    uint8_t healthMask;
};

// ======================================
// COMMUNICATION CLASS
// ======================================

class SmartParkLink {

private:

    Stream& port;

    static constexpr uint8_t BUFFER_SIZE = 64;

    char buffer[BUFFER_SIZE];

    uint8_t index = 0;

    bool discardMessage = false;

    // ======================================
    // READ AND VALIDATE NUMERIC FIELD
    // ======================================

    static bool readNumber(
        const char*& input,
        uint32_t& result,
        uint32_t maximum,
        char delimiter
    ) {

        result = 0;

        if (*input < '0' || *input > '9') {

            return false;
        }

        while (*input >= '0' && *input <= '9') {

            uint8_t digit = *input - '0';

            if (
                result > maximum / 10 ||
                (
                    result == maximum / 10 &&
                    digit > maximum % 10
                )
            ) {

                return false;
            }

            result = result * 10 + digit;

            input++;
        }

        if (*input != delimiter) {

            return false;
        }

        if (delimiter != '\0') {

            input++;
        }

        return true;
    }

public:

    // ======================================
    // CONSTRUCTOR
    // ======================================

    explicit SmartParkLink(Stream& serialPort)
        : port(serialPort) {

        buffer[0] = '\0';
    }

    // ======================================
    // RECEIVE MESSAGE - NON-BLOCKING
    // ======================================

    bool receive() {

        uint8_t processedBytes = 0;

        while (
            port.available() > 0 &&
            processedBytes < 32
        ) {

            char received = port.read();

            processedBytes++;

            if (received == '\r') {

                continue;
            }

            if (received == '\n') {

                bool valid =
                    !discardMessage &&
                    index > 0;

                buffer[index] = '\0';

                index = 0;

                discardMessage = false;

                if (valid) {

                    return true;
                }

                continue;
            }

            if (discardMessage) {

                continue;
            }

            if (
                received == '\0' ||
                index >= BUFFER_SIZE - 1
            ) {

                discardMessage = true;

                continue;
            }

            buffer[index++] = received;
        }

        return false;
    }

    // ======================================
    // SEND PARKING STATUS
    // ======================================

    void sendStatus(
        const ParkingStatusMessage& status
    ) {

        port.print(F("STATUS,"));

        port.print(status.sequence);

        port.print(',');

        port.print(status.occupiedMask);

        port.print(',');

        port.print(status.activeSessions);

        port.print(',');

        port.println(status.availableSpaces);
    }

    // ======================================
    // SEND SYSTEM HEALTH
    // ======================================

    void sendHealth(
        const SystemHealthMessage& health
    ) {

        port.print(F("HEALTH,"));

        port.print(health.sequence);

        port.print(',');

        port.print(health.entranceState);

        port.print(',');

        port.print(health.exitState);

        port.print(',');

        port.println(health.healthMask);
    }

    // ======================================
    // SEND ACKNOWLEDGEMENT
    // ======================================

    void sendAcknowledgement(
        uint32_t sequence
    ) {

        port.print(F("ACK,"));

        port.println(sequence);
    }

    // ======================================
    // PARSE PARKING STATUS
    // ======================================

    bool parseStatus(
        ParkingStatusMessage& status
    ) {

        if (strncmp(buffer, "STATUS,", 7) != 0) {

            return false;
        }

        const char* input = buffer + 7;

        uint32_t sequence;

        uint32_t mask;

        uint32_t sessions;

        uint32_t available;

        if (
            !readNumber(
                input,
                sequence,
                UINT32_MAX,
                ','
            ) ||

            !readNumber(
                input,
                mask,
                15,
                ','
            ) ||

            !readNumber(
                input,
                sessions,
                4,
                ','
            ) ||

            !readNumber(
                input,
                available,
                4,
                '\0'
            )
        ) {

            return false;
        }

        status.sequence = sequence;

        status.occupiedMask = mask;

        status.activeSessions = sessions;

        status.availableSpaces = available;

        return true;
    }

    // ======================================
    // PARSE SYSTEM HEALTH
    // ======================================

    bool parseHealth(
        SystemHealthMessage& health
    ) {

        if (strncmp(buffer, "HEALTH,", 7) != 0) {

            return false;
        }

        const char* input = buffer + 7;

        uint32_t sequence;

        uint32_t entranceState;

        uint32_t exitState;

        uint32_t healthMask;

        if (
            !readNumber(
                input,
                sequence,
                UINT32_MAX,
                ','
            ) ||

            !readNumber(
                input,
                entranceState,
                7,
                ','
            ) ||

            !readNumber(
                input,
                exitState,
                7,
                ','
            ) ||

            !readNumber(
                input,
                healthMask,
                255,
                '\0'
            )
        ) {

            return false;
        }

        health.sequence = sequence;

        health.entranceState = entranceState;

        health.exitState = exitState;

        health.healthMask = healthMask;

        return true;
    }

    // ======================================
    // PARSE ACKNOWLEDGEMENT
    // ======================================

    bool parseAcknowledgement(
        uint32_t& sequence
    ) {

        if (strncmp(buffer, "ACK,", 4) != 0) {

            return false;
        }

        const char* input = buffer + 4;

        return readNumber(
            input,
            sequence,
            UINT32_MAX,
            '\0'
        );
    }

    // ======================================
    // GET RAW MESSAGE
    // ======================================

    const char* getMessage() const {

        return buffer;
    }
};

#endif