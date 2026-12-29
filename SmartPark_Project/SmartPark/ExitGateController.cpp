#include "ExitGateController.h"
#include "Config.h"
#include "EventQueue.h"

// ======================================
// CONSTRUCTOR
// ======================================

ExitGateController::ExitGateController(
    UltrasonicSensor& ultrasonic,
    Barrier& gateBarrier,
    BreakBeamSensor& beam,
    RFIDReader& rfid,
    RealTimeClock& clock,
    ParkingSessionManager& manager,
    Buzzer& sound
)
    : ultrasonicSensor(ultrasonic),
      barrier(gateBarrier),
      beamSensor(beam),
      rfidReader(rfid),
      realTimeClock(clock),
      sessionManager(manager),
      buzzer(sound)
{
    state = ExitGateState::CLOSED;

    stateSince = 0;
    lastMeasurement = 0;

    distance = -1.0;

    pendingExit = false;

    pendingCard.length = 0;
}

// ======================================
// INITIALIZATION
// ======================================

void ExitGateController::begin() {

    ultrasonicSensor.begin();

    beamSensor.begin();

    bool obstruction = beamSensor.isBroken();

    barrier.begin(obstruction);

    pendingExit = false;

    pendingCard.length = 0;

    // Stagger ultrasonic measurements

    lastMeasurement =
        millis() - ULTRASONIC_INTERVAL / 2;

    if (obstruction) {

        changeState(
            ExitGateState::VEHICLE_CROSSING
        );

    } else {

        changeState(ExitGateState::CLOSED);
    }
}

// ======================================
// PRINT RFID CARD
// ======================================

void ExitGateController::printCard(
    const RFIDCard& card
) {

    Serial.print(F("Exit card UID: "));

    for (uint8_t i = 0; i < card.length; i++) {

        if (card.uid[i] < 0x10) {

            Serial.print(F("0"));
        }

        Serial.print(card.uid[i], HEX);

        Serial.print(F(" "));
    }

    Serial.println();
}

// ======================================
// PRINT PARKING DETAILS
// ======================================

void ExitGateController::printParkingDetails(
    uint32_t duration,
    uint32_t fee
) {

    uint32_t hours = duration / 3600;

    uint32_t minutes =
        (duration % 3600) / 60;

    uint32_t seconds = duration % 60;

    Serial.print(F("Parking duration: "));

    Serial.print(hours);
    Serial.print(F("h "));

    Serial.print(minutes);
    Serial.print(F("m "));

    Serial.print(seconds);
    Serial.println(F("s"));

    Serial.print(F("Parking fee: "));

    Serial.print(fee / 100.0, 2);

    Serial.println(F(" RON"));
}

// ======================================
// COMPLETE PARKING SESSION
// ======================================

void ExitGateController::completePendingExit() {

    if (!pendingExit) {

        return;
    }

    uint32_t duration = 0;
    uint32_t fee = 0;

    bool success = false;

    if (realTimeClock.isReady()) {

        uint32_t exitTime =
            realTimeClock.getTimestamp();

        success = sessionManager.endSession(
            pendingCard,
            exitTime,
            duration,
            fee
        );
    }

    pendingExit = false;

    pendingCard.length = 0;

    if (success) {

        Serial.println(
            F("Vehicle exit confirmed")
        );

        Serial.print(F("Exit date and time: "));

        realTimeClock.printDateTime();

        Serial.println();

        Serial.println(F("Final parking details:"));

        printParkingDetails(duration, fee);

        Serial.println(
            F("Parking capacity released")
        );

        sessionManager.printSessions();

    } else {

        Serial.println(
            F("ERROR: Failed to complete parking session")
        );

        buzzer.playSystemError();

        if (eventQueue != nullptr) {

            eventQueue->queueEvent(
                "SYSTEM_ERROR",
                nullptr,
                "EXIT_SESSION_FAILED"
            );
        }

        Serial.println(
            F("Administrator intervention required")
        );
    }
}

// ======================================
// CANCEL PENDING EXIT
// ======================================

void ExitGateController::cancelPendingExit() {

    if (pendingExit) {

        pendingExit = false;

        pendingCard.length = 0;

        Serial.println(F("Pending exit cancelled"));

        Serial.println(
            F("Parking session remains active")
        );
    }
}

// ======================================
// STATE TRANSITIONS
// ======================================

void ExitGateController::changeState(
    ExitGateState newState
) {

    state = newState;

    stateSince = millis();

    Serial.print(F("Exit gate state: "));

    switch (state) {

        case ExitGateState::CLOSED:

            Serial.println(F("CLOSED"));

            break;

        case ExitGateState::WAITING_FOR_RFID:

            Serial.println(F("WAITING FOR RFID"));

            Serial.println(
                F("Please scan your exit card...")
            );

            break;

        case ExitGateState::OPENING:

            Serial.println(F("OPENING"));

            break;

        case ExitGateState::WAITING_FOR_CROSSING:

            Serial.println(F("WAITING FOR CROSSING"));

            break;

        case ExitGateState::VEHICLE_CROSSING:

            Serial.println(F("VEHICLE CROSSING"));

            break;

        case ExitGateState::CLEARING:

            Serial.println(F("CLEARING"));

            break;

        case ExitGateState::CLOSING:

            Serial.println(F("CLOSING"));

            break;

        case ExitGateState::REARMING:

            Serial.println(F("REARMING"));

            break;
    }
}

// ======================================
// MAIN CONTROLLER LOGIC
// ======================================

void ExitGateController::update() {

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

        case ExitGateState::CLOSED:

            if (
                vehicleDetected &&
                !beamBroken
            ) {

                changeState(
                    ExitGateState::WAITING_FOR_RFID
                );
            }

            break;

        // ======================================
        // WAITING FOR RFID
        // ======================================

        case ExitGateState::WAITING_FOR_RFID: {

            if (approachClear) {

                Serial.println(
                    F("Vehicle left the exit")
                );

                changeState(
                    ExitGateState::CLOSED
                );

                break;
            }

            if (
                currentTime - stateSince >=
                RFID_AUTH_TIMEOUT
            ) {

                Serial.println(
                    F("Exit RFID authentication timeout")
                );

                buzzer.playAccessDenied();

                // Log authentication timeout

                if (eventQueue != nullptr) {

                    eventQueue->queueEvent(
                        "AUTH_TIMEOUT",
                        nullptr,
                        "EXIT"
                    );
                }

                changeState(
                    ExitGateState::REARMING
                );

                break;
            }

            if (distance < 0 || beamBroken) {

                break;
            }

            RFIDCard card;

            if (rfidReader.readCard(card)) {

                printCard(card);

                // Check active parking session

                if (
                    !sessionManager.hasActiveSession(card)
                ) {

                    Serial.println(
                        F("EXIT DENIED - No active session")
                    );

                    buzzer.playAccessDenied();

                    // Log denied exit

                    if (eventQueue != nullptr) {

                        eventQueue->queueEvent(
                            "ACCESS_DENIED",
                            &card,
                            "EXIT_NO_ACTIVE_SESSION"
                        );
                    }

                    break;
                }

                // Check RTC

                if (!realTimeClock.isReady()) {

                    Serial.println(
                        F("EXIT DENIED - RTC unavailable")
                    );

                    buzzer.playSystemError();

                    // Log RTC error

                    if (eventQueue != nullptr) {

                        eventQueue->queueEvent(
                            "SYSTEM_ERROR",
                            &card,
                            "EXIT_RTC_UNAVAILABLE"
                        );
                    }

                    break;
                }

                uint32_t exitTime =
                    realTimeClock.getTimestamp();

                uint32_t duration = 0;

                uint32_t fee = 0;

                // Calculate estimated parking fee

                if (
                    !sessionManager.getSessionDetails(
                        card,
                        exitTime,
                        duration,
                        fee
                    )
                ) {

                    Serial.println(
                        F("EXIT DENIED - Invalid session")
                    );

                    buzzer.playSystemError();

                    // Log invalid session

                    if (eventQueue != nullptr) {

                        eventQueue->queueEvent(
                            "ACCESS_DENIED",
                            &card,
                            "EXIT_INVALID_SESSION"
                        );
                    }

                    break;
                }

                // Verify that crossing path is clear

                if (beamSensor.isBroken()) {

                    Serial.println(
                        F("EXIT DENIED - Path obstructed")
                    );

                    buzzer.playAccessDenied();

                    break;
                }

                Serial.println(F("Active session found"));

                Serial.println(
                    F("Estimated parking details:")
                );

                printParkingDetails(duration, fee);

                // Simulate payment

                Serial.println(
                    F("Payment approved - SIMULATION")
                );

                buzzer.playPaymentApproved();

                // Store pending exit

                pendingCard = card;

                pendingExit = true;

                Serial.println(F("EXIT ACCESS GRANTED"));

                barrier.open();

                changeState(
                    ExitGateState::OPENING
                );
            }

            break;
        }

        // ======================================
        // OPENING
        // ======================================

        case ExitGateState::OPENING:

            if (beamBroken) {

                changeState(
                    ExitGateState::VEHICLE_CROSSING
                );

            } else if (
                currentTime - stateSince >=
                BARRIER_MOVEMENT_TIME
            ) {

                changeState(
                    ExitGateState::WAITING_FOR_CROSSING
                );
            }

            break;

        // ======================================
        // WAITING FOR CROSSING
        // ======================================

        case ExitGateState::WAITING_FOR_CROSSING:

            if (beamBroken) {

                changeState(
                    ExitGateState::VEHICLE_CROSSING
                );

            } else if (
                currentTime - stateSince >=
                VEHICLE_CROSSING_TIMEOUT &&
                approachClear
            ) {

                Serial.println(
                    F("Exit crossing timeout")
                );

                cancelPendingExit();

                barrier.close();

                changeState(
                    ExitGateState::CLOSING
                );
            }

            break;

        // ======================================
        // VEHICLE CROSSING
        // ======================================

        case ExitGateState::VEHICLE_CROSSING:

            if (!beamBroken) {

                changeState(
                    ExitGateState::CLEARING
                );
            }

            break;

        // ======================================
        // CLEARING
        // ======================================

        case ExitGateState::CLEARING:

            if (beamBroken) {

                changeState(
                    ExitGateState::VEHICLE_CROSSING
                );

            } else if (
                currentTime - stateSince >=
                BEAM_CLEAR_INTERVAL
            ) {

                completePendingExit();

                if (!beamSensor.isBroken()) {

                    barrier.close();

                    changeState(
                        ExitGateState::CLOSING
                    );
                }
            }

            break;

        // ======================================
        // CLOSING
        // ======================================

        case ExitGateState::CLOSING:

            if (beamBroken) {

                Serial.println(
                    F("Exit obstruction - Reopening")
                );

                barrier.open();

                changeState(
                    ExitGateState::VEHICLE_CROSSING
                );

            } else if (
                currentTime - stateSince >=
                BARRIER_MOVEMENT_TIME
            ) {

                changeState(
                    ExitGateState::REARMING
                );
            }

            break;

        // ======================================
        // REARMING
        // ======================================

        case ExitGateState::REARMING:

            if (approachClear && !beamBroken) {

                changeState(
                    ExitGateState::CLOSED
                );
            }

            break;
    }
}

// ======================================
// GET CURRENT STATE
// ======================================

ExitGateState ExitGateController::getState() {

    return state;
}

// ======================================
// ADMINISTRATOR MANUAL OPENING
// ======================================

bool ExitGateController::requestManualOpen() {

    // Check whether the exit is available

    if (
        state != ExitGateState::CLOSED &&
        state != ExitGateState::WAITING_FOR_RFID
    ) {

        Serial.println(
            F("ADMIN: Exit barrier busy")
        );

        return false;
    }

    // Do not interrupt an authenticated exit

    if (pendingExit) {

        Serial.println(
            F("ADMIN: Exit transaction in progress")
        );

        return false;
    }

    // Check crossing path

    if (beamSensor.isBroken()) {

        Serial.println(
            F("ADMIN: Exit path obstructed")
        );

        return false;
    }

    // Open the exit barrier

    Serial.println(
        F("ADMIN: Manual exit opening")
    );

    barrier.open();

    changeState(ExitGateState::OPENING);

    return true;
}