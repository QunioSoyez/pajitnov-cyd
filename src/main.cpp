// Proof test: checks the screen colors and shows the controller live.
// Replaced by the game once this passes.
#include <Arduino.h>

#include "hw/display.h"
#include "hw/pad.h"

static const int kBootPin = 0;
static const uint32_t kForgetHoldMs = 3000;

// TFT_ colors are 16-bit. LovyanGFX reads a uint32_t as 24-bit RGB instead.
static void bar(int y, uint16_t color, uint16_t textColor, const char* name) {
  tft.fillRect(0, y, 320, 40, color);
  tft.setTextColor(textColor);
  tft.drawString(name, 10, y + 12);
}

static void row(int y, const char* name, bool on) {
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(name, 10, y);
  tft.setTextColor(on ? TFT_GREEN : TFT_DARKGREY, TFT_BLACK);
  tft.drawString(on ? "ON " : "off", 180, y);
}

static void drawPad(const PadState& s) {
  row(180, "Controller", s.connected);
  row(210, "Left", s.left);
  row(240, "Right", s.right);
  row(270, "Down", s.down);
  row(300, "A", s.a);
  row(330, "B", s.b);
  row(360, "Menu", s.menu);

  char raw[32];
  snprintf(raw, sizeof(raw), "raw %04x  misc %04x", padRawButtons(), padRawMisc());
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(raw, 10, 400);
}

static void message(const char* text) {
  tft.fillRect(0, 440, 320, 24, TFT_BLACK);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString(text, 10, 440);
}

void setup() {
  Serial.begin(115200);
  pinMode(kBootPin, INPUT_PULLUP);

  displayBegin();
  tft.setTextSize(2);
  bar(0, TFT_RED, TFT_WHITE, "RED");
  bar(40, TFT_GREEN, TFT_BLACK, "GREEN");
  bar(80, TFT_BLUE, TFT_WHITE, "BLUE");
  bar(120, TFT_WHITE, TFT_BLACK, "WHITE");
  message("Hold BOOT 3s: forget pad");

  padBegin();
}

void loop() {
  static uint32_t lastDraw = 0, bootDownAt = 0;
  static bool bootWasDown = false, forgotten = false;

  const PadState pad = padRead();
  const uint32_t now = millis();

  const bool bootDown = digitalRead(kBootPin) == LOW;
  if (bootDown && !bootWasDown) {
    bootDownAt = now;
    forgotten = false;
  }
  if (bootDown && !forgotten && now - bootDownAt >= kForgetHoldMs) {
    padForget();
    message("Forgotten. Pair again.");
    forgotten = true;
  }
  bootWasDown = bootDown;

  if (now - lastDraw >= 50) {
    drawPad(pad);
    lastDraw = now;
  }
  delay(5);  // lets the Bluetooth task run
}
