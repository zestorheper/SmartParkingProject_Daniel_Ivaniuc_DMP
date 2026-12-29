#include "GateController.h"
#include "Config.h"
#include <string.h>
#include "EventQueue.h"

// ======================================
// CONSTRUCTOR
// ======================================

GateController::GateController(
    UltrasonicSensor& ultrasonic,
    Barrier& gateBarrier,
    BreakBeamSensor& beam,
    RFIDReader& rfid,
    ParkingLot& lot,
    Display& lcdDisplay,
    RealTimeClock& clock,
    ParkingSessionManager& manager,
    Buzzer& sound
)
    : ultrasonicSensor(ultrasonic),
      barrier(gateBarrier),
      beamSensor(beam),
      rfidReader(rfid),
      parkingLot(lot),
      display(lcdDisplay),
      realTimeClock(clock),
      sessionManager(manager),
      buzzer(sound)
{
    state = GateState::CLOSED;

    stateSince = 0;
    lastMeasurement = 0;

    distance = -1.0;

    pendingEntry = false;
    sessionFault = false;

    pendingCard.length = 0;
}

// ======================================
// INITIALIZATION
// ======================================

void GateController::begin() {

    ultrasonicSensor.begin();

    beamSensor.begin();

    bool obstruction = beamSensor.isBroken();

    barrier.begin(obstruction);

    lastMeasurement = millis();

    if (obstruction) {

        changeState(GateState::VEHICLE_CROSSING);

    } else {

        changeState(GateState::CLOSED);
    }
}

// ======================================
// RFID AUTHORIZATION
// ======================================

bool GateController::isAuthorized(
    const RFIDCard& card
) {

    const uint8_t authorizedUIDs[][4] = {

        {0x59, 0xF0, 0xAB, 0x29},

        {0x11, 0x0C, 0xAC, 0x69}
    };

    if (card.length != 4) {
        return false;
    }

    for (
        uint8_t i = 0;
        i < sizeof(authorizedUIDs) /
            sizeof(authorizedUIDs[0]);
        i++
    ) {

        if (
            memcmp(
                authorizedUIDs[i],
                card.uid,
                4
            ) == 0
        ) {

            return true;
        }
    }

    return false;
}

// ======================================
// CAPACITY MANAGEMENT
// ======================================

uint8_t GateController::getAvailableSpaces() {

    uint8_t occupiedSpaces =
        parkingLot.getOccupiedSpaces();

    uint8_t reservedSpaces =
        sessionManager.getActiveSessionCount();

    if (pendingEntry) {

        reservedSpaces++;
    }

    uint8_t usedCapacity;

    if (occupiedSpaces > reservedSpaces) {

        usedCapacity = occupiedSpaces;

    } else {

        usedCapacity = reservedSpaces;
    }

    if (usedCapacity >= PARKING_CAPACITY) {

        return 0;
    }

    return PARKING_CAPACITY - usedCapacity;
}

// ======================================
// SYSTEM STATUS
// ======================================

bool GateController::isSessionSystemReady() {

    return realTimeClock.isReady() &&
           rfidReader.isReady() &&
           !sessionFault &&
           sessionManager.isPersistenceReady();
}

// ======================================
// COMPLETE PARKING ENTRY
// ======================================

void GateController::completePendingEntry() {

    if (!pendingEntry) {
        return;
    }

    bool success = false;

    if (realTimeClock.isReady()) {

        uint32_t entryTime =
            realTimeClock.getTimestamp();

        success = sessionManager.startSession(
            pendingCard,
            entryTime
        );
    }

    pendingEntry = false;

    if (success) {

        Serial.println(F("Vehicle entry confirmed"));

        Serial.print(F("Entry date and time: "));

        realTimeClock.printDateTime();

        Serial.println();

        sessionManager.printSessions();

    } else {

        sessionFault = true;
        if (eventQueue != nullptr) {

    eventQueue->queueEvent(
        "SYSTEM_ERROR",
        &pendingCard,
        "ENTRY_SESSION_FAILED"
    );
}
        buzzer.playSystemError();
        Serial.println(
            F("ERROR: Failed to register vehicle entry")
        );

        Serial.println(
            F("Further admissions disabled")
        );

        display.showSystemUnavailable();
    }

    pendingCard.length = 0;
}

// ======================================
// CANCEL PARKING ENTRY
// ======================================

void GateController::cancelPendingEntry() {

    if (pendingEntry) {

        pendingEntry = false;

        pendingCard.length = 0;

        Serial.println(F("Pending entry cancelled"));
    }
}

// ======================================
// STATE TRANSITIONS
// ======================================

void GateController::changeState(
    GateState newState
) {

    state = newState;

    stateSince = millis();

    Serial.print(F("Gate state: "));

    switch (state) {

        case GateState::CLOSED:

            Serial.println(F("CLOSED"));

            if (isSessionSystemReady()) {

                display.showAvailability(
                    getAvailableSpaces()
                );

            } else {

                display.showSystemUnavailable();
            }

            break;

        case GateState::WAITING_FOR_RFID:

            Serial.println(F("WAITING FOR RFID"));

            Serial.println(F("Please scan your card..."));

            display.showScanCard();

            break;

        case GateState::OPENING:

            Serial.println(F("OPENING"));

            display.showAccessGranted();

            break;

        case GateState::WAITING_FOR_CROSSING:

            Serial.println(F("WAITING FOR CROSSING"));

            break;

        case GateState::VEHICLE_CROSSING:

            Serial.println(F("VEHICLE CROSSING"));

            display.showVehicleCrossing();

            break;

        case GateState::CLEARING:

            Serial.println(F("CLEARING"));

            break;

        case GateState::CLOSING:

            Serial.println(F("CLOSING"));

            if (sessionFault) {

                display.showSystemUnavailable();

            } else {

                display.showClosing();
            }

            break;

        case GateState::REARMING:

            Serial.println(F("REARMING"));

            break;
    }
}

// ======================================
// MAIN CONTROLLER LOGIC
// ======================================

void GateController::update() {

    // Update ultrasonic measurement

    if (
        millis() - lastMeasurement >=
        ULTRASONIC_INTERVAL
    ) {

        lastMeasurement = millis();

        distance = ultrasonicSensor.readDistance();
    }

    bool beamBroken = beamSensor.isBroken();

    unsigned long currentTime = millis();

    bool vehicleDetected =
        distance >= 0 &&
        distance <= VEHICLE_DETECTION_DISTANCE;

    bool approachClear =
        distance >= VEHICLE_CLEAR_DISTANCE;

    switch (state) {

        // ======================================
        // CLOSED
        // ======================================

        case GateState::CLOSED:

            if (
                vehicleDetected &&
                isSessionSystemReady()
            ) {

                changeState(
                    GateState::WAITING_FOR_RFID
                );
            }

            break;

        // ======================================
        // WAITING FOR RFID
        // ======================================

        case GateState::WAITING_FOR_RFID: {

            if (approachClear) {

                Serial.println(
                    F("Vehicle left the entrance")
                );

                changeState(GateState::CLOSED);

                break;
            }

            if (
                currentTime - stateSince >=
                RFID_AUTH_TIMEOUT
            ) {

                Serial.println(
                    F("RFID authentication timeout")
                );

                display.showAuthenticationTimeout();
                buzzer.playAccessDenied();
                if (eventQueue != nullptr) {

    eventQueue->queueEvent(
        "AUTH_TIMEOUT",
        nullptr,
        "ENTRANCE"
    );
}
                changeState(GateState::REARMING);

                break;
            }

            if (distance < 0 || beamBroken) {

                break;
            }

            RFIDCard card;

            if (rfidReader.readCard(card)) {

                Serial.print(F("Card UID: "));

                for (
                    uint8_t i = 0;
                    i < card.length;
                    i++
                ) {

                    if (card.uid[i] < 0x10) {

                        Serial.print(F("0"));
                    }

                    Serial.print(card.uid[i], HEX);

                    Serial.print(F(" "));
                }

                Serial.println();

                parkingLot.update();

                // Check authorization

                if (!isAuthorized(card)) {

                    Serial.println(
                        F("ACCESS DENIED - Invalid card")
                    );

                    display.showAccessDenied();
                    buzzer.playAccessDenied();
                    if (eventQueue != nullptr) {

    eventQueue->queueEvent(
        "ACCESS_DENIED",
        &card,
        "INVALID_CARD"
    );
}
                }

                // Check duplicate entry

                else if (
                    sessionManager.hasActiveSession(card)
                ) {

                    Serial.println(
                        F("ACCESS DENIED - Already inside")
                    );

                    display.showAlreadyInside();
                    buzzer.playAccessDenied();

                    if (eventQueue != nullptr) {

    eventQueue->queueEvent(
        "DUPLICATE_ENTRY",
        &card,
        "ALREADY_INSIDE"
    );
}
                }

                // Check system status

                else if (!isSessionSystemReady()) {

                    Serial.println(
                        F("ACCESS DENIED - System unavailable")
                    );

                    display.showSystemUnavailable();
                }

                // Check available capacity

                else if (getAvailableSpaces() == 0) {

                    Serial.println(
                        F("ACCESS DENIED - PARKING FULL")
                    );

                    display.showParkingFull();
                    buzzer.playParkingFull();

                    if (eventQueue != nullptr) {

    eventQueue->queueEvent(
        "PARKING_FULL",
        &card,
        "ENTRY_REJECTED"
    );
}
                }

                // Check crossing path

                else if (beamSensor.isBroken()) {

                    Serial.println(
                        F("ACCESS DENIED - Path obstructed")
                    );

                    display.showObstruction();
                    buzzer.playAccessDenied();
                }

                // Grant entrance

                else {

                    pendingCard = card;

                    pendingEntry = true;

                    Serial.println(F("ACCESS GRANTED"));
                    buzzer.playAccessGranted();
                    Serial.println(
                        F("Parking space reserved")
                    );

                    barrier.open();

                    changeState(GateState::OPENING);
                }
            }

            break;
        }

        // ======================================
        // OPENING
        // ======================================

        case GateState::OPENING:

            if (beamBroken) {

                changeState(
                    GateState::VEHICLE_CROSSING
                );

            } else if (
                currentTime - stateSince >=
                BARRIER_MOVEMENT_TIME
            ) {

                changeState(
                    GateState::WAITING_FOR_CROSSING
                );
            }

            break;

        // ======================================
        // WAITING FOR CROSSING
        // ======================================

        case GateState::WAITING_FOR_CROSSING:

            if (beamBroken) {

                changeState(
                    GateState::VEHICLE_CROSSING
                );

            } else if (
                currentTime - stateSince >=
                VEHICLE_CROSSING_TIMEOUT &&
                approachClear
            ) {

                Serial.println(
                    F("Vehicle crossing timeout")
                );

                cancelPendingEntry();

                barrier.close();

                changeState(GateState::CLOSING);
            }

            break;

        // ======================================
        // VEHICLE CROSSING
        // ======================================

        case GateState::VEHICLE_CROSSING:

            if (!beamBroken) {

                changeState(GateState::CLEARING);
            }

            break;

        // ======================================
        // CLEARING
        // ======================================

        case GateState::CLEARING:

            if (beamBroken) {

                changeState(
                    GateState::VEHICLE_CROSSING
                );

            } else if (
                currentTime - stateSince >=
                BEAM_CLEAR_INTERVAL
            ) {

                completePendingEntry();

                if (!beamSensor.isBroken()) {

                    barrier.close();

                    changeState(GateState::CLOSING);
                }
            }

            break;

        // ======================================
        // CLOSING
        // ======================================

        case GateState::CLOSING:

            if (beamBroken) {

                Serial.println(
                    F("Obstruction detected - Reopening")
                );

                barrier.open();

                changeState(
                    GateState::VEHICLE_CROSSING
                );

            } else if (
                currentTime - stateSince >=
                BARRIER_MOVEMENT_TIME
            ) {

                changeState(GateState::REARMING);
            }

            break;

        // ======================================
        // REARMING
        // ======================================

        case GateState::REARMING:

            if (approachClear && !beamBroken) {

                changeState(GateState::CLOSED);
            }

            break;
    }
}

// ======================================
// GET CURRENT STATE
// ======================================

GateState GateController::getState() {

    return state;
}


// ======================================
// ADMINISTRATOR MANUAL OPENING
// ======================================

bool GateController::requestManualOpen() {

    // Check whether the entrance is available

    if (
        state != GateState::CLOSED &&
        state != GateState::WAITING_FOR_RFID
    ) {

        Serial.println(
            F("ADMIN: Entrance barrier busy")
        );

        return false;
    }

    // Do not interrupt an authenticated entry

    if (pendingEntry) {

        Serial.println(
            F("ADMIN: Entry transaction in progress")
        );

        return false;
    }

    // Check crossing path

    if (beamSensor.isBroken()) {

        Serial.println(
            F("ADMIN: Entrance path obstructed")
        );

        return false;
    }

    // Open the entrance barrier

    Serial.println(
        F("ADMIN: Manual entrance opening")
    );

    barrier.open();

    changeState(GateState::OPENING);

    return true;
}