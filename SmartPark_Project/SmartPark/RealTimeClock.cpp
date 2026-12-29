#include "RealTimeClock.h"
#include <Wire.h>

RealTimeClock::RealTimeClock() {

    initialized = false;
}

bool RealTimeClock::begin() {

    Wire.begin();

    initialized = false;

    if (!rtc.begin()) {

        Serial.println(F("ERROR: DS3231 not found"));

        return false;
    }

    if (rtc.lostPower()) {

        Serial.println(F("ERROR: RTC time is not valid"));
        Serial.println(F("Please set the RTC date and time"));

        return false;
    }

    initialized = true;

    Serial.println(F("DS3231 initialized successfully"));

    return true;
}

bool RealTimeClock::isReady() {

    return initialized;
}

DateTime RealTimeClock::getDateTime() {

    return rtc.now();
}

uint32_t RealTimeClock::getTimestamp() {

    return rtc.now().unixtime();
}

float RealTimeClock::getTemperature() {

    return rtc.getTemperature();
}

void RealTimeClock::printTwoDigits(uint8_t value) {

    if (value < 10) {
        Serial.print(F("0"));
    }

    Serial.print(value);
}

void RealTimeClock::printDateTime() {

    if (!initialized) {

        Serial.println(F("RTC unavailable"));

        return;
    }

    DateTime now = getDateTime();

    printTwoDigits(now.day());

    Serial.print(F("/"));

    printTwoDigits(now.month());

    Serial.print(F("/"));

    Serial.print(now.year());

    Serial.print(F(" "));

    printTwoDigits(now.hour());

    Serial.print(F(":"));

    printTwoDigits(now.minute());

    Serial.print(F(":"));

    printTwoDigits(now.second());
}