// LCD-only test for ESP32 + 16x2 parallel LCD (4-bit mode). No sensor needed.
#include <LiquidCrystal.h>

//                RS  E  D4  D5  D6  D7
LiquidCrystal lcd(23, 22, 21, 19, 4, 27);

void setup() {
  Serial.begin(115200);
  lcd.begin(16, 2);
  lcd.print("LCD TEST OK");
  lcd.setCursor(0, 1);
  lcd.print("Hello ESP32");
}

void loop() {
  Serial.println("running");
  delay(1000);
}
