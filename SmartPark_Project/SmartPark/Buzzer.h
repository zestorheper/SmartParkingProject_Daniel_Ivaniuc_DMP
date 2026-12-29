#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

class Buzzer {

private:

    enum class Sound {
        ACCESS_GRANTED,
        ACCESS_DENIED,
        PARKING_FULL,
        SYSTEM_ERROR,
        PAYMENT_APPROVED,
        ADMIN_AUTHENTICATED
    };

    struct Note {

        uint16_t frequency;

        unsigned long duration;
    };

    uint8_t buzzerPin;

    static constexpr uint8_t QUEUE_SIZE = 8;

    Sound soundQueue[QUEUE_SIZE];

    uint8_t queueHead;
    uint8_t queueTail;
    uint8_t queueCount;

    const Note* currentPattern;

    uint8_t patternLength;
    uint8_t currentNote;

    unsigned long noteStarted;

    void enqueue(Sound sound);

    void startNextSound();

    void startPattern(
        const Note* pattern,
        uint8_t length
    );

    void startCurrentNote();

public:

    Buzzer(uint8_t pin);

    void begin();

    void update();

    void playAccessGranted();

    void playAccessDenied();

    void playParkingFull();

    void playSystemError();

    void playPaymentApproved();

    void playAdminAuthenticated();

    bool isPlaying();
};

#endif