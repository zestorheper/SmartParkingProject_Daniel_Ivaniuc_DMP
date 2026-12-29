#ifndef GATE_CONTROLLER_H
#define GATE_CONTROLLER_H

#include <Arduino.h>

#include "UltrasonicSensor.h"
#include "Barrier.h"
#include "BreakBeamSensor.h"
#include "RFIDReader.h"
#include "ParkingLot.h"
#include "Display.h"
#include "RealTimeClock.h"
#include "ParkingSessionManager.h"
#include "Buzzer.h"
class EventQueue;

enum class GateState {
    CLOSED,
    WAITING_FOR_RFID,
    OPENING,
    WAITING_FOR_CROSSING,
    VEHICLE_CROSSING,
    CLEARING,
    CLOSING,
    REARMING
};

class GateController {

private:

    UltrasonicSensor& ultrasonicSensor;
    Barrier& barrier;
    BreakBeamSensor& beamSensor;
    RFIDReader& rfidReader;
    ParkingLot& parkingLot;
    Display& display;
    RealTimeClock& realTimeClock;
    ParkingSessionManager& sessionManager;

    GateState state;

    unsigned long stateSince;
    unsigned long lastMeasurement;
    EventQueue* eventQueue = nullptr;

    float distance;

    RFIDCard pendingCard;

    bool pendingEntry;
    bool sessionFault;

    void changeState(GateState newState);

    bool isAuthorized(const RFIDCard& card);

    void completePendingEntry();

    void cancelPendingEntry();
    Buzzer& buzzer;

public:

    GateController(
    UltrasonicSensor& ultrasonic,
    Barrier& gateBarrier,
    BreakBeamSensor& beam,
    RFIDReader& rfid,
    ParkingLot& lot,
    Display& lcdDisplay,
    RealTimeClock& clock,
    ParkingSessionManager& manager,
    Buzzer& sound
);

    void begin();

    void update();

    GateState getState();

    uint8_t getAvailableSpaces();

    bool isSessionSystemReady();

    bool requestManualOpen();
    void setEventQueue(EventQueue& queue) {

    eventQueue = &queue;
    }
};

#endif