
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>
#include "max6675.h"

// ==========================================
// MAX6675 SENSOR PINS
// ==========================================

const int PIN_SCK = 5;
const int PIN_SO  = 7;
const int PIN_CS  = 6;

MAX6675 tc(PIN_SCK, PIN_CS, PIN_SO);

// ==========================================
// WIFI SETTINGS
// ==========================================

const char* WIFI_SSID = "SCHMEE";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Backup hotspot
const char* AP_SSID = "THERMO-ESP32";
const char* AP_PASSWORD = "thermo123";

// ==========================================
// WEB SERVER
// ==========================================

WebServer server(80);

bool hotspotMode = false;
bool wifiWasConnected = false;

unsigned long lastWifiCheck = 0;
unsigned long lastSensorRead = 0;

const unsigned long SENSOR_INTERVAL = 500;
const unsigned long WIFI_INTERVAL = 10000;

float temperature = NAN;

// ==========================================
// HTML DASHBOARD
// ==========================================

const char webpage[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html>
<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>THERMO | Temperature Monitor</title>

<style>

* {
    box-sizing: border-box;
}

body {
    margin: 0;
    min-height: 100vh;
    padding: 20px;
    background: #0b1120;
    color: #f1f5f9;
    font-family: Arial, sans-serif;

    display: flex;
    justify-content: center;
    align-items: center;
}

.dashboard {
    width: 100%;
    max-width: 430px;

    background: #131e30;
    border: 1px solid #26364d;
    border-radius: 25px;

    padding: 27px;

    box-shadow: 0 20px 70px #0008;
}

.header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 40px;
}

.logo {
    font-size: 20px;
    font-weight: 800;
    letter-spacing: 2px;
}

.logo span {
    color: #38d9b1;
}

.status {
    font-size: 11px;
    color: #38d9b1;
    background: #123b36;
    padding: 8px 13px;
    border-radius: 20px;
}

.label {
    text-align: center;
    color: #8193ad;
    font-size: 11px;
    letter-spacing: 3px;
}

.temp {
    text-align: center;
    font-size: clamp(55px, 15vw, 76px);
    font-weight: 750;
    letter-spacing: -4px;
    margin: 15px 0;

    font-variant-numeric: tabular-nums;
    transition: color .5s;
}

.unit {
    font-size: 25px;
    color: #8193ad;
    letter-spacing: 0;
}

.connection {
    text-align: center;
    font-size: 12px;
    color: #38d9b1;
    margin-bottom: 35px;
}

.gauge {
    height: 12px;
    background: #26364d;
    border-radius: 20px;
    overflow: hidden;
}

.fill {
    height: 100%;
    width: 0%;

    background: linear-gradient(
        90deg,
        #38d9b1,
        #facc15,
        #fb7185
    );

    border-radius: 20px;
    transition: width 1s ease;
}

.range {
    display: flex;
    justify-content: space-between;
    color: #8193ad;
    font-size: 11px;
    margin-top: 10px;
}

.cards {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 12px;
    margin-top: 35px;
}

.card {
    background: #1b2a40;
    border-radius: 15px;
    padding: 17px;
}

.card small {
    display: block;
    color: #8193ad;
    font-size: 10px;
    letter-spacing: 1px;
    margin-bottom: 9px;
}

.card strong {
    font-size: 14px;
    overflow-wrap: anywhere;
}

.footer {
    text-align: center;
    color: #63758f;
    font-size: 10px;
    margin-top: 30px;
}

.pulse {
    display: inline-block;
    width: 7px;
    height: 7px;
    background: #38d9b1;
    border-radius: 50%;
    margin-right: 6px;
    animation: pulse 1.5s infinite;
}

@keyframes pulse {

    0%,100% {
        opacity: 1;
        box-shadow: 0 0 0 0 #38d9b166;
    }

    50% {
        opacity: .5;
        box-shadow: 0 0 0 7px #38d9b100;
    }

}

@media(max-width:350px) {
    .dashboard {
        padding: 20px;
    }
}

</style>
</head>

<body>

<div class="dashboard">

    <div class="header">

        <div class="logo">
            THERMO<span>.</span>
        </div>

        <div class="status" id="status">
            CONNECTING
        </div>

    </div>

    <div class="label">
        LIVE TEMPERATURE
    </div>

    <div class="temp" id="temp">
        --.--<span class="unit">°C</span>
    </div>

    <div class="connection" id="connection">
        Connecting to sensor...
    </div>

    <div class="gauge">
        <div class="fill" id="fill"></div>
    </div>

    <div class="range">
        <span>0°C</span>
        <span>300°C</span>
    </div>

    <div class="cards">

        <div class="card">
            <small>SENSOR</small>
            <strong>MAX6675</strong>
        </div>

        <div class="card">
            <small>NETWORK</small>
            <strong id="network">Wi-Fi</strong>
        </div>

        <div class="card">
            <small>LAST UPDATE</small>
            <strong id="updated">--</strong>
        </div>

        <div class="card">
            <small>SENSOR STATUS</small>
            <strong id="sensor">Waiting</strong>
        </div>

    </div>

    <div class="footer">
        ESP32-C3 · LIVE MONITORING
    </div>

</div>

<script>

const tempEl = document.getElementById("temp");
const fillEl = document.getElementById("fill");

let displayed = null;
let target = null;

function animate() {

    if (target !== null) {

        if (displayed === null) {
            displayed = target;
        }

        displayed += (target - displayed) * 0.16;

        if (Math.abs(target - displayed) < 0.01) {
            displayed = target;
        }

        tempEl.innerHTML =
            displayed.toFixed(2) +
            '<span class="unit">°C</span>';
    }

    requestAnimationFrame(animate);
}

requestAnimationFrame(animate);


// GET TEMPERATURE

async function updateTemperature() {

    try {

        const response = await fetch(
            "/temperature",
            { cache: "no-store" }
        );

        if (!response.ok) {
            throw new Error("Server error");
        }

        const data = await response.json();

        document.getElementById("status").textContent =
            "ONLINE";

        document.getElementById("network").textContent =
            data.network;

        if (!data.connected) {

            target = null;
            displayed = null;

            tempEl.innerHTML =
                '--.--<span class="unit">°C</span>';

            document.getElementById("connection").textContent =
                "⚠ Probe disconnected";

            document.getElementById("sensor").textContent =
                "Disconnected";

            fillEl.style.width = "0%";

            return;
        }

        target = data.temperature;

        const percent = Math.max(
            0,
            Math.min(100, data.temperature / 300 * 100)
        );

        fillEl.style.width = percent + "%";

        let color = "#38d9b1";

        if (data.temperature >= 200) {
            color = "#fb7185";
        }
        else if (data.temperature >= 100) {
            color = "#facc15";
        }

        tempEl.style.color = color;

        document.getElementById("connection").innerHTML =
            '<span class="pulse"></span>' +
            'Thermocouple connected';

        document.getElementById("sensor").textContent =
            "Connected";

        document.getElementById("updated").textContent =
            new Date().toLocaleTimeString();

    }

    catch(error) {

        document.getElementById("status").textContent =
            "OFFLINE";

        document.getElementById("connection").textContent =
            "Connection lost";

    }

}


// INITIAL UPDATE

updateTemperature();

// UPDATE EVERY SECOND

setInterval(updateTemperature, 1000);

</script>

</body>
</html>

)rawliteral";


// ==========================================
// WEB SERVER ROUTES
// ==========================================

void handleRoot() {

    server.send_P(
        200,
        "text/html",
        webpage
    );

}


void handleTemperature() {

    String json = "{";

    json += "\"connected\":";

    json += isnan(temperature) ? "false" : "true";

    if (!isnan(temperature)) {

        json += ",\"temperature\":";
        json += String(temperature, 2);

    }

    json += ",\"network\":\"";
    json += hotspotMode ? "Hotspot" : "SCHMEE";
    json += "\"";

    json += "}";

    server.sendHeader("Cache-Control", "no-store");

    server.send(
        200,
        "application/json",
        json
    );

}


// ==========================================
// START BACKUP HOTSPOT
// ==========================================

void startHotspot() {

    Serial.println();
    Serial.println("Starting backup hotspot...");

    hotspotMode = true;

    WiFi.mode(WIFI_AP_STA);

    if (WiFi.softAP(AP_SSID, AP_PASSWORD)) {

        Serial.println("Hotspot started!");

        Serial.print("Wi-Fi Name: ");
        Serial.println(AP_SSID);

        Serial.print("Wi-Fi Password: ");
        Serial.println(AP_PASSWORD);

        Serial.print("Open this address: http://");
        Serial.println(WiFi.softAPIP());

    } else {

        Serial.println("Hotspot failed!");

    }

}


// ==========================================
// CONNECT TO WIFI
// ==========================================

void connectWiFi() {

    Serial.println();
    Serial.println("Connecting to SCHMEE...");

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempts = 0;

    while (
        WiFi.status() != WL_CONNECTED &&
        attempts < 40
    ) {

        Serial.print(".");

        Serial.print(" Status: ");
        Serial.println(WiFi.status());

        delay(500);

        attempts++;

    }

    if (WiFi.status() == WL_CONNECTED) {

        hotspotMode = false;
        wifiWasConnected = true;

        Serial.println();
        Serial.println("Wi-Fi connected!");

        Serial.print("SSID: ");
        Serial.println(WiFi.SSID());

        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());

        Serial.print("Signal strength: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");

    } else {

        Serial.println();
        Serial.println("Wi-Fi connection failed!");

        Serial.print("Final status: ");
        Serial.println(WiFi.status());

        wifiWasConnected = false;

        startHotspot();

    }

}


// ==========================================
// SETUP
// ==========================================

void setup() {

    Serial.begin(115200);

    delay(1000);

    Serial.println();
    Serial.println("==============================");
    Serial.println("     THERMO ESP32 STARTING");
    Serial.println("==============================");

    // Start sensor

    Serial.println("Initializing MAX6675...");

    delay(500);

    temperature = tc.readCelsius();

    if (isnan(temperature)) {

        Serial.println("WARNING: Probe disconnected!");

    } else {

        Serial.print("Initial temperature: ");
        Serial.println(temperature);

    }

    // Connect Wi-Fi

    connectWiFi();

    // Start web server

    server.on("/", HTTP_GET, handleRoot);

    server.on(
        "/temperature",
        HTTP_GET,
        handleTemperature
    );

    server.begin();

    Serial.println();
    Serial.println("Web server started!");

    if (hotspotMode) {

        Serial.print("Dashboard: http://");
        Serial.println(WiFi.softAPIP());

    } else {

        Serial.print("Dashboard: http://");
        Serial.println(WiFi.localIP());

    }

    Serial.println("==============================");

}


// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

    // Handle browser requests

    server.handleClient();


    // Read MAX6675

    if (
        millis() - lastSensorRead >=
        SENSOR_INTERVAL
    ) {

        lastSensorRead = millis();

        float reading = tc.readCelsius();

        if (isnan(reading)) {

            temperature = NAN;

            Serial.println(
                "Probe open / not connected"
            );

        } else {

            temperature = reading;

            Serial.print("Temperature: ");

            Serial.print(
                temperature,
                2
            );

            Serial.println(" C");

        }

    }


    // Monitor Wi-Fi

    if (
        millis() - lastWifiCheck >=
        WIFI_INTERVAL
    ) {

        lastWifiCheck = millis();

        if (
            WiFi.status() == WL_CONNECTED
        ) {

            if (!hotspotMode) {
                wifiWasConnected = true;
            }

        } else {

            Serial.println(
                "Wi-Fi disconnected! Reconnecting..."
            );

            WiFi.disconnect();

            WiFi.begin(
                WIFI_SSID,
                WIFI_PASSWORD
            );

            int attempts = 0;

            while (
                WiFi.status() != WL_CONNECTED &&
                attempts < 10
            ) {

                delay(500);
                attempts++;

                server.handleClient();

            }

            if (
                WiFi.status() == WL_CONNECTED
            ) {

                hotspotMode = false;
                wifiWasConnected = true;

                Serial.println(
                    "Wi-Fi reconnected!"
                );

                Serial.print("IP: ");
                Serial.println(WiFi.localIP());

            } else {

                Serial.println(
                    "Still disconnected."
                );

                if (!hotspotMode) {
                    startHotspot();
                }

            }

        }

    }

}
