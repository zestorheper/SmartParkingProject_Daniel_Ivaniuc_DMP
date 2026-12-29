#include <SPI.h>

#include "Config.h"
#include "UltrasonicSensor.h"
#include "Barrier.h"
#include "BreakBeamSensor.h"
#include "RFIDReader.h"
#include "GateController.h"
#include "ExitGateController.h"
#include "ParkingLot.h"
#include "Display.h"
#include "RealTimeClock.h"
#include "ParkingSessionManager.h"
#include "Buzzer.h"
#include "AdminKeypad.h"
#include "AdminController.h"
#include "SDStorage.h"
#include "EventLogger.h"
#include "EventQueue.h"
#include "SessionStorage.h"
#include "ParkingTelemetry.h"

// ======================================
// PARKING LOT
// ======================================

ParkingLot parkingLot;

// ======================================
// LCD DISPLAY
// ======================================

Display parkingDisplay;

// ======================================
// REAL-TIME CLOCK
// ======================================

RealTimeClock realTimeClock;

// ======================================
// SD STORAGE
// ======================================

SDStorage sdStorage;

// ======================================
// PERSISTENT SESSION STORAGE
// ======================================

SessionStorage sessionStorage(sdStorage);

// ======================================
// EVENT LOGGER
// ======================================

EventLogger eventLogger(
    sdStorage,
    realTimeClock
);

// ======================================
// EVENT QUEUE
// ======================================

EventQueue eventQueue(
    eventLogger,
    realTimeClock
);

// ======================================
// PARKING SESSION MANAGER
// ======================================

ParkingSessionManager sessionManager;

// ======================================
// ESP32 PARKING TELEMETRY
// ======================================

ParkingTelemetry parkingTelemetry(Serial1);

// ======================================
// BUZZER
// ======================================

Buzzer buzzer(BUZZER_PIN);

// ======================================
// ADMINISTRATOR KEYPAD
// ======================================

AdminKeypad adminKeypad;

// ======================================
// ENTRANCE COMPONENTS
// ======================================

UltrasonicSensor entranceSensor(
    ENTRANCE_TRIG_PIN,
    ENTRANCE_ECHO_PIN
);

Barrier entranceBarrier(
    ENTRANCE_SERVO_PIN,
    ENTRANCE_BARRIER_CLOSED_ANGLE,
    ENTRANCE_BARRIER_OPEN_ANGLE
);

BreakBeamSensor entranceBeam(
    ENTRANCE_BEAM_PIN
);

RFIDReader entranceRFID(
    ENTRANCE_RFID_CS_PIN,
    ENTRANCE_RFID_RST_PIN,
    ENTRANCE_RFID_SCK_PIN,
    ENTRANCE_RFID_MOSI_PIN,
    ENTRANCE_RFID_MISO_PIN
);

// ======================================
// ENTRANCE CONTROLLER
// ======================================

GateController entranceGate(
    entranceSensor,
    entranceBarrier,
    entranceBeam,
    entranceRFID,
    parkingLot,
    parkingDisplay,
    realTimeClock,
    sessionManager,
    buzzer
);

// ======================================
// EXIT COMPONENTS
// ======================================

UltrasonicSensor exitSensor(
    EXIT_TRIG_PIN,
    EXIT_ECHO_PIN
);

Barrier exitBarrier(
    EXIT_SERVO_PIN,
    EXIT_BARRIER_CLOSED_ANGLE,
    EXIT_BARRIER_OPEN_ANGLE
);

BreakBeamSensor exitBeam(
    EXIT_BEAM_PIN
);

RFIDReader exitRFID(
    EXIT_RFID_CS_PIN,
    EXIT_RFID_RST_PIN
);
// ======================================
// EXIT CONTROLLER
// ======================================

ExitGateController exitGate(
    exitSensor,
    exitBarrier,
    exitBeam,
    exitRFID,
    realTimeClock,
    sessionManager,
    buzzer
);

// ======================================
// ADMINISTRATOR CONTROLLER
// ======================================

AdminController adminController(
    adminKeypad,
    buzzer,
    parkingDisplay,
    parkingLot,
    sessionManager,
    entranceGate,
    exitGate,
    realTimeClock
);

// ======================================
// PARKING STATUS
// ======================================

uint8_t previousFreeSpaces;

uint8_t previousOccupiedSpaces;

uint8_t previousActiveSessions;

bool recoveryReviewShown = false;



// ======================================
// GET SYSTEM HEALTH MASK
// ======================================

uint8_t getSystemHealthMask() {

    uint8_t healthMask = 0;

    // Bit 0 - Real-time clock

    if (realTimeClock.isReady()) {

        healthMask |= (1 << 0);
    }

    // Bit 1 - Entrance RFID

    if (entranceRFID.isReady()) {

        healthMask |= (1 << 1);
    }

    // Bit 2 - Exit RFID

    if (exitRFID.isReady()) {

        healthMask |= (1 << 2);
    }

    // Bit 3 - SD card

    if (sdStorage.isReady()) {

        healthMask |= (1 << 3);
    }

    // Bit 4 - Event logger

    if (eventLogger.isReady()) {

        healthMask |= (1 << 4);
    }

    // Bit 5 - Session persistence initialized

    if (sessionManager.isPersistenceInitialized()) {

        healthMask |= (1 << 5);
    }

    // Bit 6 - Persistence allows admissions

    if (sessionManager.isPersistenceReady()) {

        healthMask |= (1 << 6);
    }

    // Bit 7 - Recovery review required

    if (sessionManager.requiresRecoveryReview()) {

        healthMask |= (1 << 7);
    }

    return healthMask;
}




// ======================================
// GET PARKING OCCUPANCY MASK
// ======================================

uint8_t getParkingOccupancyMask() {

    uint8_t occupiedMask = 0;

    for (
        uint8_t i = 0;
        i < PARKING_CAPACITY;
        i++
    ) {

        if (
            parkingLot.getSpace(i).isOccupied()
        ) {

            occupiedMask |= (1 << i);
        }
    }

    return occupiedMask;
}

// ======================================
// CHECK IF STORAGE OPERATIONS ARE SAFE
// ======================================

bool canProcessStorage() {

    return
        entranceGate.getState() ==
            GateState::CLOSED &&

        exitGate.getState() ==
            ExitGateState::CLOSED &&

        entranceBeam.isClear() &&

        exitBeam.isClear();
}

// ======================================
// PRINT PARKING STATUS
// ======================================

void printParkingStatus() {

    Serial.println(F("-------------------------"));

    Serial.print(F("Parking status | "));

    for (uint8_t i = 0; i < PARKING_CAPACITY; i++) {

        Serial.print(F("P"));

        Serial.print(i + 1);

        Serial.print(F(":"));

        if (parkingLot.getSpace(i).isOccupied()) {

            Serial.print(F("OCC "));

        } else {

            Serial.print(F("FREE "));
        }
    }

    Serial.println();

    Serial.print(F("Physical occupied spaces: "));

    Serial.println(
        parkingLot.getOccupiedSpaces()
    );

    Serial.print(F("Active parking sessions: "));

    Serial.println(
        sessionManager.getActiveSessionCount()
    );

    Serial.print(F("Available capacity: "));

    Serial.print(
        entranceGate.getAvailableSpaces()
    );

    Serial.print(F("/"));

    Serial.println(PARKING_CAPACITY);

    Serial.println(F("-------------------------"));
}

// ======================================
// PRINT LOGGING AND PERSISTENCE STATUS
// ======================================

void printLoggingStatus() {

    Serial.println(F("-------------------------"));

    Serial.print(F("SD card: "));

    Serial.println(
        sdStorage.isReady() ?
        F("READY") : F("ERROR")
    );

    Serial.print(F("Event logger: "));

    Serial.println(
        eventLogger.isReady() ?
        F("READY") : F("ERROR")
    );

    Serial.print(F("Pending events: "));

    Serial.println(
        eventQueue.getPendingCount()
    );

    Serial.print(F("Dropped events: "));

    Serial.println(
        eventQueue.getDroppedEvents()
    );

    Serial.print(F("Failed event writes: "));

    Serial.println(
        eventQueue.getFailedWrites()
    );

    Serial.println(F("-------------------------"));

    Serial.print(F("Session persistence: "));

    Serial.println(
        sessionManager.isPersistenceInitialized() ?
        F("READY") : F("ERROR")
    );

    Serial.print(F("Unsaved session changes: "));

    Serial.println(
        sessionManager.hasUnsavedChanges() ?
        F("YES") : F("NO")
    );

    Serial.print(F("Failed session writes: "));

    Serial.println(
        sessionManager.getFailedSessionWrites()
    );

    Serial.print(F("Active parking sessions: "));

    Serial.println(
        sessionManager.getActiveSessionCount()
    );

    Serial.print(F("Persistence allows admissions: "));

    Serial.println(
        sessionManager.isPersistenceReady() ?
        F("YES") : F("NO")
    );

    Serial.print(F("Recovery review required: "));

    Serial.println(
        sessionManager.requiresRecoveryReview() ?
        F("YES") : F("NO")
    );

    Serial.print(F("ESP32 connection: "));

    Serial.println(
        parkingTelemetry.isOnline() ?
        F("ONLINE") : F("OFFLINE")
    );

    Serial.println(F("-------------------------"));
}

// ======================================
// PROCESS SERIAL COMMANDS
// ======================================

void processSerialCommand(char command) {

    switch (command) {

        case 'L':
        case 'l':

            printLoggingStatus();

            return;

        case 'R':
        case 'r':

        case 'Y':
        case 'y':

        case 'N':
        case 'n':

            break;

        default:

            return;
    }

    // Administrator authentication required

    if (!adminController.isAuthenticated()) {

        recoveryReviewShown = false;

        Serial.println(
            F("Administrator authentication required")
        );

        return;
    }

    // ==================================
    // REVIEW PENDING RECOVERY
    // ==================================

    if (command == 'R' || command == 'r') {

        recoveryReviewShown = false;

        if (!sessionManager.requiresRecoveryReview()) {

            Serial.println(
                F("No recovery review required")
            );

            return;
        }

        sessionManager.printRecoveryReview();

        recoveryReviewShown = true;

        Serial.println(F("Y - Approve recovery"));

        Serial.println(F("N - Cancel review"));

        return;
    }

    // Check whether recovery is required

    if (!sessionManager.requiresRecoveryReview()) {

        recoveryReviewShown = false;

        Serial.println(
            F("No pending recovery")
        );

        return;
    }

    // ==================================
    // CANCEL RECOVERY REVIEW
    // ==================================

    if (command == 'N' || command == 'n') {

        recoveryReviewShown = false;

        Serial.println(
            F("Recovery review cancelled")
        );

        return;
    }

    // ==================================
    // APPROVE RECOVERY
    // ==================================

    if (!recoveryReviewShown) {

        Serial.println(
            F("Review pending recovery first (R)")
        );

        return;
    }

    if (!realTimeClock.isReady()) {

        Serial.println(
            F("ERROR: RTC unavailable")
        );

        return;
    }

    if (!canProcessStorage()) {

        Serial.println(
            F("ERROR: Gates must be closed and paths clear")
        );

        return;
    }

    if (
        sessionManager.approveRecovery(
            realTimeClock.getTimestamp()
        )
    ) {

        recoveryReviewShown = false;

        Serial.println(
            F("Recovery approved")
        );

    } else {

        Serial.println(
            F("ERROR: Recovery approval failed")
        );
    }
}

// ======================================
// SETUP
// ======================================

void setup() {

    // Initialize USB serial communication

    Serial.begin(9600);

    // Initialize UART communication with ESP32

    Serial1.begin(9600);

    parkingTelemetry.begin();

    Serial.println(F("================================"));

    Serial.println(
        F("SmartPark - ESP32 Telemetry Integration")
    );

    Serial.println(F("================================"));

    // ==================================
    // INITIALIZE BUZZER
    // ==================================

    buzzer.begin();

    // ==================================
    // INITIALIZE PARKING SPACES
    // ==================================

    parkingLot.begin();

    // ==================================
    // INITIALIZE PARKING SESSIONS
    // ==================================

    sessionManager.begin();

    // ==================================
    // INITIALIZE LCD
    // ==================================

    parkingDisplay.begin();

    parkingDisplay.showAvailability(
        parkingLot.getFreeSpaces()
    );

    // ==================================
    // INITIALIZE REAL-TIME CLOCK
    // ==================================

    if (realTimeClock.begin()) {

        Serial.print(F("Current date and time: "));

        realTimeClock.printDateTime();

        Serial.println();

    } else {

        Serial.println(
            F("WARNING: RTC unavailable")
        );
    }

    // ==================================
    // DESELECT SPI DEVICES
    // ==================================

    // Entrance RFID

    digitalWrite(ENTRANCE_RFID_CS_PIN, HIGH);

    pinMode(ENTRANCE_RFID_CS_PIN, OUTPUT);

    // Exit RFID

    digitalWrite(EXIT_RFID_CS_PIN, HIGH);

    pinMode(EXIT_RFID_CS_PIN, OUTPUT);

    // SD card

    digitalWrite(SD_CS_PIN, HIGH);

    pinMode(SD_CS_PIN, OUTPUT);

    // Initialize hardware SPI

    SPI.begin();

    // ==================================
    // INITIALIZE SD STORAGE
    // ==================================

    if (sdStorage.begin()) {

        if (!eventLogger.begin()) {

            Serial.println(
                F("WARNING: EventLogger unavailable")
            );
        }

    } else {

        Serial.println(
            F("WARNING: SD storage unavailable")
        );
    }

    // ==================================
    // INITIALIZE EVENT QUEUE
    // ==================================

    eventQueue.begin();

    // Connect classes to event queue

    sessionManager.setEventQueue(eventQueue);

    entranceGate.setEventQueue(eventQueue);

    exitGate.setEventQueue(eventQueue);

    adminController.setEventQueue(eventQueue);

    // ==================================
    // INITIALIZE SESSION PERSISTENCE
    // ==================================

    uint32_t currentTimestamp = 0;

    if (realTimeClock.isReady()) {

        currentTimestamp =
            realTimeClock.getTimestamp();
    }

    if (
        !sessionManager.beginPersistence(
            sessionStorage,
            currentTimestamp
        )
    ) {

        Serial.println(
            F("WARNING: Session persistence unavailable")
        );

        Serial.println(
            F("Automatic vehicle admissions disabled")
        );
    }

    // ==================================
    // INITIALIZE ENTRANCE RFID READER
    // ==================================

    Serial.println(F("Entrance RFID:"));

    entranceRFID.begin();

    entranceRFID.printVersion();

    Serial.println(
        entranceRFID.isReady() ?
        F("READY") : F("ERROR")
    );

    // ==================================
    // INITIALIZE EXIT RFID READER
    // ==================================

    Serial.println(F("Exit RFID:"));

    exitRFID.begin();

    exitRFID.printVersion();

    Serial.println(
        exitRFID.isReady() ?
        F("READY") : F("ERROR")
    );

    // ==================================
    // INITIALIZE CONTROLLERS
    // ==================================

    entranceGate.begin();

    exitGate.begin();

    adminController.begin();

    // ==================================
    // INITIALIZE PARKING STATUS
    // ==================================

    previousFreeSpaces =
        entranceGate.getAvailableSpaces();

    previousOccupiedSpaces =
        parkingLot.getOccupiedSpaces();

    previousActiveSessions =
        sessionManager.getActiveSessionCount();

    // ==================================
    // RECORD SYSTEM STARTUP
    // ==================================

    if (eventLogger.isReady()) {

        eventQueue.queueEvent(
            "SYSTEM_START"
        );

        // RTC initialization error

        if (!realTimeClock.isReady()) {

            eventQueue.queueEvent(
                "SYSTEM_ERROR",
                nullptr,
                "RTC_UNAVAILABLE"
            );
        }

        // Entrance RFID initialization error

        if (!entranceRFID.isReady()) {

            eventQueue.queueEvent(
                "SYSTEM_ERROR",
                nullptr,
                "ENTRANCE_RFID_UNAVAILABLE"
            );
        }

        // Exit RFID initialization error

        if (!exitRFID.isReady()) {

            eventQueue.queueEvent(
                "SYSTEM_ERROR",
                nullptr,
                "EXIT_RFID_UNAVAILABLE"
            );
        }

        // Session persistence initialization error

        if (
            !sessionManager.isPersistenceInitialized()
        ) {

            eventQueue.queueEvent(
                "SYSTEM_ERROR",
                nullptr,
                "SESSION_STORAGE_UNAVAILABLE"
            );
        }
    }

    // ==================================
    // PRINT INITIAL SYSTEM STATUS
    // ==================================

    printParkingStatus();

    printLoggingStatus();

    // ==================================
    // CHECK INITIALIZATION STATUS
    // ==================================

    if (
        !realTimeClock.isReady() ||

        !entranceRFID.isReady() ||

        !exitRFID.isReady() ||

        !eventLogger.isReady() ||

        !sessionManager.isPersistenceInitialized()
    ) {

        Serial.println(
            F("WARNING: System initialization error")
        );

        buzzer.playSystemError();

    } else {

        Serial.println(
            F("SmartPark initialization completed")
        );

        buzzer.playAccessGranted();
    }

    Serial.println(F("================================"));
}

// ======================================
// MAIN LOOP
// ======================================

void loop() {

    // ==================================
    // UPDATE PARKING COMPONENTS
    // ==================================

    parkingLot.update();

    entranceGate.update();

    exitGate.update();

    adminController.update();

    // Require a new recovery review after logout

    if (!adminController.isAuthenticated()) {

        recoveryReviewShown = false;
    }

    buzzer.update();

    // ==================================
    // READ CURRENT PARKING STATUS
    // ==================================

    uint8_t currentFreeSpaces =
        entranceGate.getAvailableSpaces();

    uint8_t currentOccupiedSpaces =
        parkingLot.getOccupiedSpaces();

    uint8_t currentActiveSessions =
        sessionManager.getActiveSessionCount();

    // ==================================
    // UPDATE ESP32 PARKING TELEMETRY
    // ==================================

    // ======================================
// UPDATE ESP32 PARKING TELEMETRY
// ======================================

parkingTelemetry.update(

    getParkingOccupancyMask(),

    currentActiveSessions,

    currentFreeSpaces,

    static_cast<uint8_t>(
        entranceGate.getState()
    ),

    static_cast<uint8_t>(
        exitGate.getState()
    ),

    getSystemHealthMask()
);

    // ==================================
    // DETECT PARKING STATUS CHANGES
    // ==================================

    if (
        currentFreeSpaces != previousFreeSpaces ||

        currentOccupiedSpaces != previousOccupiedSpaces ||

        currentActiveSessions != previousActiveSessions
    ) {

        previousFreeSpaces =
            currentFreeSpaces;

        previousOccupiedSpaces =
            currentOccupiedSpaces;

        previousActiveSessions =
            currentActiveSessions;

        printParkingStatus();
    }

    // ==================================
    // UPDATE NORMAL LCD MESSAGES
    // ==================================

    if (
        entranceGate.getState() ==
            GateState::CLOSED
    ) {

        if (entranceGate.isSessionSystemReady()) {

            parkingDisplay.showAvailability(
                currentFreeSpaces
            );

        } else {

            parkingDisplay.showSystemUnavailable();
        }
    }

    // ==================================
    // PROCESS PERSISTENT STORAGE
    // ==================================

    // Only initiate SD operations when
    // both barriers are closed and both
    // crossing paths are clear

    if (canProcessStorage()) {

        // Saving active parking sessions
        // has priority over event logging

        if (sessionManager.hasUnsavedChanges()) {

            sessionManager.flushPendingSessions();

        } else {

            // Process one queued event

            eventQueue.update();
        }
    }

    // ==================================
    // SERIAL DIAGNOSTICS
    // ==================================

    if (Serial.available() > 0) {

        char command = Serial.read();

        processSerialCommand(command);
    }
}