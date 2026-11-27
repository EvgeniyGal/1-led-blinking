#include <NanitLib.h>

const unsigned long BLINK_MS = 300;

void showLedState(bool on) {
  auto &display = START_NANIT.Display;

  display.fillRect(10, 50, 140, 50, ST7735_BLACK);
  display.setCursor(10, 50);
  display.setTextSize(3);

  if (on) {
    display.setTextColor(ST7735_GREEN);
    display.print("ON");
  } else {
    display.setTextColor(ST7735_RED);
    display.print("OFF");
  }
}

void setup() {
  auto &nanit = START_NANIT;

  pinMode(P3_2, OUTPUT);

  nanit.Display.fillScreen(ST7735_BLACK);
  nanit.Display.setTextColor(ST7735_WHITE);
  nanit.Display.setTextSize(2);
  nanit.Display.setCursor(10, 10);
  nanit.Display.print("P3_2 Blink");
}

void loop() {
  digitalWrite(P3_2, HIGH);
  showLedState(true);
  delay(BLINK_MS);

  digitalWrite(P3_2, LOW);
  showLedState(false);
  delay(BLINK_MS);
}
