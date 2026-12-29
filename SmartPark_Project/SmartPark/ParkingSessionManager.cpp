#include "ParkingSessionManager.h"
#include <string.h>
#include <string.h>
#include "EventQueue.h"
#include "SessionStorage.h"

ParkingSessionManager::ParkingSessionManager() {

    memset(sessions, 0, sizeof(sessions));
}

void ParkingSessionManager::begin() {

    memset(sessions, 0, sizeof(sessions));
}

int ParkingSessionManager::findSession(
    const RFIDCard& card
) {

    for (uint8_t i = 0; i < PARKING_CAPACITY; i++) {

        if (!sessions[i].active) {
            continue;
        }

        if (sessions[i].uidLength != card.length) {
            continue;
        }

        if (
            memcmp(
                sessions[i].uid,
                card.uid,
                card.length
            ) == 0
        ) {
            return i;
        }
    }

    return -1;
}

int ParkingSessionManager::findFreeSession() {

    for (uint8_t i = 0; i < PARKING_CAPACITY; i++) {

        if (!sessions[i].active) {
            return i;
        }
    }

    return -1;
}

bool ParkingSessionManager::hasActiveSession(
    const RFIDCard& card
) {

    return findSession(card) != -1;
}

bool ParkingSessionManager::startSession(
    const RFIDCard& card,
    uint32_t entryTime
) {

    if (
        card.length == 0 ||
        card.length > sizeof(sessions[0].uid)
    ) {

        Serial.println(F("ERROR: Invalid UID"));

        return false;
    }

    if (hasActiveSession(card)) {

        Serial.println(F("ERROR: Card already inside"));

        return false;
    }

    int index = findFreeSession();

    if (index == -1) {

        Serial.println(F("ERROR: No available sessions"));

        return false;
    }

    sessions[index].uidLength = card.length;

    memcpy(
        sessions[index].uid,
        card.uid,
        card.length
    );

    sessions[index].entryTime = entryTime;

    sessions[index].active = true;

    markSessionsDirty();

    Serial.println(F("Parking session started"));

    if (eventQueue != nullptr) {

    eventQueue->queueEntry(
        card,
        entryTime
    );
}

    return true;
}

bool ParkingSessionManager::endSession(
    const RFIDCard& card,
    uint32_t exitTime,
    uint32_t& duration,
    uint32_t& fee
) {

    int index = findSession(card);

    if (index == -1) {

        Serial.println(F("ERROR: No active session"));

        return false;
    }

    if (exitTime < sessions[index].entryTime) {

        Serial.println(F("ERROR: Invalid exit timestamp"));

        return false;
    }

    duration = exitTime - sessions[index].entryTime;

    fee = calculateFee(duration);

    sessions[index].active = false;

    markSessionsDirty();

    Serial.println(F("Parking session completed"));

    if (eventQueue != nullptr) {

    eventQueue->queueExit(
        card,
        exitTime,
        duration,
        fee
    );
    }

    return true;
}

uint8_t ParkingSessionManager::getActiveSessionCount() {

    uint8_t count = 0;

    for (uint8_t i = 0; i < PARKING_CAPACITY; i++) {

        if (sessions[i].active) {
            count++;
        }
    }

    return count;
}

uint8_t ParkingSessionManager::getAvailableSessions() {

    return PARKING_CAPACITY - getActiveSessionCount();
}

uint32_t ParkingSessionManager::calculateFee(
    uint32_t duration
) {

    uint32_t hours = duration / 3600;

    if (duration % 3600 != 0) {
        hours++;
    }

    // Minimum charge: one hour

    if (hours == 0) {
        hours = 1;
    }

    return hours * PARKING_HOURLY_RATE;
}

void ParkingSessionManager::printSessions() {

    Serial.println(F("-------------------------"));

    Serial.println(F("PARKING SESSIONS"));

    for (uint8_t i = 0; i < PARKING_CAPACITY; i++) {

        Serial.print(F("Session "));
        Serial.print(i + 1);
        Serial.print(F(": "));

        if (!sessions[i].active) {

            Serial.println(F("AVAILABLE"));

            continue;
        }

        for (
            uint8_t j = 0;
            j < sessions[i].uidLength;
            j++
        ) {

            if (sessions[i].uid[j] < 0x10) {
                Serial.print(F("0"));
            }

            Serial.print(sessions[i].uid[j], HEX);
            Serial.print(F(" "));
        }

        Serial.print(F("| Entry timestamp: "));

        Serial.println(sessions[i].entryTime);
    }

    Serial.print(F("Active sessions: "));
    Serial.println(getActiveSessionCount());

    Serial.print(F("Available sessions: "));
    Serial.println(getAvailableSessions());

    Serial.println(F("-------------------------"));
}

bool ParkingSessionManager::getSessionDetails(
    const RFIDCard& card,
    uint32_t exitTime,
    uint32_t& duration,
    uint32_t& fee
) {

    if (
        card.length == 0 ||
        card.length > sizeof(sessions[0].uid)
    ) {
        return false;
    }

    int index = findSession(card);

    if (index == -1) {

        return false;
    }

    if (exitTime < sessions[index].entryTime) {

        return false;
    }

    duration = exitTime - sessions[index].entryTime;

    fee = calculateFee(duration);

    return true;
}


// ======================================
// GET INDIVIDUAL PARKING SESSION
// ======================================

bool ParkingSessionManager::getSession(
    uint8_t index,
    ParkingSession& session
) {

    if (index >= PARKING_CAPACITY) {

        return false;
    }

    if (!sessions[index].active) {

        return false;
    }

    session = sessions[index];

    return true;
}

// ======================================
// ADMINISTRATOR SESSION CANCELLATION
// ======================================

bool ParkingSessionManager::cancelSession(
    uint8_t index,
    const ParkingSession& expectedSession
) {

    if (index >= PARKING_CAPACITY) {

        return false;
    }

    ParkingSession& session = sessions[index];

    if (!session.active) {

        return false;
    }

    if (
        session.uidLength == 0 ||
        session.uidLength > sizeof(session.uid) ||
        session.uidLength != expectedSession.uidLength ||
        session.entryTime != expectedSession.entryTime
    ) {

        return false;
    }

    if (
        memcmp(
            session.uid,
            expectedSession.uid,
            session.uidLength
        ) != 0
    ) {

        return false;
    }

    // Save RFID information before clearing session

    RFIDCard cancelledCard = {};

    cancelledCard.length = session.uidLength;

    memcpy(
        cancelledCard.uid,
        session.uid,
        cancelledCard.length
    );

    Serial.print(F("ADMIN: Cancelling session "));

    Serial.println(index + 1);

    // Clear the session

    memset(
        &sessions[index],
        0,
        sizeof(ParkingSession)
    );

    markSessionsDirty();

    Serial.println(
        F("ADMIN: Parking session cancelled")
    );

    // Queue cancellation event

    if (eventQueue != nullptr) {

        eventQueue->queueEvent(
            "SESSION_CANCELLED",
            &cancelledCard,
            "ADMIN"
        );
    }

    printSessions();

    return true;
}

// ======================================
// INITIALIZE PERSISTENT STORAGE
// ======================================

// ======================================
// INITIALIZE PERSISTENT STORAGE
// ======================================

bool ParkingSessionManager::beginPersistence(
    SessionStorage& storage,
    uint32_t currentTimestamp
) {

    persistentStorage = &storage;

    persistenceInitialized = false;

    sessionsDirty = false;

    retryPending = false;

    failedSessionWrites = 0;

    lastSaveAttempt = 0;

    recoveryReviewPending = false;

    memset(
        recoverySessions,
        0,
        sizeof(recoverySessions)
    );

    if (currentTimestamp == 0) {

        Serial.println(
            F("ERROR: Cannot initialize persistence without RTC")
        );

        return false;
    }

    ParkingSession recoveredSessions[
        PARKING_CAPACITY
    ] = {};

    SessionLoadResult result =
        persistentStorage->load(
            recoveredSessions
        );

    // ==================================
    // STORAGE OR SNAPSHOT ERROR
    // ==================================

    if (result == SessionLoadResult::ERROR) {

        Serial.println(
            F("ERROR: Cannot initialize session persistence")
        );

        return false;
    }

    // ==================================
    // VALIDATE RECOVERED TIMESTAMPS
    // ==================================

    for (
        uint8_t i = 0;
        i < PARKING_CAPACITY;
        i++
    ) {

        if (
            recoveredSessions[i].active &&
            recoveredSessions[i].entryTime >
                currentTimestamp
        ) {

            Serial.println(
                F("ERROR: Recovered entry timestamp is in the future")
            );

            return false;
        }
    }

    // ==================================
    // RECOVERY REQUIRES REVIEW
    // ==================================

    if (
        result == SessionLoadResult::LOADED &&
        persistentStorage->needsReview()
    ) {

        memcpy(
            recoverySessions,
            recoveredSessions,
            sizeof(recoverySessions)
        );

        recoveryReviewPending = true;

        Serial.println(
            F("WARNING: Recovered sessions require administrator review")
        );

        Serial.println(
            F("Automatic vehicle admissions disabled")
        );

        Serial.println(
            F("Recovered sessions have not been activated")
        );

        Serial.println(
            F("Authenticate using the administrator keypad")
        );

        Serial.println(
            F("Send R through Serial Monitor to review sessions")
        );

        return false;
    }

    // ==================================
    // FIRST STARTUP
    // ==================================

    if (result == SessionLoadResult::NO_FILES) {

        if (
            !persistentStorage->save(
                recoveredSessions
            )
        ) {

            Serial.println(
                F("ERROR: Cannot create initial session snapshot")
            );

            failedSessionWrites++;

            return false;
        }

        Serial.println(
            F("Initial empty session snapshot created")
        );
    }

    // ==================================
    // ACTIVATE RECOVERED SESSIONS
    // ==================================

    memcpy(
        sessions,
        recoveredSessions,
        sizeof(sessions)
    );

    persistenceInitialized = true;

    Serial.println(
        F("Session persistence initialized successfully")
    );

    Serial.print(
        F("Recovered active sessions: ")
    );

    Serial.println(
        getActiveSessionCount()
    );

    printSessions();

    return true;
}


// ======================================
// MARK SESSION DATA AS MODIFIED
// ======================================

void ParkingSessionManager::markSessionsDirty() {

    if (persistentStorage == nullptr) {

        return;
    }

    sessionsDirty = true;

    Serial.println(
        F("Session snapshot update pending")
    );
}

// ======================================
// SAVE PENDING SESSION CHANGES
// ======================================

void ParkingSessionManager::flushPendingSessions() {

    if (
        persistentStorage == nullptr ||
        !persistenceInitialized ||
        !sessionsDirty
    ) {

        return;
    }

    // Avoid continuous retries after a failure

    if (
        retryPending &&
        millis() - lastSaveAttempt <
            SESSION_SAVE_RETRY_INTERVAL
    ) {

        return;
    }

    Serial.println(
        F("Saving active parking sessions...")
    );

    bool success =
        persistentStorage->save(sessions);

    lastSaveAttempt = millis();

    if (success) {

        sessionsDirty = false;

        retryPending = false;

        Serial.println(
            F("Active parking sessions saved successfully")
        );

    } else {

        failedSessionWrites++;

        // Record one error per failure episode

        if (
            !retryPending &&
            eventQueue != nullptr
        ) {

            eventQueue->queueEvent(
                "SYSTEM_ERROR",
                nullptr,
                "SESSION_SAVE_FAILED"
            );
        }

        retryPending = true;

        Serial.println(
            F("ERROR: Active session save failed")
        );

        Serial.println(
            F("New vehicle admissions temporarily disabled")
        );
    }
}

// ======================================
// PERSISTENCE STATUS
// ======================================

bool ParkingSessionManager::hasUnsavedChanges() {

    return sessionsDirty;
}

bool ParkingSessionManager::isPersistenceReady() {

    // Support previous independent tests
    // without persistent storage

    if (persistentStorage == nullptr) {

        return true;
    }

    return persistenceInitialized &&
           !sessionsDirty;
}

bool ParkingSessionManager::isPersistenceInitialized() {

    return persistenceInitialized;
}

uint32_t ParkingSessionManager::getFailedSessionWrites() {

    return failedSessionWrites;
}

// ======================================
// CHECK RECOVERY REVIEW STATUS
// ======================================

bool ParkingSessionManager::requiresRecoveryReview() const {

    return recoveryReviewPending;
}


// ======================================
// PRINT RECOVERED SESSIONS FOR REVIEW
// ======================================

void ParkingSessionManager::printRecoveryReview() {

    if (!recoveryReviewPending) {

        Serial.println(
            F("No recovery review required")
        );

        return;
    }

    Serial.println(F("================================"));

    Serial.println(
        F("SESSION RECOVERY REVIEW")
    );

    Serial.println(F("================================"));

    uint8_t activeCount = 0;

    for (
        uint8_t i = 0;
        i < PARKING_CAPACITY;
        i++
    ) {

        Serial.print(F("Session "));

        Serial.print(i + 1);

        Serial.print(F(": "));

        const ParkingSession& session =
            recoverySessions[i];

        if (!session.active) {

            Serial.println(F("AVAILABLE"));

            continue;
        }

        activeCount++;

        // Print RFID UID

        for (
            uint8_t j = 0;
            j < session.uidLength;
            j++
        ) {

            if (session.uid[j] < 0x10) {

                Serial.print('0');
            }

            Serial.print(
                session.uid[j],
                HEX
            );

            Serial.print(' ');
        }

        Serial.println();

        // Print original entry timestamp

        Serial.print(
            F("Entry timestamp: ")
        );

        Serial.println(
            session.entryTime
        );

        DateTime entryDate(
            session.entryTime
        );

        Serial.print(F("Entry date: "));

        Serial.print(entryDate.day());

        Serial.print('/');

        Serial.print(entryDate.month());

        Serial.print('/');

        Serial.println(entryDate.year());

        Serial.print(F("Entry time: "));

        Serial.print(entryDate.hour());

        Serial.print(':');

        Serial.print(entryDate.minute());

        Serial.print(':');

        Serial.println(entryDate.second());

        Serial.println(F("-------------------------"));
    }

    Serial.print(
        F("Recovered active sessions: ")
    );

    Serial.println(activeCount);

    Serial.println(F("================================"));

    Serial.println(
        F("WARNING: Recovered information may be outdated")
    );

    Serial.println(
        F("Compare recovered sessions with actual vehicles")
    );

    Serial.println(
        F("Check EVENTS.CSV and HISTORY.CSV if necessary")
    );

    Serial.println(
        F("Y - Approve recovered sessions")
    );

    Serial.println(
        F("N - Cancel review without changes")
    );

    Serial.println(F("================================"));
}

// ======================================
// APPROVE RECOVERED PARKING SESSIONS
// ======================================

bool ParkingSessionManager::approveRecovery(
    uint32_t currentTimestamp
) {

    if (
        !recoveryReviewPending ||
        persistentStorage == nullptr
    ) {

        Serial.println(
            F("ERROR: No pending recovery review")
        );

        return false;
    }

    if (currentTimestamp == 0) {

        Serial.println(
            F("ERROR: RTC unavailable")
        );

        return false;
    }

    // Validate timestamps again

    for (
        uint8_t i = 0;
        i < PARKING_CAPACITY;
        i++
    ) {

        if (
            recoverySessions[i].active &&
            recoverySessions[i].entryTime >
                currentTimestamp
        ) {

            Serial.println(
                F("ERROR: Invalid recovered entry timestamp")
            );

            return false;
        }
    }

    Serial.println(
        F("Saving approved recovery snapshot...")
    );

    // Save recovered sessions before activating them

    if (
        !persistentStorage->save(
            recoverySessions
        )
    ) {

        failedSessionWrites++;

        Serial.println(
            F("ERROR: Recovery snapshot save failed")
        );

        Serial.println(
            F("Automatic admissions remain disabled")
        );

        return false;
    }

    // Activate the recovered sessions

    memcpy(
        sessions,
        recoverySessions,
        sizeof(sessions)
    );

    // Clear temporary recovery data

    memset(
        recoverySessions,
        0,
        sizeof(recoverySessions)
    );

    recoveryReviewPending = false;

    persistenceInitialized = true;

    sessionsDirty = false;

    retryPending = false;

    Serial.println(
        F("SUCCESS: Session recovery approved")
    );

    Serial.println(
        F("Persistent session storage restored")
    );

    Serial.println(
        F("Normal parking operation can resume")
    );

    // Log administrator-approved recovery

    if (eventQueue != nullptr) {

        eventQueue->queueEvent(
            "RECOVERY_APPROVED",
            nullptr,
            "ADMIN"
        );
    }

    printSessions();

    return true;
}


