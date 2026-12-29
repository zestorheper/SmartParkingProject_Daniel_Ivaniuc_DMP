#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ULTRASONIC SENSOR

constexpr uint8_t ENTRANCE_TRIG_PIN = 4;
constexpr uint8_t ENTRANCE_ECHO_PIN = 5;

constexpr float VEHICLE_DETECTION_DISTANCE = 5.0;
constexpr float VEHICLE_CLEAR_DISTANCE = 6.0;

constexpr unsigned long ULTRASONIC_TIMEOUT = 30000;
constexpr unsigned long ULTRASONIC_INTERVAL = 200;

// BARRIER

constexpr uint8_t ENTRANCE_SERVO_PIN = 9;
constexpr uint8_t EXIT_SERVO_PIN = 8;

constexpr uint8_t ENTRANCE_BARRIER_CLOSED_ANGLE = 20;
constexpr uint8_t ENTRANCE_BARRIER_OPEN_ANGLE = 120;

// Exit barrier calibration

constexpr uint8_t EXIT_BARRIER_CLOSED_ANGLE = 80;
constexpr uint8_t EXIT_BARRIER_OPEN_ANGLE = 0;

constexpr unsigned long BARRIER_TEST_INTERVAL = 3000;
constexpr unsigned long BARRIER_CLOSE_DELAY = 2000;
constexpr unsigned long BARRIER_MOVEMENT_TIME = 600;

// BREAK-BEAM SENSOR

constexpr uint8_t ENTRANCE_BEAM_PIN = 2;
constexpr uint8_t EXIT_BEAM_PIN = 3;

constexpr uint8_t BEAM_BROKEN_STATE = LOW;

constexpr unsigned long BEAM_CLEAR_INTERVAL = 700;
constexpr unsigned long VEHICLE_CROSSING_TIMEOUT = 10000;

// RFID

constexpr uint8_t ENTRANCE_RFID_CS_PIN = 48;
constexpr uint8_t ENTRANCE_RFID_RST_PIN = 46;

constexpr uint8_t ENTRANCE_RFID_SCK_PIN = 35;
constexpr uint8_t ENTRANCE_RFID_MOSI_PIN = 36;
constexpr uint8_t ENTRANCE_RFID_MISO_PIN = 37;

constexpr uint8_t EXIT_RFID_CS_PIN = 53;
constexpr uint8_t EXIT_RFID_RST_PIN = 49;

constexpr unsigned long RFID_AUTH_TIMEOUT = 15000;

// PARKING SPACES

constexpr uint8_t PARKING_CAPACITY = 4;

constexpr uint8_t PARKING_IR_PINS[PARKING_CAPACITY] = {
    A0, A1, A2, A3
};

constexpr uint8_t PARKING_OCCUPIED_STATE = LOW;


constexpr uint8_t PARKING_GREEN_LED_PINS[PARKING_CAPACITY] = {
    38, 39, 40, 41
};

constexpr uint8_t PARKING_RED_LED_PINS[PARKING_CAPACITY] = {
    42, 43, 44, 45
};

// ======================================
// LCD DISPLAY
// ======================================

constexpr uint8_t LCD_ADDRESS = 0x27;
constexpr uint8_t LCD_COLUMNS = 16;
constexpr uint8_t LCD_ROWS = 2;
constexpr uint8_t EXIT_TRIG_PIN = 6;
constexpr uint8_t EXIT_ECHO_PIN = 7;


// ======================================
// PARKING FEE CONFIGURATION
// ======================================

constexpr uint32_t PARKING_HOURLY_RATE = 500;




// ======================================
// BUZZER CONFIGURATION
// ======================================

constexpr uint8_t BUZZER_PIN = 10;

constexpr uint16_t BUZZER_SUCCESS_FREQUENCY = 2000;
constexpr uint16_t BUZZER_ERROR_FREQUENCY = 500;

constexpr unsigned long BUZZER_SHORT_DURATION = 150;
constexpr unsigned long BUZZER_LONG_DURATION = 800;
constexpr unsigned long BUZZER_PAUSE_DURATION = 100;

// ======================================
// ADMINISTRATOR KEYPAD CONFIGURATION
// ======================================

constexpr uint8_t KEYPAD_ROWS = 4;
constexpr uint8_t KEYPAD_COLUMNS = 4;

constexpr uint8_t KEYPAD_ROW_PINS[KEYPAD_ROWS] = {
    30, 31, 32, 33
};

constexpr uint8_t KEYPAD_COLUMN_PINS[KEYPAD_COLUMNS] = {
    26, 27, 28, 29
};

// ======================================
// ADMINISTRATOR AUTHENTICATION
// ======================================

constexpr char ADMIN_PIN[] = "1234";

constexpr uint8_t ADMIN_PIN_LENGTH = 4;

constexpr unsigned long ADMIN_SESSION_TIMEOUT = 30000;

constexpr unsigned long ADMIN_LOCKOUT_DURATION = 30000;

constexpr uint8_t ADMIN_MAX_ATTEMPTS = 3;

// ======================================
// MICROSD CONFIGURATION
// ======================================

constexpr uint8_t SD_CS_PIN = 47;

constexpr uint8_t SD_SCK_PIN = 22;
constexpr uint8_t SD_MOSI_PIN = 23;
constexpr uint8_t SD_MISO_PIN = 24;

constexpr char SD_TEST_FILE[] = "TEST.TXT";

constexpr char SD_EVENTS_FILE[] = "EVENTS.CSV";

constexpr char SD_HISTORY_FILE[] = "HISTORY.CSV";

constexpr char SD_SESSIONS_FILE[] = "SESSIONS.CSV";

constexpr char SD_SESSIONS_BACKUP_FILE[] = "SESSBAK.CSV";


#endif