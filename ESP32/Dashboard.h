#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <Arduino.h>

const char DASHBOARD_HTML[] PROGMEM = R"HTML(

<!DOCTYPE html>
<html lang="en">

<head>

    <meta charset="UTF-8">

    <meta name="viewport"
          content="width=device-width, initial-scale=1.0">

    <title>SmartPark Dashboard</title>

    <style>

        * {
            box-sizing: border-box;
        }

        body {
            margin: 0;
            font-family: Arial, sans-serif;
            background: #f1f5f9;
            color: #172536;
        }

        header {
            background: #13243a;
            color: white;
            padding: 24px;
        }

        .header-content {
            max-width: 1100px;
            margin: auto;
            display: flex;
            justify-content: space-between;
            align-items: center;
            gap: 16px;
        }

        h1 {
            margin: 0;
            font-size: 27px;
            letter-spacing: -1px;
        }

        h2 {
            margin: 0;
            font-size: 24px;
        }

        .connection {
            display: flex;
            align-items: center;
            gap: 8px;
            font-size: 13px;
        }

        .status-dot {
            width: 11px;
            height: 11px;
            border-radius: 50%;
            background: #94a3b8;
        }

        .status-dot.online {
            background: #4ade80;
        }

        .status-dot.offline {
            background: #f87171;
        }

        main {
            max-width: 1100px;
            margin: 32px auto;
            padding: 0 20px;
        }

        .toolbar {
            display: flex;
            align-items: center;
            justify-content: space-between;
            gap: 16px;
            margin-bottom: 24px;
        }

        button {
            background: #2457d6;
            color: white;
            border: none;
            border-radius: 9px;
            padding: 12px 20px;
            font-size: 14px;
            cursor: pointer;
        }

        button:hover {
            background: #1945b5;
        }

        button:disabled {
            opacity: 0.6;
            cursor: wait;
        }

        .statistics {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
            gap: 16px;
            margin-bottom: 24px;
        }

        .stat-card {
            background: white;
            border: 1px solid #e2e8f0;
            border-radius: 14px;
            padding: 22px;
        }

        .stat-label {
            color: #64748b;
            font-size: 14px;
            margin-bottom: 12px;
        }

        .stat-value {
            font-size: 34px;
            font-weight: bold;
        }

        .available-value {
            color: #15803d;
        }

        .occupied-value {
            color: #dc2626;
        }

        .panel {
            background: white;
            border: 1px solid #e2e8f0;
            border-radius: 14px;
            padding: 24px;
            margin-bottom: 24px;
        }

        .panel-heading {
            display: flex;
            align-items: center;
            justify-content: space-between;
            gap: 12px;
            margin-bottom: 24px;
        }

        .panel-heading h3 {
            margin: 0;
            font-size: 19px;
        }

        .legend {
            display: flex;
            gap: 15px;
            font-size: 12px;
            color: #64748b;
        }

        .legend-item {
            display: flex;
            align-items: center;
            gap: 6px;
        }

        .legend-color {
            width: 10px;
            height: 10px;
            border-radius: 50%;
        }

        .green {
            background: #22c55e;
        }

        .red {
            background: #ef4444;
        }

        /* ======================================
           PARKING LOT
           ====================================== */

        .parking-grid {
            display: grid;
            grid-template-columns: 1fr 80px 1fr;
            gap: 16px;
            max-width: 660px;
            margin: auto;
        }

        .parking-space {
            min-height: 150px;
            border: 2px solid #cbd5e1;
            border-radius: 12px;
            background: #f8fafc;
            display: flex;
            align-items: center;
            justify-content: center;
            flex-direction: column;
            gap: 10px;
            transition: background 0.25s;
        }

        .parking-space.free {
            background: #ecfdf5;
            border-color: #22c55e;
            color: #15803d;
        }

        .parking-space.occupied {
            background: #fef2f2;
            border-color: #ef4444;
            color: #b91c1c;
        }

        .space-id {
            font-size: 28px;
            font-weight: bold;
        }

        .space-status {
            font-size: 14px;
            font-weight: bold;
        }

        .road {
            grid-column: 2;
            grid-row: 1 / 3;
            background: #334155;
            border-radius: 10px;
            position: relative;
            overflow: hidden;
        }

        .road::after {
            content: "";
            position: absolute;
            top: 12px;
            bottom: 12px;
            left: calc(50% - 1px);
            border-left: 2px dashed #f8fafc;
        }

        #p1 {
            grid-column: 1;
            grid-row: 1;
        }

        #p2 {
            grid-column: 3;
            grid-row: 1;
        }

        #p3 {
            grid-column: 1;
            grid-row: 2;
        }

        #p4 {
            grid-column: 3;
            grid-row: 2;
        }

        .driveway {
            color: #64748b;
            text-align: center;
            font-size: 12px;
            margin-top: 14px;
        }

        /* ======================================
           GATE CONTROLLERS
           ====================================== */

        .gate-grid {
            display: grid;
            grid-template-columns: repeat(2, 1fr);
            gap: 16px;
        }

        .gate-card {
            border: 1px solid #e2e8f0;
            background: #f8fafc;
            border-radius: 12px;
            padding: 24px;
        }

        .gate-name {
            font-size: 18px;
            font-weight: bold;
            margin-bottom: 16px;
        }

        .gate-state {
            font-size: 14px;
            font-weight: bold;
            padding: 10px 14px;
            border-radius: 7px;
            display: inline-block;
        }

        .gate-closed {
            background: #e2e8f0;
            color: #334155;
        }

        .gate-waiting {
            background: #fef3c7;
            color: #92400e;
        }

        .gate-active {
            background: #dbeafe;
            color: #1d4ed8;
        }

        .gate-unknown {
            background: #f1f5f9;
            color: #64748b;
        }

        /* ======================================
           SYSTEM HEALTH
           ====================================== */

        .health-grid {
            display: grid;
            grid-template-columns: repeat(2, 1fr);
            gap: 12px;
        }

        .health-item {
            display: flex;
            justify-content: space-between;
            align-items: center;
            gap: 12px;
            border: 1px solid #e2e8f0;
            border-radius: 9px;
            padding: 16px;
        }

        .health-name {
            color: #334155;
            font-size: 14px;
        }

        .health-status {
            font-size: 11px;
            font-weight: bold;
            padding: 7px 10px;
            border-radius: 6px;
            text-align: center;
        }

        .health-ready {
            color: #15803d;
            background: #dcfce7;
        }

        .health-error {
            color: #b91c1c;
            background: #fee2e2;
        }

        .health-warning {
            color: #92400e;
            background: #fef3c7;
        }

        .health-unknown {
            color: #64748b;
            background: #f1f5f9;
        }

        .health-summary {
            color: #64748b;
            font-size: 13px;
        }

        /* ======================================
           ERROR MESSAGES AND FOOTER
           ====================================== */

        .error-message {
            background: #fef2f2;
            border: 1px solid #fecaca;
            color: #b91c1c;
            padding: 14px;
            border-radius: 9px;
            margin-bottom: 20px;
        }

        .error-message[hidden] {
            display: none;
        }

        .footer {
            margin-top: 24px;
            color: #64748b;
            font-size: 13px;
            display: flex;
            justify-content: space-between;
            flex-wrap: wrap;
            gap: 12px;
        }

        /* ======================================
           MOBILE RESPONSIVE DESIGN
           ====================================== */

        @media (max-width: 600px) {

            header {
                padding: 20px 16px;
            }

            h1 {
                font-size: 22px;
            }

            h2 {
                font-size: 19px;
            }

            main {
                margin-top: 24px;
                padding: 0 14px;
            }

            .statistics {
                grid-template-columns: 1fr;
                gap: 10px;
            }

            .stat-card {
                padding: 16px;
            }

            .stat-value {
                font-size: 28px;
            }

            .parking-grid {
                grid-template-columns: 1fr 38px 1fr;
                gap: 10px;
            }

            .panel {
                padding: 16px;
            }

            .panel-heading {
                flex-wrap: wrap;
            }

            .parking-space {
                min-height: 110px;
            }

            .gate-grid {
                grid-template-columns: 1fr;
            }

            .health-grid {
                grid-template-columns: 1fr;
            }
        }

    </style>

</head>

<body>

    <!-- ======================================
         HEADER
         ====================================== -->

    <header>

        <div class="header-content">

            <h1>SmartPark</h1>

            <div class="connection">

                <span id="statusDot"
                      class="status-dot">
                </span>

                <span id="connectionStatus">
                    Connecting...
                </span>

            </div>

        </div>

    </header>

    <main>

        <!-- DASHBOARD TOOLBAR -->

        <div class="toolbar">

            <h2>Parking overview</h2>

            <button id="refreshButton"
                    onclick="refreshDashboard()">

                Refresh

            </button>

        </div>

        <div id="errorMessage"
             class="error-message"
             hidden>
        </div>

        <!-- ======================================
             PARKING STATISTICS
             ====================================== -->

        <section class="statistics">

            <div class="stat-card">

                <div class="stat-label">
                    Available capacity
                </div>

                <div id="availableSpaces"
                     class="stat-value available-value">
                    -
                </div>

            </div>

            <div class="stat-card">

                <div class="stat-label">
                    Physically occupied
                </div>

                <div id="occupiedSpaces"
                     class="stat-value occupied-value">
                    -
                </div>

            </div>

            <div class="stat-card">

                <div class="stat-label">
                    Active sessions
                </div>

                <div id="activeSessions"
                     class="stat-value">
                    -
                </div>

            </div>

        </section>

        <!-- ======================================
             PARKING LOT
             ====================================== -->

        <section class="panel">

            <div class="panel-heading">

                <h3>Parking lot</h3>

                <div class="legend">

                    <div class="legend-item">

                        <span class="legend-color green"></span>

                        Free

                    </div>

                    <div class="legend-item">

                        <span class="legend-color red"></span>

                        Occupied

                    </div>

                </div>

            </div>

            <div class="parking-grid">

                <div id="p1" class="parking-space">

                    <span class="space-id">P1</span>

                    <span id="p1-status" class="space-status">
                        Unknown
                    </span>

                </div>

                <div class="road"></div>

                <div id="p2" class="parking-space">

                    <span class="space-id">P2</span>

                    <span id="p2-status" class="space-status">
                        Unknown
                    </span>

                </div>

                <div id="p3" class="parking-space">

                    <span class="space-id">P3</span>

                    <span id="p3-status" class="space-status">
                        Unknown
                    </span>

                </div>

                <div id="p4" class="parking-space">

                    <span class="space-id">P4</span>

                    <span id="p4-status" class="space-status">
                        Unknown
                    </span>

                </div>

            </div>

            <div class="driveway">

                Entrance / Exit

            </div>

        </section>

        <!-- ======================================
             GATE CONTROLLERS
             ====================================== -->

        <section class="panel">

            <div class="panel-heading">

                <h3>Gate controllers</h3>

            </div>

            <div class="gate-grid">

                <div class="gate-card">

                    <div class="gate-name">

                        Entrance gate

                    </div>

                    <span id="entranceGate"
                          class="gate-state gate-unknown">

                        UNKNOWN

                    </span>

                </div>

                <div class="gate-card">

                    <div class="gate-name">

                        Exit gate

                    </div>

                    <span id="exitGate"
                          class="gate-state gate-unknown">

                        UNKNOWN

                    </span>

                </div>

            </div>

        </section>

        <!-- ======================================
             SYSTEM HEALTH
             ====================================== -->

        <section class="panel">

            <div class="panel-heading">

                <h3>System health</h3>

                <span id="healthSummary"
                      class="health-summary">

                    Waiting for data...

                </span>

            </div>

            <div class="health-grid">

                <div class="health-item">

                    <span class="health-name">
                        Real-time clock
                    </span>

                    <span id="rtcReady"
                          class="health-status health-unknown">
                        UNKNOWN
                    </span>

                </div>

                <div class="health-item">

                    <span class="health-name">
                        Entrance RFID
                    </span>

                    <span id="entranceRFIDReady"
                          class="health-status health-unknown">
                        UNKNOWN
                    </span>

                </div>

                <div class="health-item">

                    <span class="health-name">
                        Exit RFID
                    </span>

                    <span id="exitRFIDReady"
                          class="health-status health-unknown">
                        UNKNOWN
                    </span>

                </div>

                <div class="health-item">

                    <span class="health-name">
                        SD card
                    </span>

                    <span id="sdReady"
                          class="health-status health-unknown">
                        UNKNOWN
                    </span>

                </div>

                <div class="health-item">

                    <span class="health-name">
                        Event logger
                    </span>

                    <span id="eventLoggerReady"
                          class="health-status health-unknown">
                        UNKNOWN
                    </span>

                </div>

                <div class="health-item">

                    <span class="health-name">
                        Session persistence
                    </span>

                    <span id="sessionPersistenceReady"
                          class="health-status health-unknown">
                        UNKNOWN
                    </span>

                </div>

                <div class="health-item">

                    <span class="health-name">
                        Persistence admissions
                    </span>

                    <span id="persistenceAllowsAdmissions"
                          class="health-status health-unknown">
                        UNKNOWN
                    </span>

                </div>

                <div class="health-item">

                    <span class="health-name">
                        Recovery review
                    </span>

                    <span id="recoveryReviewRequired"
                          class="health-status health-unknown">
                        UNKNOWN
                    </span>

                </div>

            </div>

        </section>

        <!-- ======================================
             FOOTER
             ====================================== -->

        <div class="footer">

            <span id="lastUpdated">

                Waiting for parking data...

            </span>

            <span>

                Auto-refresh: 2 seconds

            </span>

            <span id="messageSequence">

                Sequence: -

            </span>

        </div>

    </main>

    <script>

        // ======================================
        // CONFIGURATION
        // ======================================

        const REFRESH_INTERVAL = 2000;

        let refreshInProgress = false;

        const healthFields = [

            "rtcReady",

            "entranceRFIDReady",

            "exitRFIDReady",

            "sdReady",

            "eventLoggerReady",

            "sessionPersistenceReady",

            "persistenceAllowsAdmissions",

            "recoveryReviewRequired"
        ];

        // ======================================
        // REQUEST JSON DATA
        // ======================================

        async function requestJSON(endpoint) {

            const controller = new AbortController();

            const timeout = setTimeout(
                () => controller.abort(),
                5000
            );

            try {

                const response = await fetch(
                    endpoint,
                    {
                        cache: "no-store",
                        signal: controller.signal
                    }
                );

                const data = await response.json();

                return {
                    response,
                    data
                };

            } finally {

                clearTimeout(timeout);
            }
        }

        // ======================================
        // UPDATE CONNECTION STATUS
        // ======================================

        function setConnectionStatus(online, message) {

            const dot =
                document.getElementById("statusDot");

            const label =
                document.getElementById("connectionStatus");

            dot.className = online
                ? "status-dot online"
                : "status-dot offline";

            label.textContent = message;
        }

        // ======================================
        // UPDATE INDIVIDUAL PARKING SPACE
        // ======================================

        function updateParkingSpace(id, occupied) {

            const space =
                document.getElementById("p" + id);

            const status =
                document.getElementById(
                    "p" + id + "-status"
                );

            if (!space || !status) {

                return;
            }

            space.className = occupied
                ? "parking-space occupied"
                : "parking-space free";

            status.textContent = occupied
                ? "OCCUPIED"
                : "FREE";
        }

        // ======================================
        // CLEAR PARKING DATA
        // ======================================

        function clearParkingStatus(message) {

            document.getElementById(
                "availableSpaces"
            ).textContent = "-";

            document.getElementById(
                "occupiedSpaces"
            ).textContent = "-";

            document.getElementById(
                "activeSessions"
            ).textContent = "-";

            for (let i = 1; i <= 4; i++) {

                document.getElementById(
                    "p" + i
                ).className = "parking-space";

                document.getElementById(
                    "p" + i + "-status"
                ).textContent = "Unknown";
            }

            document.getElementById(
                "lastUpdated"
            ).textContent = "Parking data unavailable";

            document.getElementById(
                "messageSequence"
            ).textContent = "Sequence: -";

            const errorBox =
                document.getElementById("errorMessage");

            errorBox.textContent = message;

            errorBox.hidden = false;
        }

        // ======================================
        // LOAD PARKING STATUS
        // ======================================

        async function loadParkingStatus() {

            try {

                const result =
                    await requestJSON("/api/status");

                const response = result.response;

                const data = result.data;

                if (data.megaOnline === false) {

                    setConnectionStatus(
                        false,
                        "Arduino Mega offline"
                    );

                    clearParkingStatus(
                        "Communication with the Arduino Mega is unavailable."
                    );

                    return;
                }

                if (
                    !response.ok ||
                    data.megaOnline !== true ||
                    !Array.isArray(data.parkingSpaces) ||
                    data.parkingSpaces.length !== 4
                ) {

                    throw new Error(
                        "Invalid parking data"
                    );
                }

                setConnectionStatus(
                    true,
                    "Arduino Mega online"
                );

                document.getElementById(
                    "errorMessage"
                ).hidden = true;

                const occupiedCount =
                    data.parkingSpaces.filter(
                        space => space.occupied
                    ).length;

                document.getElementById(
                    "availableSpaces"
                ).textContent =
                    data.availableSpaces +
                    "/" +
                    data.capacity;

                document.getElementById(
                    "occupiedSpaces"
                ).textContent =
                    occupiedCount +
                    "/" +
                    data.capacity;

                document.getElementById(
                    "activeSessions"
                ).textContent =
                    data.activeSessions;

                data.parkingSpaces.forEach(space => {

                    updateParkingSpace(
                        space.id,
                        space.occupied
                    );
                });

                document.getElementById(
                    "messageSequence"
                ).textContent =
                    "Sequence: " + data.sequence;

                document.getElementById(
                    "lastUpdated"
                ).textContent =
                    "Last refreshed: " +
                    new Date().toLocaleTimeString();

            } catch (error) {

                setConnectionStatus(
                    false,
                    "Data unavailable"
                );

                clearParkingStatus(
                    "Unable to retrieve parking data from the ESP32."
                );

                console.error(error);
            }
        }

        // ======================================
        // UPDATE GATE STATE
        // ======================================

        function updateGateState(id, state) {

            const element =
                document.getElementById(id);

            element.textContent = state;

            element.className = "gate-state";

            switch (state) {

                case "CLOSED":

                    element.classList.add(
                        "gate-closed"
                    );

                    break;

                case "WAITING FOR RFID":

                    element.classList.add(
                        "gate-waiting"
                    );

                    break;

                case "OPENING":
                case "WAITING FOR CROSSING":
                case "VEHICLE CROSSING":
                case "CLEARING":
                case "CLOSING":
                case "REARMING":

                    element.classList.add(
                        "gate-active"
                    );

                    break;

                default:

                    element.classList.add(
                        "gate-unknown"
                    );
            }
        }

        // ======================================
        // UPDATE COMPONENT HEALTH
        // ======================================

        function setHealthStatus(id, text, type) {

            const element =
                document.getElementById(id);

            element.textContent = text;

            element.className =
                "health-status health-" + type;
        }

        // ======================================
        // UPDATE READINESS FLAG
        // ======================================

        function updateReadiness(id, ready) {

            if (typeof ready !== "boolean") {

                setHealthStatus(
                    id,
                    "UNKNOWN",
                    "unknown"
                );

                return;
            }

            setHealthStatus(
                id,
                ready ? "READY" : "ERROR",
                ready ? "ready" : "error"
            );
        }

        // ======================================
        // CLEAR SYSTEM HEALTH DATA
        // ======================================

        function clearHealthStatus() {

            updateGateState(
                "entranceGate",
                "UNKNOWN"
            );

            updateGateState(
                "exitGate",
                "UNKNOWN"
            );

            healthFields.forEach(id => {

                setHealthStatus(
                    id,
                    "UNKNOWN",
                    "unknown"
                );
            });

            document.getElementById(
                "healthSummary"
            ).textContent =
                "Health data unavailable";
        }

        // ======================================
        // LOAD SYSTEM HEALTH
        // ======================================

        async function loadSystemHealth() {

            try {

                const result =
                    await requestJSON("/api/health");

                const response = result.response;

                const data = result.data;

                if (
                    !response.ok ||
                    data.healthOnline !== true
                ) {

                    clearHealthStatus();

                    return;
                }

                // Validate health fields

                if (
                    !healthFields.every(
                        id => typeof data[id] === "boolean"
                    )
                ) {

                    throw new Error(
                        "Invalid health data"
                    );
                }

                // ==================================
                // UPDATE GATE STATES
                // ==================================

                updateGateState(
                    "entranceGate",
                    data.entranceGate
                );

                updateGateState(
                    "exitGate",
                    data.exitGate
                );

                // ==================================
                // UPDATE COMPONENT READINESS
                // ==================================

                updateReadiness(
                    "rtcReady",
                    data.rtcReady
                );

                updateReadiness(
                    "entranceRFIDReady",
                    data.entranceRFIDReady
                );

                updateReadiness(
                    "exitRFIDReady",
                    data.exitRFIDReady
                );

                updateReadiness(
                    "sdReady",
                    data.sdReady
                );

                updateReadiness(
                    "eventLoggerReady",
                    data.eventLoggerReady
                );

                updateHealthPersistence(data);

                // ==================================
                // UPDATE HEALTH SUMMARY
                // ==================================

                const allReady =
                    data.rtcReady &&
                    data.entranceRFIDReady &&
                    data.exitRFIDReady &&
                    data.sdReady &&
                    data.eventLoggerReady &&
                    data.sessionPersistenceReady &&
                    data.persistenceAllowsAdmissions &&
                    !data.recoveryReviewRequired;

                document.getElementById(
                    "healthSummary"
                ).textContent = allReady
                    ? "All monitored flags OK"
                    : "Attention required";

            } catch (error) {

                clearHealthStatus();

                console.error(error);
            }
        }

        // ======================================
        // UPDATE PERSISTENCE STATUS
        // ======================================

        function updateHealthPersistence(data) {

            setHealthStatus(
                "sessionPersistenceReady",
                data.sessionPersistenceReady
                    ? "INITIALIZED"
                    : "ERROR",
                data.sessionPersistenceReady
                    ? "ready"
                    : "error"
            );

            setHealthStatus(
                "persistenceAllowsAdmissions",
                data.persistenceAllowsAdmissions
                    ? "ALLOWED"
                    : "BLOCKED",
                data.persistenceAllowsAdmissions
                    ? "ready"
                    : "warning"
            );

            setHealthStatus(
                "recoveryReviewRequired",
                data.recoveryReviewRequired
                    ? "REQUIRED"
                    : "NOT REQUIRED",
                data.recoveryReviewRequired
                    ? "warning"
                    : "ready"
            );
        }

        // ======================================
        // REFRESH ENTIRE DASHBOARD
        // ======================================

        async function refreshDashboard(
            manual = true
        ) {

            // Prevent overlapping requests

            if (refreshInProgress) {

                return;
            }

            refreshInProgress = true;

            const button =
                document.getElementById("refreshButton");

            if (manual) {

                button.disabled = true;

                button.textContent = "Loading...";
            }

            try {

                // Update parking information

                await loadParkingStatus();

                // Update system health information

                await loadSystemHealth();

            } finally {

                refreshInProgress = false;

                if (manual) {

                    button.disabled = false;

                    button.textContent = "Refresh";
                }
            }
        }

        // ======================================
        // AUTOMATIC DASHBOARD REFRESH
        // ======================================

        async function automaticRefresh() {

            try {

                await refreshDashboard(false);

            } finally {

                setTimeout(
                    automaticRefresh,
                    REFRESH_INTERVAL
                );
            }
        }

        // ======================================
        // START AUTOMATIC UPDATES
        // ======================================

        automaticRefresh();

    </script>

</body>

</html>

)HTML";

#endif