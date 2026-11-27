#include <NanitLib.h>

// Nanit ST7735: INITR_BLACKTAB + setRotation(1) => 160 x 128 (landscape)
enum ColorId : uint8_t { NONE = 0, GREEN, RED, YELLOW };

struct Note {
  ColorId color;
  uint16_t durationMs;
};

const Note MELODY[] = {
    {GREEN, 350},  {GREEN, 350},  {RED, 700},
    {YELLOW, 350}, {YELLOW, 350}, {RED, 700},
    {GREEN, 250},  {RED, 250},    {YELLOW, 250}, {GREEN, 250},
    {RED, 500},    {YELLOW, 500},
    {GREEN, 350},  {GREEN, 350},  {RED, 700},
    {NONE, 400},
};

const uint8_t MELODY_LEN = sizeof(MELODY) / sizeof(MELODY[0]);

uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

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

void flamePalette(ColorId color, uint16_t &outer, uint16_t &mid, uint16_t &core) {
  switch (color) {
    case GREEN:
      outer = rgb565(0, 90, 20);
      mid = rgb565(40, 220, 60);
      core = rgb565(200, 255, 180);
      break;
    case RED:
      outer = rgb565(120, 10, 0);
      mid = rgb565(255, 40, 0);
      core = rgb565(255, 220, 80);
      break;
    case YELLOW:
      outer = rgb565(160, 100, 0);
      mid = rgb565(255, 200, 0);
      core = rgb565(255, 255, 180);
      break;
    default:
      outer = rgb565(30, 30, 30);
      mid = rgb565(50, 50, 50);
      core = rgb565(80, 80, 80);
      break;
  }
}

const char *colorName(ColorId color) {
  switch (color) {
    case GREEN:
      return "GREEN";
    case RED:
      return "RED";
    case YELLOW:
      return "YELLOW";
    default:
      return "REST";
  }
}

void drawFlameLayer(Adafruit_ST7735 &d, int16_t cx, int16_t topY, int16_t baseY,
                    int16_t halfW, uint16_t color, uint8_t wobble) {
  // Soft teardrop: stacked triangles with slight left/right wobble
  const int16_t tipX = cx + ((int8_t)wobble - 4);
  const int16_t midY = topY + (baseY - topY) / 2;

  d.fillTriangle(tipX, topY, cx - halfW, baseY, cx + halfW, baseY, color);
  d.fillTriangle(tipX, topY + 4, cx - halfW / 2, midY + 6, cx + halfW / 2,
                 midY + 6, color);
}

void drawTorch(ColorId color, uint8_t frame) {
  auto &d = START_NANIT.Display;

  const int16_t W = d.width();   // 160
  const int16_t H = d.height();  // 128
  const int16_t cx = W / 2;

  uint16_t outer, mid, core;
  flamePalette(color, outer, mid, core);

  // Clear drawing area under the title (leave y=0..10 for header)
  d.fillRect(0, 12, W, H - 12, ST7735_BLACK);

  // Soft glow behind flame when lit
  if (color != NONE) {
    d.fillCircle(cx, 48, 28 + (frame % 3), rgb565(20, 20, 20));
    d.fillCircle(cx, 48, 18 + (frame % 2), outer);
  }

  // Multi-layer flame (flicker via frame)
  const uint8_t wobble = frame % 9;
  drawFlameLayer(d, cx, 18, 62, 26 + (frame % 3), outer, wobble);
  drawFlameLayer(d, cx, 26, 62, 18, mid, 8 - wobble);
  if (color != NONE) {
    drawFlameLayer(d, cx, 34, 60, 9, core, wobble / 2);
    d.fillCircle(cx, 56, 5, ST7735_WHITE);
  }

  // Metal cup (rim + body + highlight)
  d.fillRoundRect(cx - 18, 60, 36, 12, 3, rgb565(140, 140, 150));
  d.drawRoundRect(cx - 18, 60, 36, 12, 3, rgb565(220, 220, 230));
  d.fillRect(cx - 16, 62, 4, 8, rgb565(230, 230, 240));  // metal shine

  // Wooden handle
  const uint16_t wood = rgb565(110, 60, 20);
  const uint16_t woodDark = rgb565(70, 35, 10);
  d.fillRoundRect(cx - 7, 72, 14, 34, 2, wood);
  d.drawLine(cx - 4, 74, cx - 4, 102, woodDark);
  d.drawLine(cx + 2, 76, cx + 2, 100, woodDark);
  d.drawLine(cx + 5, 78, cx + 5, 98, woodDark);

  // Grip rings
  d.drawFastHLine(cx - 8, 80, 16, rgb565(50, 25, 8));
  d.drawFastHLine(cx - 8, 92, 16, rgb565(50, 25, 8));

  // Base pommel
  d.fillRoundRect(cx - 11, 104, 22, 8, 2, rgb565(90, 90, 100));
  d.drawRoundRect(cx - 11, 104, 22, 8, 2, rgb565(180, 180, 190));

  // Color label — must stay inside height 128 (text size 1 = 8 px)
  d.setTextSize(1);
  d.setTextColor(mid, ST7735_BLACK);
  d.setCursor(cx - 18, H - 12);  // y=116 on 128-tall screen
  d.print(colorName(color));
}

void setup() {
  auto &nanit = START_NANIT;

  pinMode(P3_2, OUTPUT);  // green
  pinMode(P3_3, OUTPUT);  // red
  pinMode(P3_4, OUTPUT);  // yellow
  allLedsOff();

  auto &d = nanit.Display;
  d.fillScreen(ST7735_BLACK);

  // Header + resolution (160x128 landscape)
  d.setTextSize(1);
  d.setTextColor(ST7735_WHITE);
  d.setCursor(4, 2);
  d.print("Torch Melody ");
  d.print(d.width());
  d.print('x');
  d.print(d.height());
}

void loop() {
  static uint8_t frame = 0;
  for (uint8_t i = 0; i < MELODY_LEN; i++) {
    setLed(MELODY[i].color);
    drawTorch(MELODY[i].color, frame++);
    delay(MELODY[i].durationMs);
  }
}
