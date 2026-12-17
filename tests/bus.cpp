#include "bench.h"
void setup() { beginBench(); }
void loop() {
  static uint32_t last = 0;
  if (millis() - last < 2000)
    return;
  last = millis();
  const uint8_t addresses[] = {0x68, 0x44};
  for (uint8_t a : addresses) {
    Wire.beginTransmission(a);
    Serial.print(a, HEX);
    Serial.println(Wire.endTransmission() == 0 ? F(" ACK") : F(" missing"));
  }
}
