#include "max6675.h"

const int PIN_SCK = 4;
const int PIN_SO  = 5;
const int PIN_CS  = 7;

MAX6675 tc(PIN_SCK, PIN_CS, PIN_SO);   // order: SCLK, CS, MISO

void setup() {
  Serial.begin(115200);
  delay(500);                          // let the MAX6675 finish its first conversion
}

void loop() {
  float c = tc.readCelsius();
  if (isnan(c)) Serial.println("Probe open / not connected");
  else          Serial.printf("%.2f C\n", c);
  delay(500);                          // conversion takes ~220 ms; don't poll faster than ~4 Hz
}