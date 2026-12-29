#include "AdminController.h"
#include "EventQueue.h"

#include <string.h>
#include <stdio.h>

// ======================================
// CONSTRUCTOR
// ======================================

AdminController::AdminController(
    AdminKeypad& adminKeypad,
    Buzzer& sound,
    Display& lcdDisplay,
    ParkingLot& lot,
    ParkingSessionManager& manager,
    GateController& entrance,
    ExitGateController& exit,
    RealTimeClock& clock
)
    : keypad(adminKeypad),
      buzzer(sound),
      display(lcdDisplay),
      parkingLot(lot),
      sessionManager(manager),
      entranceGate(entrance),
      exitGate(exit),
      realTimeClock(clock)
{
    state = AdminState::LOCKED;

    pinLength = 0;
    failedAttempts = 0;

    lastActivity = 0;
    lockoutStarted = 0;

    clearPIN();

    resetSessionMenu();
}

// ======================================
// INITIALIZATION
// ======================================

void AdminController::begin() {

    failedAttempts = 0;

    clearPIN();

    resetSessionMenu();

    changeState(AdminState::LOCKED);
}

// ======================================
// CLEAR PIN
// ======================================

void AdminController::clearPIN() {

    memset(
        enteredPIN,
        0,
        sizeof(enteredPIN)
    );

    pinLength = 0;
}

// ======================================
// PRINT MASKED PIN
// ======================================

void AdminController::printMaskedPIN() {

    Serial.print(F("PIN: "));

    for (uint8_t i = 0; i < pinLength; i++) {

        Serial.print(F("*"));
    }

    Serial.println();
}

// ======================================
// LOGIN SCREEN
// ======================================

void AdminController::showLogin() {

    char line[LCD_COLUMNS + 1] = "PIN: ";

    uint8_t position = 5;

    for (
        uint8_t i = 0;
        i < pinLength && position < LCD_COLUMNS;
        i++
    ) {

        line[position++] = '*';
    }

    line[position] = '\0';

    display.showAdminMessage(
        "ADMIN LOGIN",
        line
    );
}

// ======================================
// ADMINISTRATOR MENU
// ======================================

void AdminController::showMenu() {

    resetSessionMenu();

    display.showAdminMessage(
        "A:IN B:OUT",
        "C:INFO D:SESS"
    );

    Serial.println(F("-------------------------"));

    Serial.println(F("ADMINISTRATOR MENU"));

    Serial.println(F("A - Entrance barrier"));

    Serial.println(F("B - Exit barrier"));

    Serial.println(F("C - Parking statistics"));

    Serial.println(F("D - Parking sessions"));

    Serial.println(F("# - Return to menu"));

    Serial.println(F("* - Logout"));

    Serial.println(F("-------------------------"));
}

// ======================================
// PARKING STATISTICS
// ======================================

void AdminController::showStatistics() {

    char row1[LCD_COLUMNS + 1];

    char row2[LCD_COLUMNS + 1];

    uint8_t occupied =
        parkingLot.getOccupiedSpaces();

    uint8_t active =
        sessionManager.getActiveSessionCount();

    snprintf(
        row1,
        sizeof(row1),
        "Occupied: %u/%u",
        (unsigned int)occupied,
        (unsigned int)PARKING_CAPACITY
    );

    snprintf(
        row2,
        sizeof(row2),
        "Sessions: %u/%u",
        (unsigned int)active,
        (unsigned int)PARKING_CAPACITY
    );

    display.showAdminMessage(row1, row2);

    Serial.println(F("-------------------------"));

    Serial.println(F("PARKING STATISTICS"));

    Serial.print(F("Physical occupied spaces: "));

    Serial.println(occupied);

    Serial.print(F("Physical free spaces: "));

    Serial.println(
        parkingLot.getFreeSpaces()
    );

    Serial.print(F("Active parking sessions: "));

    Serial.println(active);

    Serial.println(F("-------------------------"));
}

// ======================================
// INCORRECT PIN SCREEN
// ======================================

void AdminController::showIncorrectPIN() {

    char row[LCD_COLUMNS + 1];

    snprintf(
        row,
        sizeof(row),
        "Attempts left: %u",
        (unsigned int)getRemainingAttempts()
    );

    display.showAdminMessage(
        "Incorrect PIN",
        row
    );
}

// ======================================
// STATE TRANSITIONS
// ======================================

void AdminController::changeState(
    AdminState newState
) {

    state = newState;

    lastActivity = millis();

    Serial.print(F("Admin state: "));

    switch (state) {

        case AdminState::LOCKED:

            Serial.println(F("LOCKED"));

            display.setAdminMode(false);

            Serial.println(
                F("Press # to enter administrator mode")
            );

            break;

        case AdminState::ENTERING_PIN:

            Serial.println(F("ENTERING PIN"));

            display.setAdminMode(true);

            showLogin();

            Serial.println(
                F("Enter PIN and press #")
            );

            break;

        case AdminState::AUTHENTICATED:

            Serial.println(F("AUTHENTICATED"));

            Serial.println(
                F("Administrator access granted")
            );

            display.setAdminMode(true);

            showMenu();

            break;

        case AdminState::LOCKOUT:

            Serial.println(F("LOCKOUT"));

            display.setAdminMode(true);

            display.showAdminMessage(
                "ADMIN LOCKED",
                "Wait 30 seconds"
            );

            Serial.println(
                F("Too many incorrect attempts")
            );

            break;
    }
}

// ======================================
// PIN AUTHENTICATION
// ======================================

void AdminController::authenticate() {

    if (
        pinLength == ADMIN_PIN_LENGTH &&
        strcmp(enteredPIN, ADMIN_PIN) == 0
    ) {

        failedAttempts = 0;

        clearPIN();

        buzzer.playAdminAuthenticated();

        // Log successful administrator login

        if (eventQueue != nullptr) {

            eventQueue->queueEvent(
                "ADMIN_LOGIN"
            );
        }

        changeState(
            AdminState::AUTHENTICATED
        );

        return;
    }

    failedAttempts++;

    clearPIN();

    Serial.println(F("Incorrect PIN"));

    buzzer.playAccessDenied();

    // Log failed administrator authentication

    if (eventQueue != nullptr) {

        eventQueue->queueEvent(
            "ADMIN_LOGIN_FAILED"
        );
    }

    if (failedAttempts >= ADMIN_MAX_ATTEMPTS) {

        lockoutStarted = millis();

        changeState(AdminState::LOCKOUT);

        // Log administrator lockout

        if (eventQueue != nullptr) {

            eventQueue->queueEvent(
                "ADMIN_LOCKOUT"
            );
        }

    } else {

        Serial.print(F("Remaining attempts: "));

        Serial.println(
            getRemainingAttempts()
        );

        showIncorrectPIN();
    }
}

// ======================================
// ADMINISTRATOR LOGOUT
// ======================================

void AdminController::logout() {

    // Only log an actual authenticated session

    if (
        isAuthenticated() &&
        eventQueue != nullptr
    ) {

        eventQueue->queueEvent(
            "ADMIN_LOGOUT"
        );
    }

    clearPIN();

    resetSessionMenu();

    Serial.println(
        F("Administrator logged out")
    );

    changeState(AdminState::LOCKED);
}

// ======================================
// MANUAL ENTRANCE CONTROL
// ======================================

void AdminController::openEntrance() {

    if (!isAuthenticated()) {

        return;
    }

    if (entranceGate.requestManualOpen()) {

        // Log successful manual entrance opening

        if (eventQueue != nullptr) {

            eventQueue->queueEvent(
                "MANUAL_OPEN_ENTRANCE"
            );
        }

        Serial.println(
            F("ADMIN: Entrance opening granted")
        );

        display.showAdminMessage(
            "Entrance gate",
            "Opening..."
        );

        buzzer.playAccessGranted();

    } else {

        Serial.println(
            F("ADMIN: Entrance opening rejected")
        );

        display.showAdminMessage(
            "Entrance denied",
            "Busy or blocked"
        );

        buzzer.playAccessDenied();
    }
}

// ======================================
// MANUAL EXIT CONTROL
// ======================================

void AdminController::openExit() {

    if (!isAuthenticated()) {

        return;
    }

    if (exitGate.requestManualOpen()) {

        // Log successful manual exit opening

        if (eventQueue != nullptr) {

            eventQueue->queueEvent(
                "MANUAL_OPEN_EXIT"
            );
        }

        Serial.println(
            F("ADMIN: Exit opening granted")
        );

        display.showAdminMessage(
            "Exit gate",
            "Opening..."
        );

        buzzer.playAccessGranted();

    } else {

        Serial.println(
            F("ADMIN: Exit opening rejected")
        );

        display.showAdminMessage(
            "Exit denied",
            "Busy or blocked"
        );

        buzzer.playAccessDenied();
    }
}

// ======================================
// RESET SESSION MENU
// ======================================

void AdminController::resetSessionMenu() {

    sessionMenuActive = false;

    confirmCancellation = false;

    selectedSlot = 255;

    memset(
        &selectedSession,
        0,
        sizeof(selectedSession)
    );
}

// ======================================
// SHOW ALL SESSIONS
// ======================================

void AdminController::showSessions() {

    resetSessionMenu();

    sessionMenuActive = true;

    char row[LCD_COLUMNS + 1];

    snprintf(
        row,
        sizeof(row),
        "Active: %u/%u",
        (unsigned int)
            sessionManager.getActiveSessionCount(),
        (unsigned int)PARKING_CAPACITY
    );

    display.showAdminMessage(
        row,
        "1-4: Select"
    );

    sessionManager.printSessions();

    Serial.println(
        F("Select parking session 1-4")
    );
}

// ======================================
// SELECT PARKING SESSION
// ======================================

void AdminController::selectSession(
    uint8_t index
) {

    selectedSlot = 255;

    confirmCancellation = false;

    if (
        !sessionManager.getSession(
            index,
            selectedSession
        )
    ) {

        char row[LCD_COLUMNS + 1];

        snprintf(
            row,
            sizeof(row),
            "Session %u empty",
            (unsigned int)(index + 1)
        );

        display.showAdminMessage(
            row,
            "1-4: Select"
        );

        Serial.println(
            F("Selected session is empty")
        );

        return;
    }

    selectedSlot = index;

    showSessionDetails();
}

// ======================================
// VERIFY SELECTED SESSION
// ======================================

bool AdminController::getSelectedSession(
    ParkingSession& session
) {

    bool valid = sessionManager.getSession(
        selectedSlot,
        session
    );

    if (valid) {

        valid =
            session.uidLength > 0 &&
            session.uidLength <= sizeof(session.uid) &&
            session.uidLength ==
                selectedSession.uidLength &&
            session.entryTime ==
                selectedSession.entryTime;
    }

    if (valid) {

        valid = memcmp(
            session.uid,
            selectedSession.uid,
            session.uidLength
        ) == 0;
    }

    if (!valid) {

        selectedSlot = 255;

        confirmCancellation = false;

        display.showAdminMessage(
            "Session changed",
            "Select again"
        );

        Serial.println(
            F("Selected session no longer available")
        );

        buzzer.playAccessDenied();

        return false;
    }

    return true;
}

// ======================================
// SHOW SESSION DETAILS
// ======================================

void AdminController::showSessionDetails() {

    ParkingSession session;

    if (!getSelectedSession(session)) {

        return;
    }

    char row1[LCD_COLUMNS + 1];

    char row2[LCD_COLUMNS + 1];

    snprintf(
        row1,
        sizeof(row1),
        "Session %u",
        (unsigned int)(selectedSlot + 1)
    );

    // Display up to the last four UID bytes

    uint8_t firstByte = 0;

    if (session.uidLength > 4) {

        firstByte = session.uidLength - 4;
    }

    uint8_t position = 0;

    position += snprintf(
        row2,
        sizeof(row2),
        session.uidLength > 4 ?
            "End:" : "UID:"
    );

    for (
        uint8_t i = firstByte;
        i < session.uidLength;
        i++
    ) {

        position += snprintf(
            row2 + position,
            sizeof(row2) - position,
            " %02X",
            (unsigned int)session.uid[i]
        );
    }

    display.showAdminMessage(row1, row2);

    Serial.println(F("-------------------------"));

    Serial.print(F("SELECTED SESSION: "));

    Serial.println(selectedSlot + 1);

    Serial.print(F("Full RFID UID: "));

    for (uint8_t i = 0; i < session.uidLength; i++) {

        if (session.uid[i] < 0x10) {

            Serial.print(F("0"));
        }

        Serial.print(session.uid[i], HEX);

        Serial.print(F(" "));
    }

    Serial.println();

    Serial.print(F("Entry timestamp: "));

    Serial.println(session.entryTime);

    Serial.println(F("A - Cancel session"));

    Serial.println(F("B - Entry date and time"));

    Serial.println(F("C - Duration and fee"));

    Serial.println(F("D - Session selection"));

    Serial.println(F("# - Main menu"));

    Serial.println(F("-------------------------"));
}

// ======================================
// SHOW ENTRY DATE AND TIME
// ======================================

void AdminController::showSessionEntryTime() {

    ParkingSession session;

    if (!getSelectedSession(session)) {

        return;
    }

    DateTime entryDate(session.entryTime);

    char row1[LCD_COLUMNS + 1];

    char row2[LCD_COLUMNS + 1];

    snprintf(
        row1,
        sizeof(row1),
        "Date: %02u/%02u/%04u",
        (unsigned int)entryDate.day(),
        (unsigned int)entryDate.month(),
        (unsigned int)entryDate.year()
    );

    snprintf(
        row2,
        sizeof(row2),
        "Time: %02u:%02u:%02u",
        (unsigned int)entryDate.hour(),
        (unsigned int)entryDate.minute(),
        (unsigned int)entryDate.second()
    );

    display.showAdminMessage(row1, row2);

    Serial.println(F("SESSION ENTRY TIME"));

    Serial.println(row1);

    Serial.println(row2);
}

// ======================================
// SHOW CURRENT DURATION AND FEE
// ======================================

void AdminController::showSessionFee() {

    ParkingSession session;

    if (!getSelectedSession(session)) {

        return;
    }

    if (!realTimeClock.isReady()) {

        display.showAdminMessage(
            "RTC unavailable",
            "Cannot calculate"
        );

        buzzer.playSystemError();

        return;
    }

    RFIDCard card;

    card.length = session.uidLength;

    memcpy(
        card.uid,
        session.uid,
        card.length
    );

    uint32_t duration = 0;

    uint32_t fee = 0;

    if (
        !sessionManager.getSessionDetails(
            card,
            realTimeClock.getTimestamp(),
            duration,
            fee
        )
    ) {

        display.showAdminMessage(
            "Invalid session",
            "Check RTC"
        );

        buzzer.playSystemError();

        return;
    }

    uint32_t hours = duration / 3600;

    uint32_t minutes =
        (duration % 3600) / 60;

    uint32_t seconds = duration % 60;

    char row1[LCD_COLUMNS + 1];

    char row2[LCD_COLUMNS + 1];

    snprintf(
        row1,
        sizeof(row1),
        "%luh %02lum %02lus",
        (unsigned long)hours,
        (unsigned long)minutes,
        (unsigned long)seconds
    );

    snprintf(
        row2,
        sizeof(row2),
        "%lu.%02lu RON",
        (unsigned long)(fee / 100),
        (unsigned long)(fee % 100)
    );

    display.showAdminMessage(row1, row2);

    Serial.println(F("-------------------------"));

    Serial.println(F("CURRENT PARKING DETAILS"));

    Serial.print(F("Duration: "));

    Serial.println(row1);

    Serial.print(F("Estimated fee: "));

    Serial.println(row2);

    Serial.println(F("-------------------------"));
}

// ======================================
// REQUEST SESSION CANCELLATION
// ======================================

void AdminController::requestCancellation() {

    ParkingSession session;

    if (!getSelectedSession(session)) {

        return;
    }

    confirmCancellation = true;

    char row[LCD_COLUMNS + 1];

    snprintf(
        row,
        sizeof(row),
        "End session %u?",
        (unsigned int)(selectedSlot + 1)
    );

    display.showAdminMessage(
        row,
        "#:Yes D:No"
    );

    Serial.println(
        F("ADMIN: Session cancellation requested")
    );

    Serial.println(
        F("Verify that the vehicle has left")
    );

    Serial.println(
        F("Press # to confirm or D to cancel")
    );
}

// ======================================
// CANCEL SELECTED SESSION
// ======================================

void AdminController::cancelSelectedSession() {

    if (
        !isAuthenticated() ||
        !confirmCancellation
    ) {

        return;
    }

    confirmCancellation = false;

    ParkingSession session;

    if (!getSelectedSession(session)) {

        return;
    }

    // Do not modify sessions while either
    // barrier is performing an operation

    if (
        entranceGate.getState() !=
            GateState::CLOSED ||

        exitGate.getState() !=
            ExitGateState::CLOSED
    ) {

        display.showAdminMessage(
            "Cannot cancel",
            "Barriers busy"
        );

        Serial.println(
            F("ADMIN: Cancellation rejected - gates busy")
        );

        buzzer.playAccessDenied();

        return;
    }

    if (
        sessionManager.cancelSession(
            selectedSlot,
            selectedSession
        )
    ) {

        selectedSlot = 255;

        display.showAdminMessage(
            "Session removed",
            "D:Sessions"
        );

        Serial.println(
            F("ADMIN: Cancellation successful")
        );

        buzzer.playAccessGranted();

        // SESSION_CANCELLED is logged by
        // ParkingSessionManager

    } else {

        display.showAdminMessage(
            "Removal failed",
            "Select again"
        );

        buzzer.playSystemError();

        selectedSlot = 255;
    }
}

// ======================================
// SESSION MENU KEY HANDLING
// ======================================

void AdminController::handleSessionKey(
    char key
) {

    // Cancellation confirmation screen

    if (confirmCancellation) {

        if (key == '#') {

            cancelSelectedSession();

        } else if (key == 'D') {

            confirmCancellation = false;

            showSessionDetails();
        }

        return;
    }

    // Return to administrator menu

    if (key == '#') {

        showMenu();

        return;
    }

    // Return to session selection

    if (key == 'D') {

        showSessions();

        return;
    }

    // Select session

    if (
        key >= '1' &&
        key <= '4'
    ) {

        selectSession(key - '1');

        return;
    }

    // No session has been selected

    if (selectedSlot >= PARKING_CAPACITY) {

        return;
    }

    switch (key) {

        case 'A':

            requestCancellation();

            break;

        case 'B':

            showSessionEntryTime();

            break;

        case 'C':

            showSessionFee();

            break;
    }
}

// ======================================
// MAIN CONTROLLER LOGIC
// ======================================

void AdminController::update() {

    char key = keypad.getKey();

    unsigned long currentTime = millis();

    // ==================================
    // LOCKOUT TIMEOUT
    // ==================================

    if (state == AdminState::LOCKOUT) {

        if (
            currentTime - lockoutStarted >=
            ADMIN_LOCKOUT_DURATION
        ) {

            failedAttempts = 0;

            Serial.println(F("Lockout expired"));

            changeState(AdminState::LOCKED);

        } else if (
            currentTime - lockoutStarted >= 2000
        ) {

            display.setAdminMode(false);
        }

        return;
    }

    // ==================================
    // INACTIVITY TIMEOUT
    // ==================================

    if (
        state == AdminState::ENTERING_PIN ||
        state == AdminState::AUTHENTICATED
    ) {

        if (
            currentTime - lastActivity >=
            ADMIN_SESSION_TIMEOUT
        ) {

            Serial.println(
                F("Administrator inactivity timeout")
            );

            logout();

            return;
        }
    }

    if (!key) {

        return;
    }

    // ==================================
    // STATE MACHINE
    // ==================================

    switch (state) {

        case AdminState::LOCKED:

            if (key == '#') {

                clearPIN();

                changeState(
                    AdminState::ENTERING_PIN
                );
            }

            break;

        case AdminState::ENTERING_PIN:

            lastActivity = currentTime;

            if (key >= '0' && key <= '9') {

                if (pinLength < ADMIN_PIN_LENGTH) {

                    enteredPIN[pinLength] = key;

                    pinLength++;

                    enteredPIN[pinLength] = '\0';

                    printMaskedPIN();

                    showLogin();
                }
            }

            else if (key == '#') {

                if (pinLength > 0) {

                    authenticate();
                }
            }

            else if (key == '*') {

                if (pinLength > 0) {

                    clearPIN();

                    showLogin();

                    Serial.println(F("PIN cleared"));

                } else {

                    logout();
                }
            }

            break;

        case AdminState::AUTHENTICATED:

            lastActivity = currentTime;

            // Logout is available from every screen

            if (key == '*') {

                logout();

                break;
            }

            // Handle session menu separately

            if (sessionMenuActive) {

                handleSessionKey(key);

                break;
            }

            // Main administrator menu

            if (key == '#') {

                showMenu();
            }

            else if (key == 'A') {

                openEntrance();
            }

            else if (key == 'B') {

                openExit();
            }

            else if (key == 'C') {

                showStatistics();
            }

            else if (key == 'D') {

                showSessions();
            }

            break;

        case AdminState::LOCKOUT:

            break;
    }
}

// ======================================
// PUBLIC STATUS FUNCTIONS
// ======================================

bool AdminController::isAuthenticated() {

    return state == AdminState::AUTHENTICATED;
}

AdminState AdminController::getState() {

    return state;
}

uint8_t AdminController::getEnteredDigits() {

    return pinLength;
}

uint8_t AdminController::getRemainingAttempts() {

    if (failedAttempts >= ADMIN_MAX_ATTEMPTS) {

        return 0;
    }

    return ADMIN_MAX_ATTEMPTS - failedAttempts;
}