#pragma once
#include <stdint.h>

namespace chamber {
// Tenths of a degree Celsius and tenths of one percent RH.
// Demonstration bands only. Confirm with measurements for each tray and site.
constexpr int16_t hotOn = 280, hotOff = 255, inhibitOn = 330, inhibitOff = 290;
constexpr int16_t wetOn = 800, wetOff = 730, dryOn = 500, dryOff = 580;
constexpr uint32_t staleMs = 6000UL, maxMistMs = 10000UL, restMs = 60000UL;
constexpr uint16_t dawn = 450, dusk = 1290;
constexpr int lightLow = 300, lightHigh = 550;
constexpr uint32_t lightGraceMs = 30000UL;
static_assert(hotOff < hotOn && hotOn < inhibitOff && inhibitOff < inhibitOn,
              "temperature bands");
static_assert(dryOn < dryOff && dryOff < wetOff && wetOff < wetOn, "RH bands");

inline bool scheduled(uint16_t minute, uint16_t start = dawn,
                      uint16_t end = dusk) {
  if (minute >= 1440 || start >= 1440 || end >= 1440 || start == end)
    return false;
  return start < end ? minute >= start && minute < end
                     : minute >= start || minute < end;
}
struct Sample {
  int16_t temp, rh;
  uint32_t at;
  bool valid;
};
struct Demand {
  bool lamp, fan, mist, airFault, clockFault, overheat;
};
class Controller {
  bool hot = false, wet = false, dry = false, cut = false;
  bool misting = false, resting = false;
  uint32_t began = 0, stopped = 0;

public:
  Demand update(uint32_t now, bool rtc, uint16_t minute, const Sample &air) {
    bool badClock = !rtc || minute >= 1440;
    bool badAir = !air.valid || now - air.at >= staleMs || air.temp < -400 ||
                  air.temp > 1250 || air.rh < 0 || air.rh > 1000;
    if (!badAir) {
      hot = air.temp >= hotOn || (hot && air.temp > hotOff);
      wet = air.rh >= wetOn || (wet && air.rh > wetOff);
      dry = air.rh <= dryOn || (dry && air.rh < dryOff);
      cut = air.temp >= inhibitOn || (cut && air.temp > inhibitOff);
    }
    // Retain the heat latch across sensor dropouts. A lost sample cannot clear
    // it.
    bool vent = !badAir && (hot || wet || cut);
    bool permit = !badAir && !badClock && !vent && dry;
    if (misting && (!permit || now - began >= maxMistMs)) {
      misting = false;
      resting = true;
      stopped = now;
    }
    if (resting && now - stopped >= restMs)
      resting = false;
    if (permit && !misting && !resting) {
      began = now;
      misting = true;
    }
    return {!badClock && !badAir && !cut && scheduled(minute),
            vent,
            misting,
            badAir,
            badClock,
            cut};
  }
};
class LightCheck {
  bool bright = false, known = false, pending = false, previous = false;
  uint32_t since = 0;

public:
  bool mismatch(uint32_t now, bool command, int adc) {
    if (adc >= lightHigh) {
      known = true;
      bright = true;
    }
    if (adc <= lightLow) {
      known = true;
      bright = false;
    }
    if (!known || bright == command) {
      pending = false;
      return false;
    }
    if (!pending || command != previous) {
      since = now;
      previous = command;
      pending = true;
    }
    return now - since >= lightGraceMs;
  }
};
} // namespace chamber
