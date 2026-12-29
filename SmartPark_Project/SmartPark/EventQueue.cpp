#include "EventQueue.h"

// ======================================
// CONSTRUCTOR
// ======================================

EventQueue::EventQueue(
    EventLogger& eventLogger,
    RealTimeClock& clock
)
    : logger(eventLogger),
      realTimeClock(clock)
{
    head = 0;
    tail = 0;
    count = 0;

    droppedEvents = 0;
    failedWrites = 0;
}

// ======================================
// INITIALIZATION
// ======================================

void EventQueue::begin() {

    head = 0;
    tail = 0;
    count = 0;

    droppedEvents = 0;
    failedWrites = 0;
}

// ======================================
// ADD RECORD TO QUEUE
// ======================================

bool EventQueue::enqueue(
    const Record& record
) {

    if (!logger.isReady()) {

        droppedEvents++;

        Serial.println(
            F("WARNING: Logger unavailable")
        );

        return false;
    }

    if (count >= QUEUE_SIZE) {

        droppedEvents++;

        Serial.println(
            F("WARNING: Event queue full")
        );

        return false;
    }

    records[tail] = record;

    tail = (tail + 1) % QUEUE_SIZE;

    count++;

    return true;
}

// ======================================
// QUEUE GENERAL EVENT
// ======================================

bool EventQueue::queueEvent(
    const char* event,
    const RFIDCard* card,
    const char* details
) {

    Record record = {};

    record.type = RecordType::GENERAL_EVENT;

    record.timestamp = 0;

    if (realTimeClock.isReady()) {

        record.timestamp =
            realTimeClock.getTimestamp();
    }

    record.event = event;

    record.details = details;

    record.hasCard = card != nullptr;

    if (card != nullptr) {

        if (
            card->length == 0 ||
            card->length > sizeof(card->uid)
        ) {

            return false;
        }

        record.card = *card;
    }

    return enqueue(record);
}

// ======================================
// QUEUE VEHICLE ENTRY
// ======================================

bool EventQueue::queueEntry(
    const RFIDCard& card,
    uint32_t entryTime
) {

    Record record = {};

    record.type = RecordType::VEHICLE_ENTRY;

    record.timestamp = entryTime;

    record.card = card;

    record.hasCard = true;

    return enqueue(record);
}

// ======================================
// QUEUE VEHICLE EXIT
// ======================================

bool EventQueue::queueExit(
    const RFIDCard& card,
    uint32_t exitTime,
    uint32_t duration,
    uint32_t fee
) {

    Record record = {};

    record.type = RecordType::VEHICLE_EXIT;

    record.timestamp = exitTime;

    record.card = card;

    record.hasCard = true;

    record.duration = duration;

    record.fee = fee;

    return enqueue(record);
}

// ======================================
// PROCESS ONE QUEUED EVENT
// ======================================

void EventQueue::update() {

    if (count == 0) {

        return;
    }

    Record record = records[head];

    head = (head + 1) % QUEUE_SIZE;

    count--;

    bool success = false;

    switch (record.type) {

        case RecordType::GENERAL_EVENT:

            success = logger.logEventAt(
                record.timestamp,
                record.event,
                record.hasCard ?
                    &record.card : nullptr,
                record.details
            );

            break;

        case RecordType::VEHICLE_ENTRY:

            success = logger.logEntry(
                record.card,
                record.timestamp
            );

            break;

        case RecordType::VEHICLE_EXIT:

            success = logger.logExit(
                record.card,
                record.timestamp,
                record.duration,
                record.fee
            );

            break;
    }

    if (!success) {

        failedWrites++;

        Serial.println(
            F("ERROR: Queued event logging failed")
        );
    }
}

// ======================================
// QUEUE STATUS
// ======================================

uint8_t EventQueue::getPendingCount() {

    return count;
}

uint32_t EventQueue::getDroppedEvents() {

    return droppedEvents;
}

uint32_t EventQueue::getFailedWrites() {

    return failedWrites;
}