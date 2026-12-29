#ifndef EVENT_QUEUE_H
#define EVENT_QUEUE_H

#include <Arduino.h>

#include "EventLogger.h"
#include "RealTimeClock.h"
#include "RFIDReader.h"

class EventQueue {

private:

    enum class RecordType {

        GENERAL_EVENT,
        VEHICLE_ENTRY,
        VEHICLE_EXIT
    };

    struct Record {

        RecordType type;

        uint32_t timestamp;

        RFIDCard card;

        bool hasCard;

        uint32_t duration;

        uint32_t fee;

        const char* event;

        const char* details;
    };

    static constexpr uint8_t QUEUE_SIZE = 12;

    EventLogger& logger;

    RealTimeClock& realTimeClock;

    Record records[QUEUE_SIZE];

    uint8_t head;

    uint8_t tail;

    uint8_t count;

    uint32_t droppedEvents;

    uint32_t failedWrites;

    bool enqueue(const Record& record);

public:

    EventQueue(
        EventLogger& eventLogger,
        RealTimeClock& clock
    );

    void begin();

    void update();

    bool queueEvent(
        const char* event,
        const RFIDCard* card = nullptr,
        const char* details = ""
    );

    bool queueEntry(
        const RFIDCard& card,
        uint32_t entryTime
    );

    bool queueExit(
        const RFIDCard& card,
        uint32_t exitTime,
        uint32_t duration,
        uint32_t fee
    );

    uint8_t getPendingCount();

    uint32_t getDroppedEvents();

    uint32_t getFailedWrites();
};

#endif