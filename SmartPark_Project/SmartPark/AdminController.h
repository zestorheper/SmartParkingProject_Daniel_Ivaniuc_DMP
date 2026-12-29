#ifndef ADMIN_CONTROLLER_H
#define ADMIN_CONTROLLER_H

#include <Arduino.h>

#include "Config.h"
#include "AdminKeypad.h"
#include "Buzzer.h"
#include "Display.h"
#include "ParkingLot.h"
#include "ParkingSessionManager.h"
#include "GateController.h"
#include "ExitGateController.h"
#include "RealTimeClock.h"
class EventQueue;

enum class AdminState {

    LOCKED,
    ENTERING_PIN,
    AUTHENTICATED,
    LOCKOUT
};

class AdminController {

private:

    AdminKeypad& keypad;

    Buzzer& buzzer;

    Display& display;

    ParkingLot& parkingLot;

    ParkingSessionManager& sessionManager;

    GateController& entranceGate;

    ExitGateController& exitGate;

    RealTimeClock& realTimeClock;

    EventQueue* eventQueue = nullptr;

    // Authentication

    AdminState state;

    char enteredPIN[ADMIN_PIN_LENGTH + 1];

    uint8_t pinLength;

    uint8_t failedAttempts;

    unsigned long lastActivity;

    unsigned long lockoutStarted;

    // Session management

    bool sessionMenuActive;

    bool confirmCancellation;

    uint8_t selectedSlot;

    ParkingSession selectedSession;

    // Authentication functions

    void clearPIN();

    void authenticate();

    void logout();

    void changeState(AdminState newState);

    void printMaskedPIN();

    // Administrator screens

    void showLogin();

    void showMenu();

    void showStatistics();

    void showSessions();

    void showIncorrectPIN();

    // Manual barrier control

    void openEntrance();

    void openExit();

    // Session management functions

    void resetSessionMenu();

    void handleSessionKey(char key);

    void selectSession(uint8_t index);

    bool getSelectedSession(
        ParkingSession& session
    );

    void showSessionDetails();

    void showSessionEntryTime();

    void showSessionFee();

    void requestCancellation();

    void cancelSelectedSession();

public:

    AdminController(
        AdminKeypad& adminKeypad,
        Buzzer& sound,
        Display& lcdDisplay,
        ParkingLot& lot,
        ParkingSessionManager& manager,
        GateController& entrance,
        ExitGateController& exit,
        RealTimeClock& clock
    );

    void begin();

    void update();

    bool isAuthenticated();

    AdminState getState();

    uint8_t getEnteredDigits();

    uint8_t getRemainingAttempts();

    void setEventQueue(EventQueue& queue) {

    eventQueue = &queue;
}
};

#endif