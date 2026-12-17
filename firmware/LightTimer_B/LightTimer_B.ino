/* Nano Light Controller, PCB Rev B
 * Classic 5 V / 16 MHz ATmega328P Nano; DS3231; parallel 1602 LCD.
 * J4 is a soldered 5 V ACTIVE-LOW relay module; no mains in the controller.
 * Libraries: Arduino Wire and LiquidCrystal (by Arduino).
 * Set local time in Serial Monitor at 9600 baud, newline enabled:
 * TYYYY-MM-DD HH:MM:SS
 * No automatic reset of the RTC to a stale compilation timestamp.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal.h>
#include <stdint.h>
// ON inclusive, OFF exclusive. Equal times deliberately mean OFF all day.
inline bool inSchedule(uint16_t now, uint16_t on, uint16_t off) {
  if (now >= 1440 || on >= 1440 || off >= 1440 || on == off) return false;
  return on < off ? (now >= on && now < off) : (now >= on || now < off);
}

constexpr uint8_t RELAY_PIN = 7;
constexpr uint8_t RTC_ADDR = 0x68;
constexpr uint16_t ON_MINUTE = 7 * 60 + 30;
constexpr uint16_t OFF_MINUTE = 21 * 60 + 30;
LiquidCrystal lcd(12, 11, 5, 4, 3, 2); // RS, E, D4, D5, D6, D7

struct ClockTime {
  uint16_t year;
  uint8_t month, day, hour, minute, second;
};
char command[24];
uint8_t commandLength = 0;
bool commandOverflow = false;
uint32_t lastPoll = 0;

void setLight(bool on) { digitalWrite(RELAY_PIN, on ? LOW : HIGH); }

bool readRegisters(uint8_t reg, uint8_t *data, uint8_t count) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(RTC_ADDR, count) != count) {
    while (Wire.available()) Wire.read();
    return false;
  }
  for (uint8_t i = 0; i < count; ++i) data[i] = Wire.read();
  return true;
}
bool writeRegisters(uint8_t reg, const uint8_t *data, uint8_t count) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(reg);
  Wire.write(data, count);
  return Wire.endTransmission() == 0;
}
uint8_t bcd(uint8_t n) { return ((n / 10) << 4) | (n % 10); }
bool fromBcd(uint8_t n, uint8_t &result) {
  if ((n & 15) > 9 || (n >> 4) > 9) return false;
  result = (n >> 4) * 10 + (n & 15);
  return true;
}
bool validDate(const ClockTime &t) {
  if (t.year < 2000 || t.year > 2099 || t.month < 1 || t.month > 12 ||
      t.hour > 23 || t.minute > 59 || t.second > 59) return false;
  static const uint8_t days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  uint8_t limit = days[t.month - 1];
  if (t.month == 2 && t.year % 4 == 0) ++limit;
  return t.day >= 1 && t.day <= limit;
}
bool readClock(ClockTime &t) {
  uint8_t r[7], status, year;
  if (!readRegisters(0x0F, &status, 1) || (status & 0x80)) return false;
  if (!readRegisters(0x00, r, 7) || (r[5] & 0x80)) return false;
  if (!fromBcd(r[0] & 0x7F, t.second) ||
      !fromBcd(r[1] & 0x7F, t.minute) ||
      !fromBcd(r[4] & 0x3F, t.day) ||
      !fromBcd(r[5] & 0x1F, t.month) ||
      !fromBcd(r[6], year)) return false;
  t.year = 2000 + year;
  if (r[2] & 0x40) {
    uint8_t h;
    if (!fromBcd(r[2] & 0x1F, h) || h < 1 || h > 12) return false;
    t.hour = (h % 12) + ((r[2] & 0x20) ? 12 : 0);
  } else if (!fromBcd(r[2] & 0x3F, t.hour)) return false;
  return validDate(t);
}
uint8_t dayOfWeek(const ClockTime &t) {
  static const uint8_t offsets[] = {0,3,2,5,0,3,5,1,4,6,2,4};
  uint16_t y = t.year - (t.month < 3 ? 1 : 0);
  return (y + y/4 - y/100 + y/400 + offsets[t.month-1] + t.day) % 7 + 1;
}
bool writeClock(const ClockTime &t) {
  if (!validDate(t)) return false;
  const uint8_t r[] = {bcd(t.second), bcd(t.minute), bcd(t.hour),
                      dayOfWeek(t), bcd(t.day), bcd(t.month),
                      bcd(static_cast<uint8_t>(t.year - 2000))};
  uint8_t status;
  if (!writeRegisters(0, r, 7) || !readRegisters(0x0F, &status, 1)) return false;
  status &= ~0x80;  // Clear oscillator-stop flag after explicitly setting time.
  return writeRegisters(0x0F, &status, 1);
}
uint8_t twoDigits(uint8_t i) {
  return (command[i] - '0') * 10 + command[i + 1] - '0';
}
void executeCommand() {
  if (commandOverflow || commandLength != 20 || command[0] != 'T' ||
      command[5] != '-' || command[8] != '-' || command[11] != ' ' ||
      command[14] != ':' || command[17] != ':') {
    Serial.println(F("Use TYYYY-MM-DD HH:MM:SS, then newline."));
    return;
  }
  for (uint8_t i = 1; i < 20; ++i) {
    if (i == 5 || i == 8 || i == 11 || i == 14 || i == 17) continue;
    if (command[i] < '0' || command[i] > '9') {
      Serial.println(F("Invalid date/time digits.")); return;
    }
  }
  ClockTime t;
  t.year = (command[1]-'0')*1000 + (command[2]-'0')*100 + twoDigits(3);
  t.month = twoDigits(6); t.day = twoDigits(9); t.hour = twoDigits(12);
  t.minute = twoDigits(15); t.second = twoDigits(18);
  setLight(false);
  if (writeClock(t)) Serial.println(F("RTC set to local time. AUTO resumes."));
  else Serial.println(F("RTC set failed. Check date and I2C connection."));
  lastPoll = millis() - 500;
}
void readSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (commandLength || commandOverflow) executeCommand();
      commandLength = 0; commandOverflow = false;
    } else if (commandLength < sizeof(command) - 1) {
      command[commandLength++] = c;
    } else commandOverflow = true;
  }
}
void pollClock() {
  ClockTime t;
  if (!readClock(t)) {
    setLight(false);
    lcd.setCursor(0, 0); lcd.print(F("RTC ERROR / OFF "));
    lcd.setCursor(0, 1); lcd.print(F("Set/check clock "));
    return;
  }
  const bool on = inSchedule(t.hour * 60U + t.minute, ON_MINUTE, OFF_MINUTE);
  setLight(on);
  char row[17];
  snprintf(row, sizeof(row), "%02u:%02u:%02u AUTO   ",
           static_cast<unsigned>(t.hour), static_cast<unsigned>(t.minute),
           static_cast<unsigned>(t.second));
  lcd.setCursor(0, 0); lcd.print(row);
  lcd.setCursor(0, 1);
  lcd.print(on ? F("Light: ON       ") : F("Light: OFF      "));
}
void setup() {
  digitalWrite(RELAY_PIN, HIGH); // Preload OFF before enabling the output.
  pinMode(RELAY_PIN, OUTPUT);
  Serial.begin(9600);
  Wire.begin(); Wire.setClock(100000);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);
#endif
  lcd.begin(16, 2);
  Serial.println(F("Nano Light Controller: 07:30 ON / 21:30 OFF."));
  Serial.println(F("Set LOCAL time: TYYYY-MM-DD HH:MM:SS + newline."));
  pollClock(); lastPoll = millis();
}
void loop() {
  readSerial();
  const uint32_t now = millis();
  if (now - lastPoll >= 500) { lastPoll = now; pollClock(); }
}
