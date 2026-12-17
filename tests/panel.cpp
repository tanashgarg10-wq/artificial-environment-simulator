#include "bench.h"
#include <LiquidCrystal.h>
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);
void setup() {
  beginBench();
  lcd.begin(16, 2);
  lcd.print(F("0123456789ABCDEF"));
}
void loop() {
  static uint32_t last = 0;
  if (millis() - last < 500)
    return;
  last = millis();
  int n = analogRead(A0);
  Serial.println(n);
  lcd.setCursor(0, 1);
  lcd.print(F("Light ADC: "));
  lcd.print(n);
  lcd.print(F("    "));
}
