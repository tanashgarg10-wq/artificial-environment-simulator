// Offline examples use the same decision code as the Nano.
#include "../firmware/control.h"
#include <cstdio>
using namespace chamber;
int main() {
  struct Event {
    uint32_t ms;
    uint16_t minute;
    int16_t temp, rh;
    bool valid;
  };
  Event cases[] = {{0, 449, 240, 650, true},      {60000, 450, 240, 650, true},
                   {62000, 450, 240, 480, true},  {72000, 450, 240, 480, true},
                   {74000, 450, 290, 480, true},  {76000, 450, 335, 480, true},
                   {78000, 450, 306, 510, true},  {80000, 450, 289, 560, true},
                   {82000, 450, 250, 810, true},  {84000, 450, 250, 720, true},
                   {86000, 450, 250, 720, false}, {88000, 450, 250, 720, true}};
  Controller c;
  puts("ms,minute,temp_x10,rh_x10,valid,lamp,fan,mist,cut,air_fault");
  for (auto e : cases) {
    auto d = c.update(e.ms, true, e.minute, {e.temp, e.rh, e.ms, e.valid});
    printf("%lu,%u,%d,%d,%d,%d,%d,%d,%d,%d\n", (unsigned long)e.ms,
           unsigned(e.minute), e.temp, e.rh, e.valid, d.lamp, d.fan, d.mist,
           d.overheat, d.airFault);
  }
}
