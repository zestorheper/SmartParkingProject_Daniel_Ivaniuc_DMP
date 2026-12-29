#ifndef PARKING_SESSION_MANAGER_H
#define PARKING_SESSION_MANAGER_H

#include <Arduino.h>

#include "Config.h"
#include "ParkingSession.h"
#include "RFIDReader.h"
class EventQueue;
class SessionStorage;


class ParkingSessionManager {

private:

    ParkingSession sessions[PARKING_CAPACITY];

    int findSession(const RFIDCard& card);

    int findFreeSession();

    EventQueue* eventQueue = nullptr;

    // Persistent session storage

SessionStorage* persistentStorage = nullptr;

bool persistenceInitialized = false;

bool sessionsDirty = false;

bool retryPending = false;

unsigned long lastSaveAttempt = 0;

uint32_t failedSessionWrites = 0;

static constexpr unsigned long
    SESSION_SAVE_RETRY_INTERVAL = 2000;

void markSessionsDirty();

// ======================================
// SESSION RECOVERY REVIEW
// ======================================

ParkingSession recoverySessions[
    PARKING_CAPACITY
] = {};

bool recoveryReviewPending = false;

public:

    ParkingSessionManager();

    void begin();

    bool startSession(
        const RFIDCard& card,
        uint32_t entryTime
    );

    bool endSession(
        const RFIDCard& card,
        uint32_t exitTime,
        uint32_t& duration,
        uint32_t& fee
    );

    bool hasActiveSession(const RFIDCard& card);

    uint8_t getActiveSessionCount();

    uint8_t getAvailableSessions();

    uint32_t calculateFee(uint32_t duration);

    void printSessions();

    bool getSessionDetails(
    const RFIDCard& card,
    uint32_t exitTime,
    uint32_t& duration,
    uint32_t& fee
);

bool getSession(
    uint8_t index,
    ParkingSession& session
);

bool cancelSession(
    uint8_t index,
    const ParkingSession& expectedSession
);

void setEventQueue(EventQueue& queue) {

    eventQueue = &queue;
}

bool beginPersistence(
    SessionStorage& storage,
    uint32_t currentTimestamp
);

void flushPendingSessions();

bool hasUnsavedChanges();

bool isPersistenceReady();

bool isPersistenceInitialized();

uint32_t getFailedSessionWrites();

bool requiresRecoveryReview() const;

void printRecoveryReview();

bool approveRecovery(
    uint32_t currentTimestamp
);


};

#endif