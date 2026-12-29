#include <WiFi.h>
#include <WebServer.h>
#include "Dashboard.h"
#include "SmartParkLink.h"

// ======================================
// WIFI CONFIGURATION
// ======================================

const char* ssid = "WiFiet2";

const char* password = "nelu069182320";

// ======================================
// UART CONFIGURATION
// ======================================

constexpr uint8_t RX_PIN = 16;

constexpr uint8_t TX_PIN = 17;

// ======================================
// COMMUNICATION
// ======================================

SmartParkLink megaLink(Serial2);

ParkingStatusMessage parkingStatus = {};

unsigned long lastStatusReceived = 0;

bool communicationOnline = false;

// ======================================
// WIFI STATUS
// ======================================

bool wifiOnline = false;

unsigned long lastWiFiAttempt = 0;

constexpr unsigned long WIFI_RETRY_INTERVAL = 15000;

// ======================================
// HTTP WEB SERVER
// ======================================

WebServer server(80);

bool webServerStarted = false;

// ======================================
// SYSTEM HEALTH TELEMETRY
// ======================================

SystemHealthMessage systemHealth = {};

unsigned long lastHealthReceived = 0;

bool healthOnline = false;

// ======================================
// SERVE SMARTPARK DASHBOARD
// ======================================

void handleRoot() {

    server.sendHeader(
        "Cache-Control",
        "no-store"
    );

    server.send_P(
        200,
        "text/html; charset=utf-8",
        DASHBOARD_HTML
    );
}

// ======================================
// HANDLE PARKING STATUS REQUEST
// ======================================

void handleParkingStatus() {

    server.sendHeader(
        "Cache-Control",
        "no-store"
    );

    // Do not report outdated parking data
    // when the Arduino Mega is offline.

    if (!communicationOnline) {

        server.send(
            503,
            "application/json",
            "{\"megaOnline\":false,\"parking\":null}"
        );

        return;
    }

    String json = "{";

    json += "\"megaOnline\":true,";

    json += "\"sequence\":";

    json += String(parkingStatus.sequence);

    json += ",";

    json += "\"capacity\":4,";

    json += "\"availableSpaces\":";

    json += String(parkingStatus.availableSpaces);

    json += ",";

    json += "\"activeSessions\":";

    json += String(parkingStatus.activeSessions);

    json += ",";

    json += "\"parkingSpaces\":[";

    for (uint8_t i = 0; i < 4; i++) {

        bool occupied =
            parkingStatus.occupiedMask & (1 << i);

        json += "{";

        json += "\"id\":";

        json += String(i + 1);

        json += ",";

        json += "\"occupied\":";

        json += occupied ? "true" : "false";

        json += "}";

        if (i < 3) {

            json += ",";
        }
    }

    json += "]";

    json += "}";

    server.send(
        200,
        "application/json",
        json
    );
}

// ======================================
// ADD HEALTH FLAG TO JSON
// ======================================

void appendHealthFlag(
    String& json,
    const char* name,
    uint8_t bit
) {

    json += ",\"";

    json += name;

    json += "\":";

    bool enabled =
        systemHealth.healthMask & (1 << bit);

    json += enabled ? "true" : "false";
}

// ======================================
// HANDLE SYSTEM HEALTH REQUEST
// ======================================

void handleSystemHealth() {

    server.sendHeader(
        "Cache-Control",
        "no-store"
    );

    // Reject unavailable or outdated health data

    if (
        !communicationOnline ||
        !healthOnline ||
        millis() - lastHealthReceived >= 6000
    ) {

        server.send(
            503,
            "application/json",
            "{\"healthOnline\":false}"
        );

        return;
    }

    String json = "{";

    json.reserve(384);

    json += "\"healthOnline\":true";

    json += ",\"sequence\":";

    json += String(systemHealth.sequence);

    json += ",\"entranceGate\":\"";

    json += getGateStateName(
        systemHealth.entranceState
    );

    json += "\"";

    json += ",\"exitGate\":\"";

    json += getGateStateName(
        systemHealth.exitState
    );

    json += "\"";

    appendHealthFlag(
        json, "rtcReady", 0
    );

    appendHealthFlag(
        json, "entranceRFIDReady", 1
    );

    appendHealthFlag(
        json, "exitRFIDReady", 2
    );

    appendHealthFlag(
        json, "sdReady", 3
    );

    appendHealthFlag(
        json, "eventLoggerReady", 4
    );

    appendHealthFlag(
        json, "sessionPersistenceReady", 5
    );

    appendHealthFlag(
        json, "persistenceAllowsAdmissions", 6
    );

    appendHealthFlag(
        json, "recoveryReviewRequired", 7
    );

    json += "}";

    server.send(
        200,
        "application/json",
        json
    );
}

// ======================================
// INITIALIZE HTTP ROUTES
// ======================================

void initializeWebServer() {

    server.on(
        "/",
        HTTP_GET,
        handleRoot
    );

    server.on(
        "/api/status",
        HTTP_GET,
        handleParkingStatus
    );

    server.on(
        "/api/health",
        HTTP_GET,
        handleSystemHealth
    );

    server.onNotFound([]() {

        server.send(
            404,
            "text/plain",
            "Not found"
        );
    });
}

// ======================================
// UPDATE WEB SERVER
// ======================================

void updateWebServer() {

    if (wifiOnline) {

        if (!webServerStarted) {

            server.begin();

            webServerStarted = true;

            Serial.println("-------------------------");

            Serial.println("SmartPark Web Server started");

            Serial.print("Server address: http://");

            Serial.println(WiFi.localIP());

            Serial.println("-------------------------");
        }

        server.handleClient();

    } else {

        if (webServerStarted) {

            server.stop();

            webServerStarted = false;

            Serial.println(
                "Web server stopped - Wi-Fi unavailable"
            );
        }
    }
}


// ======================================
// INITIALIZE WIFI
// ======================================

void initializeWiFi() {

    WiFi.mode(WIFI_STA);

    WiFi.setAutoReconnect(false);

    WiFi.begin(ssid, password);

    lastWiFiAttempt = millis();

    Serial.print("Connecting to Wi-Fi: ");

    Serial.println(ssid);
}

// ======================================
// UPDATE WIFI CONNECTION
// ======================================

void updateWiFi() {

    if (WiFi.status() == WL_CONNECTED) {

        if (!wifiOnline) {

            wifiOnline = true;

            Serial.println("=========================");

            Serial.println("Wi-Fi connected");

            Serial.print("Network: ");

            Serial.println(WiFi.SSID());

            Serial.print("IP address: ");

            Serial.println(WiFi.localIP());

            Serial.print("Signal strength: ");

            Serial.print(WiFi.RSSI());

            Serial.println(" dBm");

            Serial.println("=========================");
        }

        return;
    }

    // Detect Wi-Fi connection loss

    if (wifiOnline) {

        wifiOnline = false;

        Serial.println(
            "WARNING: Wi-Fi connection lost"
        );
    }

    // Retry connection every 15 seconds

    if (
        millis() - lastWiFiAttempt >=
        WIFI_RETRY_INTERVAL
    ) {

        lastWiFiAttempt = millis();

        Serial.println(
            "Attempting Wi-Fi reconnection..."
        );

        WiFi.reconnect();
    }
}

// ======================================
// PRINT PARKING STATUS
// ======================================

void printParkingStatus() {

    Serial.println("-------------------------");

    Serial.println("SMARTPARK STATUS");

    Serial.print("Message sequence: ");

    Serial.println(parkingStatus.sequence);

    for (uint8_t i = 0; i < 4; i++) {

        bool occupied =
            parkingStatus.occupiedMask & (1 << i);

        Serial.print("Parking space P");

        Serial.print(i + 1);

        Serial.print(": ");

        Serial.println(
            occupied ? "OCCUPIED" : "FREE"
        );
    }

    Serial.print("Active sessions: ");

    Serial.println(parkingStatus.activeSessions);

    Serial.print("Available capacity: ");

    Serial.print(parkingStatus.availableSpaces);

    Serial.println("/4");

    Serial.print("Arduino Mega: ");

    Serial.println(
        communicationOnline ? "ONLINE" : "OFFLINE"
    );

    Serial.print("Wi-Fi: ");

    Serial.println(
        wifiOnline ? "CONNECTED" : "DISCONNECTED"
    );

    if (wifiOnline) {

        Serial.print("ESP32 IP address: ");

        Serial.println(WiFi.localIP());
    }

    Serial.println("-------------------------");
}

// ======================================
// UPDATE UART COMMUNICATION
// ======================================

void updateMegaCommunication() {

    if (megaLink.receive()) {

        // ==================================
        // PARKING STATUS MESSAGE
        // ==================================

        if (megaLink.parseStatus(parkingStatus)) {

            lastStatusReceived = millis();

            if (!communicationOnline) {

                communicationOnline = true;

                Serial.println(
                    "Arduino Mega connection ONLINE"
                );
            }

            megaLink.sendAcknowledgement(
                parkingStatus.sequence
            );

            printParkingStatus();
        }

        // ==================================
        // SYSTEM HEALTH MESSAGE
        // ==================================

        else if (megaLink.parseHealth(systemHealth)) {

            lastHealthReceived = millis();

            if (!healthOnline) {

                Serial.println(
                    "System health telemetry ONLINE"
                );
            }

            healthOnline = true;

            Serial.println("-------------------------");

            Serial.println("SMARTPARK SYSTEM HEALTH");

            Serial.print("Entrance gate: ");

            Serial.println(
                getGateStateName(
                    systemHealth.entranceState
                )
            );

            Serial.print("Exit gate: ");

            Serial.println(
                getGateStateName(
                    systemHealth.exitState
                )
            );

            Serial.print("Health mask: ");

            Serial.println(
                systemHealth.healthMask
            );

            Serial.println("-------------------------");

        } else {

            Serial.print("Invalid message: ");

            Serial.println(megaLink.getMessage());
        }
    }

    // ======================================
    // PARKING COMMUNICATION TIMEOUT
    // ======================================

    if (
        communicationOnline &&
        millis() - lastStatusReceived >= 6000
    ) {

        communicationOnline = false;

        Serial.println(
            "WARNING: Arduino Mega connection OFFLINE"
        );
    }

    // ======================================
    // SYSTEM HEALTH TIMEOUT
    // ======================================

    if (
        healthOnline &&
        millis() - lastHealthReceived >= 6000
    ) {

        healthOnline = false;

        Serial.println(
            "WARNING: System health telemetry OFFLINE"
        );
    }
}

// ======================================
// CONVERT GATE STATE TO TEXT
// ======================================

const char* getGateStateName(uint8_t state) {

    switch (state) {

        case 0:
            return "CLOSED";

        case 1:
            return "WAITING FOR RFID";

        case 2:
            return "OPENING";

        case 3:
            return "WAITING FOR CROSSING";

        case 4:
            return "VEHICLE CROSSING";

        case 5:
            return "CLEARING";

        case 6:
            return "CLOSING";

        case 7:
            return "REARMING";

        default:
            return "UNKNOWN";
    }
}

// ======================================
// SETUP
// ======================================

void setup() {

    Serial.begin(9600);

    Serial2.begin(
        9600,
        SERIAL_8N1,
        RX_PIN,
        TX_PIN
    );

    Serial.println("================================");

    Serial.println("SmartPark - Web Server Test");

    Serial.println("================================");

    initializeWiFi();

    initializeWebServer();

    Serial.println("Waiting for Arduino Mega...");
}

// ======================================
// MAIN LOOP
// ======================================

void loop() {

    // Receive data from Arduino Mega

    updateMegaCommunication();

    // Monitor Wi-Fi connectivity

    updateWiFi();

    // Process HTTP requests

    updateWebServer();
}