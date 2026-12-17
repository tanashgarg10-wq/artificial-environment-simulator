#include "air.h"
#include "clock.h"
#include <Arduino.h>
#include <LiquidCrystal.h>
using namespace chamber;
constexpr uint8_t lampPin = 7, fanPin = 8, mistPin = 9;
// The bench build reports requests while keeping every actuator output
// inactive.
#ifndef ENABLE_OUTPUTS
#define ENABLE_OUTPUTS 0
#endif
constexpr bool live = ENABLE_OUTPUTS == 1;
LiquidCrystal display(12, 11, 5, 4, 3, 2);
AirProbe probe;
Controller regulator;
LightCheck feedback;
ClockTime local = {};
uint32_t tickAt = 0, lastReport = 0;
uint8_t prevSecond = 0;

void allOff() {
  digitalWrite(lampPin, HIGH);
  digitalWrite(fanPin, LOW);
  digitalWrite(mistPin, LOW);
}
void apply(Demand d) {
  if (!live) {
    allOff();
    return;
  }
  // Remove the old request before energising its opposite.
  if (!d.mist)
    digitalWrite(mistPin, LOW);
  if (!d.fan)
    digitalWrite(fanPin, LOW);
  digitalWrite(lampPin, d.lamp ? LOW : HIGH);
  if (d.fan)
    digitalWrite(fanPin, HIGH);
  else if (d.mist)
    digitalWrite(mistPin, HIGH);
}
void sampleClock(uint32_t now) {
  if (now - lastPoll < 500)
    return;
  lastPoll = now;
  ClockTime next;
  if (!readClock(next)) {
    clockValid = false;
    seenTick = false;
    return;
  }
  if (!seenTick) {
    tickAt = now;
    seenTick = true;
    clockValid = false;
  } else if (next.second != prevSecond) {
    tickAt = now;
    clockValid = true;
  } else if (now - tickAt >= 3000UL)
    clockValid = false;
  local = next;
  prevSecond = next.second;
}
void report(Demand d, int adc, bool mismatch) {
  const Sample &a = probe.sample;
  char row[17];
  display.setCursor(0, 0);
  if (d.clockFault)
    display.print(F("CLOCK WAIT/FAULT"));
  else {
    snprintf(row, sizeof(row), "%02u:%02u L%u F%u H%u   ", unsigned(local.hour),
             unsigned(local.minute), unsigned(d.lamp), unsigned(d.fan),
             unsigned(d.mist));
    display.print(row);
  }
  display.setCursor(0, 1);
  if (d.airFault)
    display.print(F("AIR SENSOR FAULT"));
  else if (d.overheat)
    display.print(F("HOT - LIGHT OFF "));
  else if (mismatch)
    display.print(F("CHECK LIGHT     "));
  else {
    snprintf(row, sizeof(row), "%4dC %3d%% %s  ", int(a.temp / 10),
             int(a.rh / 10), live ? "RUN" : "SIM");
    display.print(row);
  }
  Serial.print(millis());
  Serial.print(',');
  Serial.print(live);
  Serial.print(',');
  Serial.print(local.hour * 60U + local.minute);
  Serial.print(',');
  Serial.print(d.clockFault);
  Serial.print(',');
  Serial.print(a.temp);
  Serial.print(',');
  Serial.print(a.rh);
  Serial.print(',');
  Serial.print(d.airFault);
  Serial.print(',');
  Serial.print(adc);
  Serial.print(',');
  Serial.print(d.lamp);
  Serial.print(',');
  Serial.print(d.fan);
  Serial.print(',');
  Serial.print(d.mist);
  Serial.print(',');
  Serial.print(d.overheat);
  Serial.print(',');
  Serial.println(mismatch);
}
void setup() {
  allOff();
  pinMode(lampPin, OUTPUT);
  pinMode(fanPin, OUTPUT);
  pinMode(mistPin, OUTPUT);
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(100000);
  Wire.setWireTimeout(25000, true);
  display.begin(16, 2);
  probe.begin();
  Serial.println(F("ms,live,minute,clock_fault,temp_x10,rh_x10,air_fault,adc,"
                   "lamp,fan,mist,hot,check_light"));
}
void loop() {
  readSerial();
  uint32_t now = millis();
  sampleClock(now);
  probe.poll(now);
  auto d = regulator.update(now, clockValid, local.hour * 60U + local.minute,
                            probe.sample);
  apply(d);
  if (now - lastReport >= 1000UL) {
    lastReport = now;
    int adc = analogRead(A0);
    // A dry-run request cannot be compared with a physical lamp.
    bool mismatch = live && feedback.mismatch(now, d.lamp, adc);
    report(d, adc, mismatch);
  }
}
