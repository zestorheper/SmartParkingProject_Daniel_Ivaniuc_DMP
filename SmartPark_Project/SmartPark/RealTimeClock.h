#ifndef REAL_TIME_CLOCK_H
#define REAL_TIME_CLOCK_H

#include <Arduino.h>
#include <RTClib.h>

class RealTimeClock {

private:

    RTC_DS3231 rtc;

    bool initialized;

    void printTwoDigits(uint8_t value);

public:

    RealTimeClock();

    bool begin();

    bool isReady();

    DateTime getDateTime();

    uint32_t getTimestamp();

    float getTemperature();

    void printDateTime();
};

#endif