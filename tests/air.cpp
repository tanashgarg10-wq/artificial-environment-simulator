#include "../firmware/air.h"
#include "bench.h"
AirProbe probe;
void setup() {
  beginBench();
  probe.begin();
}
void loop() {
  static uint32_t last = 0;
  uint32_t now = millis();
  probe.poll(now);
  if (now - last < 2000UL)
    return;
  last = now;
  auto &s = probe.sample;
  if (!s.valid || now - s.at >= chamber::staleMs) {
    Serial.println(F("INVALID"));
    return;
  }
  Serial.print(s.temp / 10.0, 1);
  Serial.print(F(" C, "));
  Serial.print(s.rh / 10.0, 1);
  Serial.println(F(" %RH"));
}
