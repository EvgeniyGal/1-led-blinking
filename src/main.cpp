#include <NanitLib.h>

enum ColorId : uint8_t { NONE = 0, GREEN, RED, YELLOW };

struct Note {
  ColorId color;
  uint16_t durationMs;
};

// "Twinkle" style light melody: G=green, R=red, Y=yellow
const Note MELODY[] = {
    {GREEN, 350},  {GREEN, 350},  {RED, 700},
    {YELLOW, 350}, {YELLOW, 350}, {RED, 700},
    {GREEN, 250},  {RED, 250},    {YELLOW, 250}, {GREEN, 250},
    {RED, 500},    {YELLOW, 500},
    {GREEN, 350},  {GREEN, 350},  {RED, 700},
    {NONE, 400},
};

const uint8_t MELODY_LEN = sizeof(MELODY) / sizeof(MELODY[0]);

void allLedsOff() {
  digitalWrite(P3_2, LOW);
  digitalWrite(P3_3, LOW);
  digitalWrite(P3_4, LOW);
}

void setLed(ColorId color) {
  allLedsOff();
  switch (color) {
    case GREEN:
      digitalWrite(P3_2, HIGH);
      break;
    case RED:
      digitalWrite(P3_3, HIGH);
      break;
    case YELLOW:
      digitalWrite(P3_4, HIGH);
      break;
    default:
      break;
  }
}

uint16_t torchColor(ColorId color) {
  switch (color) {
    case GREEN:
      return ST7735_GREEN;
    case RED:
      return ST7735_RED;
    case YELLOW:
      return ST7735_YELLOW;
    default:
      return 0x7BEF;  // dark grey
  }
}

const char *colorName(ColorId color) {
  switch (color) {
    case GREEN:
      return "GREEN ";
    case RED:
      return "RED   ";
    case YELLOW:
      return "YELLOW";
    default:
      return "REST  ";
  }
}

void drawTorch(ColorId color) {
  auto &d = START_NANIT.Display;
  const uint16_t flame = torchColor(color);

  // Clear torch area
  d.fillRect(40, 20, 80, 100, ST7735_BLACK);

  // Flame (outer)
  d.fillTriangle(80, 28, 55, 70, 105, 70, flame);
  // Flame (inner highlight)
  if (color != NONE) {
    d.fillTriangle(80, 40, 68, 68, 92, 68, ST7735_WHITE);
  }

  // Torch cup
  d.fillRect(62, 70, 36, 10, ST7735_ORANGE);
  // Handle
  d.fillRect(74, 80, 12, 35, 0x7BEF);  // grey-brown
  // Base
  d.fillRect(66, 112, 28, 6, ST7735_WHITE);

  // Color label
  d.setTextSize(2);
  d.setTextColor(flame, ST7735_BLACK);
  d.setCursor(30, 125);
  d.print(colorName(color));
}

void setup() {
  auto &nanit = START_NANIT;

  pinMode(P3_2, OUTPUT);  // green
  pinMode(P3_3, OUTPUT);  // red
  pinMode(P3_4, OUTPUT);  // yellow
  allLedsOff();

  nanit.Display.fillScreen(ST7735_BLACK);
  nanit.Display.setTextColor(ST7735_WHITE);
  nanit.Display.setTextSize(1);
  nanit.Display.setCursor(20, 2);
  nanit.Display.print("LED Melody Torch");
}

void loop() {
  for (uint8_t i = 0; i < MELODY_LEN; i++) {
    setLed(MELODY[i].color);
    drawTorch(MELODY[i].color);
    delay(MELODY[i].durationMs);
  }
}
