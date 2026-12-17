#pragma once
#include <Arduino.h>
#include <Wire.h>
// Diagnostics never request lamp, fan or humidifier operation.
inline void beginBench() {
  for (int pin = 7; pin <= 9; ++pin) {
    digitalWrite(pin, pin == 7 ? HIGH : LOW);
    pinMode(pin, OUTPUT);
  }
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(100000);
  Wire.setWireTimeout(25000, true);
}
