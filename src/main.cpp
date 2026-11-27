/*
 * LED Melody Torch
 * ----------------
 * Plays a light "melody" on 3 LEDs and draws a matching torch
 * on Nanit's built-in ST7735 screen (160 x 128 landscape).
 *
 * Wiring (Nanit port 3):
 *   P3_2 -> green LED
 *   P3_3 -> red LED
 *   P3_4 -> yellow LED
 */

// Connect NanitLib (pins P3_2/P3_3/P3_4, display object `tft`, helpers)
#include <NanitLib.h>

// Which LED / flame color is active.
// NONE = pause (all LEDs off, dim torch).
enum ColorId : uint8_t { NONE = 0, GREEN, RED, YELLOW };

// One "note" in the melody: which color and how long it lasts.
struct Note {
  ColorId color;       // LED + torch color for this note
  uint16_t durationMs; // how long to hold it (milliseconds)
};

// The melody sequence (like sheet music for lights).
// Longer durationMs = longer note. NONE = rest / silence.
const Note MELODY[] = {
    {GREEN, 350},  {GREEN, 350},  {RED, 700},
    {YELLOW, 350}, {YELLOW, 350}, {RED, 700},
    {GREEN, 250},  {RED, 250},    {YELLOW, 250}, {GREEN, 250},
    {RED, 500},    {YELLOW, 500},
    {GREEN, 350},  {GREEN, 350},  {RED, 700},
    {NONE, 400}, // short pause before the melody repeats
};

// Number of notes in MELODY (computed automatically).
const uint8_t MELODY_LEN = sizeof(MELODY) / sizeof(MELODY[0]);

/*
 * Convert normal RGB (0..255 each) to the 16-bit color format
 * the ST7735 display uses (RGB565).
 */
uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// Turn off all three LEDs.
void allLedsOff() {
  digitalWrite(P3_2, LOW); // green
  digitalWrite(P3_3, LOW); // red
  digitalWrite(P3_4, LOW); // yellow
}

/*
 * Light only the LED for the chosen color.
 * Always turns others off first so only one LED is on at a time.
 */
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
    default: // NONE / rest — leave all off
      break;
  }
}

/*
 * Pick three flame shades for the torch drawing:
 *   outer = darker edge of the flame
 *   mid   = main bright color
 *   core  = hot center (almost white)
 * Values are written into the references passed in.
 */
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
    default: // REST — grey unlit flame
      outer = rgb565(30, 30, 30);
      mid = rgb565(50, 50, 50);
      core = rgb565(80, 80, 80);
      break;
  }
}

// Text shown under the torch for the current note.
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

/*
 * Draw one teardrop-shaped flame layer (two overlapping triangles).
 *   cx, topY, baseY — center X and vertical span of the flame
 *   halfW           — half-width at the base
 *   wobble          — small left/right tip shift for flicker
 */
void drawFlameLayer(Adafruit_ST7735 &d, int16_t cx, int16_t topY, int16_t baseY,
                    int16_t halfW, uint16_t color, uint8_t wobble) {
  // Tip moves a few pixels left/right to look like flickering fire.
  const int16_t tipX = cx + ((int8_t)wobble - 4);
  const int16_t midY = topY + (baseY - topY) / 2;

  // Outer wide triangle
  d.fillTriangle(tipX, topY, cx - halfW, baseY, cx + halfW, baseY, color);
  // Inner smaller triangle (softer shape)
  d.fillTriangle(tipX, topY + 4, cx - halfW / 2, midY + 6, cx + halfW / 2,
                 midY + 6, color);
}

/*
 * Redraw the whole torch for the current color.
 * `frame` changes every note so the flame wobbles a bit.
 *
 * Screen layout (landscape 160 wide x 128 tall):
 *   y ~ 0..10   header text
 *   y ~ 12..110 torch (flame + handle)
 *   y ~ 116     color name (must stay above 128!)
 */
void drawTorch(ColorId color, uint8_t frame) {
  // `tft` is NanitLib's global display (ready after Nanit_Base_Start).
  const int16_t W = tft.width();   // should be 160
  const int16_t H = tft.height();  // should be 128
  const int16_t cx = W / 2;        // horizontal center of the torch

  // Get flame colors for this note
  uint16_t outer, mid, core;
  flamePalette(color, outer, mid, core);

  // Erase previous torch, but keep the header line at the top.
  tft.fillRect(0, 12, W, H - 12, ST7735_BLACK);

  // Soft glow behind the flame (only when a color is active)
  if (color != NONE) {
    tft.fillCircle(cx, 48, 28 + (frame % 3), rgb565(20, 20, 20));
    tft.fillCircle(cx, 48, 18 + (frame % 2), outer);
  }

  // Draw flame from outside -> inside (layered look + flicker)
  const uint8_t wobble = frame % 9;
  drawFlameLayer(tft, cx, 18, 62, 26 + (frame % 3), outer, wobble); // dark edge
  drawFlameLayer(tft, cx, 26, 62, 18, mid, 8 - wobble);             // main color
  if (color != NONE) {
    drawFlameLayer(tft, cx, 34, 60, 9, core, wobble / 2); // hot center
    tft.fillCircle(cx, 56, 5, ST7735_WHITE);             // bright spark
  }

  // Metal cup under the flame
  tft.fillRoundRect(cx - 18, 60, 36, 12, 3, rgb565(140, 140, 150));
  tft.drawRoundRect(cx - 18, 60, 36, 12, 3, rgb565(220, 220, 230));
  tft.fillRect(cx - 16, 62, 4, 8, rgb565(230, 230, 240)); // shiny edge

  // Wooden handle with darker "grain" lines
  const uint16_t wood = rgb565(110, 60, 20);
  const uint16_t woodDark = rgb565(70, 35, 10);
  tft.fillRoundRect(cx - 7, 72, 14, 34, 2, wood);
  tft.drawLine(cx - 4, 74, cx - 4, 102, woodDark);
  tft.drawLine(cx + 2, 76, cx + 2, 100, woodDark);
  tft.drawLine(cx + 5, 78, cx + 5, 98, woodDark);

  // Two grip rings on the handle
  tft.drawFastHLine(cx - 8, 80, 16, rgb565(50, 25, 8));
  tft.drawFastHLine(cx - 8, 92, 16, rgb565(50, 25, 8));

  // Metal base (pommel) at the bottom of the handle
  tft.fillRoundRect(cx - 11, 104, 22, 8, 2, rgb565(90, 90, 100));
  tft.drawRoundRect(cx - 11, 104, 22, 8, 2, rgb565(180, 180, 190));

  // Color label at the bottom.
  // Text size 1 is 8 px tall; y = H - 12 keeps it on-screen.
  tft.setTextSize(1);
  tft.setTextColor(mid, ST7735_BLACK);
  tft.setCursor(cx - 18, H - 12);
  tft.print(colorName(color));
}

// Runs once when the board powers on / resets.
void setup() {
  // Init NanitLib: turns on backlight and prepares the built-in display (`tft`).
  Nanit_Base_Start();

  // Configure LED pins as outputs.
  pinMode(P3_2, OUTPUT); // green
  pinMode(P3_3, OUTPUT); // red
  pinMode(P3_4, OUTPUT); // yellow
  allLedsOff();

  tft.fillScreen(ST7735_BLACK);

  // Header line: title + live screen resolution (e.g. 160x128)
  tft.setTextSize(1);
  tft.setTextColor(ST7735_WHITE);
  tft.setCursor(4, 2);
  tft.print("Torch Melody ");
  tft.print(tft.width());
  tft.print('x');
  tft.print(tft.height());
}

// Runs forever: play the melody, then repeat.
void loop() {
  static uint8_t frame = 0; // increases each note for flame flicker

  for (uint8_t i = 0; i < MELODY_LEN; i++) {
    setLed(MELODY[i].color);                         // physical LEDs
    drawTorch(MELODY[i].color, frame++);             // torch on screen
    delay(MELODY[i].durationMs);                     // hold this note
  }
}
