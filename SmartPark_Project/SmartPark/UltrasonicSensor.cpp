#include "UltrasonicSensor.h"
#include "Config.h"

UltrasonicSensor::UltrasonicSensor(
    uint8_t trig,
    uint8_t echo
) {
    trigPin = trig;
    echoPin = echo;
}

void UltrasonicSensor::begin() {
    pinMode(trigPin, OUTPUT);
    pinMode(echoPin, INPUT);

    digitalWrite(trigPin, LOW);
}

float UltrasonicSensor::readDistance() {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);

    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);

    digitalWrite(trigPin, LOW);

    unsigned long duration = pulseIn(
        echoPin,
        HIGH,
        ULTRASONIC_TIMEOUT
    );

    if (duration == 0) {
        return -1.0;
    }

    float distance = duration * 0.0343 / 2.0;

    if (distance < 2.0 || distance > 400.0) {
        return -1.0;
    }

    return distance;
}

bool UltrasonicSensor::isVehicleDetected(float threshold) {
    float distance = readDistance();

    return distance >= 0 && distance <= threshold;
}