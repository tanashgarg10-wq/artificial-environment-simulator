#include "../firmware/frames.h"
#include <assert.h>
#include <stdio.h>
using namespace chamber;

static Demand step(Controller &c, uint32_t now, int16_t t, int16_t h,
                   bool clock = true, uint16_t minute = 510) {
  return c.update(now, clock, minute, {t, h, now, true});
}
void dayCycle() {
  int count = 0;
  for (uint16_t m = 0; m < 1440; ++m) {
    assert(scheduled(m) == (m >= 450 && m < 1290));
    assert(scheduled(m, 1320, 360) == (m >= 1320 || m < 360));
    assert(!scheduled(m, 600, 600));
    count += scheduled(m);
  }
  assert(count == 840 && !scheduled(1440) && !scheduled(0, 0, 1500));
}
void cooling() {
  Controller c;
  assert(!step(c, 0, 279, 650).fan);
  assert(step(c, 1, 280, 650).fan);
  assert(step(c, 2, 260, 650).fan);
  assert(!step(c, 3, 255, 650).fan);
  assert(step(c, 4, 240, 800).fan);
  assert(step(c, 5, 240, 740).fan);
  assert(!step(c, 6, 240, 730).fan);
}
void heatLatch() {
  Controller c;
  auto trip = step(c, 0, 330, 400);
  assert(!trip.lamp && trip.fan && !trip.mist && trip.overheat);
  c.update(1, true, 550, {0, 0, 0, false});
  assert(!step(c, 2, 300, 400).lamp);
  assert(step(c, 3, 290, 400).lamp);
  assert(!step(c, 4, 240, 650, true, 1320).lamp);
}
void pulse() {
  Controller c;
  assert(step(c, 0, 230, 500).mist);
  assert(step(c, 9999, 230, 550).mist);
  assert(!step(c, 10000, 230, 490).mist);
  assert(!step(c, 69999, 230, 490).mist);
  assert(step(c, 70000, 230, 490).mist);
  assert(!step(c, 70001, 230, 580).mist);
}
void interlock() {
  Controller c;
  assert(step(c, 0, 240, 450).mist);
  auto d = step(c, 20, 285, 450);
  assert(d.fan && !d.mist);
  assert(!step(c, 21, 240, 450).mist);
  for (int t = 150; t <= 400; t += 5)
    for (int h = 300; h <= 980; h += 10) {
      d = step(c, uint32_t(t) * 100000UL + h, t, h);
      assert(!(d.fan && d.mist));
      assert(!(d.overheat && d.lamp));
    }
}
void faults() {
  Controller c;
  auto a = step(c, 0, 290, 450, false);
  assert(a.clockFault && !a.lamp && !a.mist && a.fan);
  auto b = c.update(6000, true, 510, {280, 500, 0, true});
  assert(b.airFault && !b.lamp && !b.fan && !b.mist);
  assert(c.update(7000, true, 510, {230, 1001, 7000, true}).airFault);
  assert(step(c, 7010, 230, 700, true, 1440).clockFault);
  assert(step(c, 7020, 230, 700).lamp);
}
void wrap() {
  Controller c;
  uint32_t start = UINT32_MAX - 5000;
  assert(step(c, start, 240, 400).mist);
  assert(step(c, 200, 240, 400).mist);
  assert(!step(c, 5000, 240, 400).mist);
  assert(!c.update(10, true, 500, {240, 550, UINT32_MAX - 15, true}).airFault);
}
void light() {
  LightCheck f;
  assert(!f.mismatch(0, true, 380));
  assert(!f.mismatch(1000, true, 12));
  assert(!f.mismatch(30999, true, 320));
  assert(f.mismatch(31000, true, 250));
  assert(!f.mismatch(31001, true, 670));
  assert(!f.mismatch(32000, false, 700));
  assert(f.mismatch(62000, false, 700));
}
void frame() {
  uint8_t example[] = {0xbe, 0xef};
  assert(crc(example) == 0x92);
  uint8_t raw[] = {0x66, 0x66, 0, 0x80, 0, 0};
  raw[2] = crc(raw);
  raw[5] = crc(raw + 3);
  Sample s{};
  assert(decode(raw, 100, s) && s.temp == 250 && s.rh == 500 && s.at == 100);
  for (int i = 0; i < 6; ++i) {
    raw[i] ^= 1;
    assert(!decode(raw, 200, s) && !s.valid);
    raw[i] ^= 1;
  }
}
int main() {
  dayCycle();
  cooling();
  heatLatch();
  pulse();
  interlock();
  faults();
  wrap();
  light();
  frame();
  puts("PASS: 9 control groups, including every minute and clock rollover");
}
