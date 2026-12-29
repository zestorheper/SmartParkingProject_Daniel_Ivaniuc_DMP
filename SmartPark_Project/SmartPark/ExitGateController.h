#ifndef EXIT_GATE_CONTROLLER_H
#define EXIT_GATE_CONTROLLER_H

#include <Arduino.h>

#include "UltrasonicSensor.h"
#include "Barrier.h"
#include "BreakBeamSensor.h"
#include "RFIDReader.h"
#include "RealTimeClock.h"
#include "ParkingSessionManager.h"
#include "Buzzer.h"
class EventQueue;

enum class ExitGateState {
    CLOSED,
    WAITING_FOR_RFID,
    OPENING,
    WAITING_FOR_CROSSING,
    VEHICLE_CROSSING,
    CLEARING,
    CLOSING,
    REARMING
};

class ExitGateController {

private:

    UltrasonicSensor& ultrasonicSensor;
    Barrier& barrier;
    BreakBeamSensor& beamSensor;
    RFIDReader& rfidReader;
    RealTimeClock& realTimeClock;
    ParkingSessionManager& sessionManager;
    EventQueue* eventQueue = nullptr;
    ExitGateState state;

    unsigned long stateSince;
    unsigned long lastMeasurement;

    float distance;

    RFIDCard pendingCard;

    bool pendingExit;

    void changeState(ExitGateState newState);

    void completePendingExit();

    void cancelPendingExit();

    void printCard(const RFIDCard& card);

    void printParkingDetails(
        uint32_t duration,
        uint32_t fee
    );

    Buzzer& buzzer;

public:

    ExitGateController(
    UltrasonicSensor& ultrasonic,
    Barrier& gateBarrier,
    BreakBeamSensor& beam,
    RFIDReader& rfid,
    RealTimeClock& clock,
    ParkingSessionManager& manager,
    Buzzer& sound
);

    void begin();

    void update();

    ExitGateState getState();

    bool requestManualOpen();

    void setEventQueue(EventQueue& queue) {

    eventQueue = &queue;
}
};

#endif