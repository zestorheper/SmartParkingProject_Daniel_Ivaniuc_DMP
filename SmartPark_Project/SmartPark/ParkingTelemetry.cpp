#include "ParkingTelemetry.h"

// ======================================
// CONSTRUCTOR
// ======================================

ParkingTelemetry::ParkingTelemetry(
    Stream& serialPort
)
    : link(serialPort),
      status{},
      health{},
      lastTransmission(0),
      lastAcknowledgement(0),
      communicationOnline(false),
      waitingForAcknowledgement(false) {
}

// ======================================
// INITIALIZATION
// ======================================

void ParkingTelemetry::begin() {

    lastTransmission = millis();

    lastAcknowledgement = millis();

    communicationOnline = false;

    waitingForAcknowledgement = false;

    Serial.println(
        F("Parking telemetry initialized")
    );

    Serial.println(
        F("Waiting for ESP32 connection...")
    );
}

// ======================================
// UPDATE
// ======================================

void ParkingTelemetry::update(
    uint8_t occupiedMask,
    uint8_t activeSessions,
    uint8_t availableSpaces,
    uint8_t entranceState,
    uint8_t exitState,
    uint8_t healthMask
) {

    unsigned long currentTime = millis();

    // ======================================
    // RECEIVE ACKNOWLEDGEMENTS
    // ======================================

    if (link.receive()) {

        uint32_t receivedSequence;

        if (
            link.parseAcknowledgement(
                receivedSequence
            )
        ) {

            if (
                waitingForAcknowledgement &&
                receivedSequence == status.sequence
            ) {

                waitingForAcknowledgement = false;

                lastAcknowledgement = currentTime;

                if (!communicationOnline) {

                    communicationOnline = true;

                    Serial.println(
                        F("ESP32 connection ONLINE")
                    );
                }
            }
        }
    }

    // ======================================
    // DETECT COMMUNICATION LOSS
    // ======================================

    if (
        communicationOnline &&
        currentTime - lastAcknowledgement >= 6000
    ) {

        communicationOnline = false;

        Serial.println(
            F("WARNING: ESP32 connection OFFLINE")
        );
    }

    // ======================================
    // SEND TELEMETRY EVERY 2 SECONDS
    // ======================================

    if (currentTime - lastTransmission >= 2000) {

        lastTransmission = currentTime;

        // ==================================
        // PARKING STATUS MESSAGE
        // ==================================

        status.sequence++;

        status.occupiedMask = occupiedMask;

        status.activeSessions = activeSessions;

        status.availableSpaces = availableSpaces;

        link.sendStatus(status);

        waitingForAcknowledgement = true;

        // ==================================
        // SYSTEM HEALTH MESSAGE
        // ==================================

        health.sequence = status.sequence;

        health.entranceState = entranceState;

        health.exitState = exitState;

        health.healthMask = healthMask;

        link.sendHealth(health);
    }
}

// ======================================
// CONNECTION STATUS
// ======================================

bool ParkingTelemetry::isOnline() const {

    return communicationOnline;
}