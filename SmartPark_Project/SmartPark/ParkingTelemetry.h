#ifndef PARKING_TELEMETRY_H
#define PARKING_TELEMETRY_H

#include <Arduino.h>

#include "SmartParkLink.h"

class ParkingTelemetry {

private:

    SmartParkLink link;

    ParkingStatusMessage status;

    SystemHealthMessage health;

    unsigned long lastTransmission;

    unsigned long lastAcknowledgement;

    bool communicationOnline;

    bool waitingForAcknowledgement;

public:

    explicit ParkingTelemetry(Stream& serialPort);

    void begin();

    void update(
        uint8_t occupiedMask,
        uint8_t activeSessions,
        uint8_t availableSpaces,
        uint8_t entranceState,
        uint8_t exitState,
        uint8_t healthMask
    );

    bool isOnline() const;
};

#endif