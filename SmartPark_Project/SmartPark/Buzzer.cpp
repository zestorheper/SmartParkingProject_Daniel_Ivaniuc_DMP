#include "Buzzer.h"
#include "Config.h"

// ======================================
// CONSTRUCTOR
// ======================================

Buzzer::Buzzer(uint8_t pin) {

    buzzerPin = pin;

    queueHead = 0;
    queueTail = 0;
    queueCount = 0;

    currentPattern = nullptr;

    patternLength = 0;
    currentNote = 0;

    noteStarted = 0;
}

// ======================================
// INITIALIZATION
// ======================================

void Buzzer::begin() {

    pinMode(buzzerPin, OUTPUT);

    noTone(buzzerPin);

    digitalWrite(buzzerPin, LOW);

    queueHead = 0;
    queueTail = 0;
    queueCount = 0;

    currentPattern = nullptr;

    patternLength = 0;
    currentNote = 0;
}

// ======================================
// SOUND QUEUE
// ======================================

void Buzzer::enqueue(Sound sound) {

    if (queueCount >= QUEUE_SIZE) {

        return;
    }

    soundQueue[queueTail] = sound;

    queueTail = (queueTail + 1) % QUEUE_SIZE;

    queueCount++;
}

// ======================================
// START SOUND PATTERN
// ======================================

void Buzzer::startPattern(
    const Note* pattern,
    uint8_t length
) {

    currentPattern = pattern;

    patternLength = length;

    currentNote = 0;

    startCurrentNote();
}

// ======================================
// START CURRENT NOTE
// ======================================

void Buzzer::startCurrentNote() {

    noteStarted = millis();

    Note note = currentPattern[currentNote];

    if (note.frequency == 0) {

        noTone(buzzerPin);

    } else {

        tone(
            buzzerPin,
            note.frequency,
            note.duration
        );
    }
}

// ======================================
// SOUND PATTERNS
// ======================================

void Buzzer::startNextSound() {

    if (queueCount == 0) {

        return;
    }

    Sound sound = soundQueue[queueHead];

    queueHead = (queueHead + 1) % QUEUE_SIZE;

    queueCount--;

    static const Note accessGranted[] = {

        {BUZZER_SUCCESS_FREQUENCY,
         BUZZER_SHORT_DURATION}
    };

    static const Note accessDenied[] = {

        {BUZZER_ERROR_FREQUENCY,
         BUZZER_SHORT_DURATION},

        {0, BUZZER_PAUSE_DURATION},

        {BUZZER_ERROR_FREQUENCY,
         BUZZER_SHORT_DURATION}
    };

    static const Note parkingFull[] = {

        {BUZZER_ERROR_FREQUENCY,
         BUZZER_SHORT_DURATION},

        {0, BUZZER_PAUSE_DURATION},

        {BUZZER_ERROR_FREQUENCY,
         BUZZER_SHORT_DURATION},

        {0, BUZZER_PAUSE_DURATION},

        {BUZZER_ERROR_FREQUENCY,
         BUZZER_SHORT_DURATION}
    };

    static const Note systemError[] = {

        {BUZZER_ERROR_FREQUENCY,
         BUZZER_LONG_DURATION}
    };

    static const Note paymentApproved[] = {

        {1500, 150},

        {0, 100},

        {2500, 200}
    };

    static const Note adminAuthenticated[] = {

        {BUZZER_SUCCESS_FREQUENCY, 100},

        {0, 100},

        {BUZZER_SUCCESS_FREQUENCY, 100}
    };

    switch (sound) {

        case Sound::ACCESS_GRANTED:

            startPattern(accessGranted, 1);

            break;

        case Sound::ACCESS_DENIED:

            startPattern(accessDenied, 3);

            break;

        case Sound::PARKING_FULL:

            startPattern(parkingFull, 5);

            break;

        case Sound::SYSTEM_ERROR:

            startPattern(systemError, 1);

            break;

        case Sound::PAYMENT_APPROVED:

            startPattern(paymentApproved, 3);

            break;

        case Sound::ADMIN_AUTHENTICATED:

            startPattern(adminAuthenticated, 3);

            break;
    }
}

// ======================================
// NON-BLOCKING UPDATE
// ======================================

void Buzzer::update() {

    if (currentPattern == nullptr) {

        startNextSound();

        return;
    }

    unsigned long currentTime = millis();

    if (
        currentTime - noteStarted >=
        currentPattern[currentNote].duration
    ) {

        noTone(buzzerPin);

        currentNote++;

        if (currentNote >= patternLength) {

            currentPattern = nullptr;

            patternLength = 0;

            currentNote = 0;

        } else {

            startCurrentNote();
        }
    }
}

// ======================================
// PUBLIC SOUND FUNCTIONS
// ======================================

void Buzzer::playAccessGranted() {

    enqueue(Sound::ACCESS_GRANTED);
}

void Buzzer::playAccessDenied() {

    enqueue(Sound::ACCESS_DENIED);
}

void Buzzer::playParkingFull() {

    enqueue(Sound::PARKING_FULL);
}

void Buzzer::playSystemError() {

    enqueue(Sound::SYSTEM_ERROR);
}

void Buzzer::playPaymentApproved() {

    enqueue(Sound::PAYMENT_APPROVED);
}

void Buzzer::playAdminAuthenticated() {

    enqueue(Sound::ADMIN_AUTHENTICATED);
}

bool Buzzer::isPlaying() {

    return currentPattern != nullptr ||
           queueCount > 0;
}