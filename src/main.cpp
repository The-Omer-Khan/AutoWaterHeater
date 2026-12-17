// Uno test: relay toggles every 5 s, MAX6675 K-type reading every 1 s
// Relay module is LOW-trigger: LOW = ON, HIGH = OFF

#include <Arduino.h>
#include "max6675.h"

const int PIN_SO    = 4;
const int PIN_CS    = 5;
const int PIN_SCK   = 6;
const int PIN_RELAY = 7;

MAX6675 tc(PIN_SCK, PIN_CS, PIN_SO);

const unsigned long RELAY_INTERVAL  = 5000;
const unsigned long SENSOR_INTERVAL = 1000;   // MAX6675 needs >= 250 ms between reads

bool relayOn = false;
unsigned long lastRelay  = 0;
unsigned long lastSensor = 0;

void relayWrite(bool on) {
    relayOn = on;
    digitalWrite(PIN_RELAY, on ? LOW : HIGH);   // active-LOW
}

void setup() {
    // Relay OFF before the pin becomes an output (no glitch at boot)
    digitalWrite(PIN_RELAY, HIGH);
    pinMode(PIN_RELAY, OUTPUT);

    Serial.begin(115200);
    delay(500);                                 // let the MAX6675 settle
    Serial.println(F("=== UNO RELAY + MAX6675 TEST ==="));
}

void loop() {
    unsigned long now = millis();

    if (now - lastRelay >= RELAY_INTERVAL) {
        lastRelay = now;
        relayWrite(!relayOn);
        Serial.print(F(">> Relay "));
        Serial.println(relayOn ? F("ON") : F("OFF"));
    }

    if (now - lastSensor >= SENSOR_INTERVAL) {
        lastSensor = now;
        float c = tc.readCelsius();

        Serial.print(F("Temp: "));
        if (isnan(c)) Serial.print(F("PROBE OPEN"));
        else        { Serial.print(c, 2); Serial.print(F(" C")); }

        Serial.print(F("   | Relay: "));
        Serial.println(relayOn ? F("ON") : F("OFF"));
    }
}