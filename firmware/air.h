#pragma once
#include <Arduino.h>
#include "frames.h"
#include <Wire.h>

class AirProbe {
  static constexpr uint8_t address = 0x44;
  bool waiting = false;
  uint32_t started = 0;

public:
  chamber::Sample sample = {0, 0, 0, false};
  void begin() { started = millis() - 2000UL; }
  void poll(uint32_t now) {
    if (waiting) {
      if (now - started < 20)
        return;
      waiting = false;
      if (now - started >= chamber::staleMs ||
          Wire.requestFrom(address, uint8_t(6)) != 6) {
        sample.valid = false;
        return;
      }
      uint8_t frame[6];
      for (auto &b : frame)
        b = Wire.read();
      chamber::decode(frame, now, sample);
    } else if (now - started >= 2000UL) {
      started = now;
      Wire.beginTransmission(address);
      Wire.write(0x24);
      Wire.write(0x00);
      waiting = (Wire.endTransmission() == 0);
      if (!waiting)
        sample.valid = false;
    }
  }
};
