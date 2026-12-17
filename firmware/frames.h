#pragma once
#include "control.h"

namespace chamber {
// SHT3x checks temperature and RH separately. Discard the pair if either fails.
inline uint8_t crc(const uint8_t *data) {
  uint8_t c = 0xff;
  for (int i = 0; i < 2; i++) {
    c ^= data[i];
    for (int bit = 0; bit < 8; bit++)
      c = (c & 0x80) ? (c << 1) ^ 0x31 : c << 1;
  }
  return c;
}
inline bool decode(const uint8_t *bytes, uint32_t now, Sample &sample) {
  if (crc(bytes) != bytes[2] || crc(bytes + 3) != bytes[5]) {
    sample.valid = false;
    return false;
  }
  uint32_t t = uint16_t(bytes[0]) << 8 | bytes[1];
  uint32_t h = uint16_t(bytes[3]) << 8 | bytes[4];
  sample.temp = int16_t((1750UL * t + 32767UL) / 65535UL) - 450;
  sample.rh = int16_t((1000UL * h + 32767UL) / 65535UL);
  sample.at = now;
  sample.valid = sample.temp >= -400 && sample.temp <= 1250;
  return sample.valid;
}
} // namespace chamber
