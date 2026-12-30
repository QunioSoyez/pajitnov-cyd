// Connects the controller, the game and the screen.
#include <Arduino.h>

#include "core/app.h"
#include "hw/display.h"
#include "hw/pad.h"
#include "hw/store.h"

static const int kBootPin = 0;
static const uint32_t kForgetHoldMs = 3000;
static const uint32_t kMaxStepMs = 100;  // most game time one update can pass

static App app(0);

// Holding BOOT for 3 seconds forgets the controller so another can pair.
static void checkBootButton(uint32_t now) {
  static uint32_t downAt = 0;
  static bool wasDown = false, forgotten = false;

  const bool down = digitalRead(kBootPin) == LOW;
  if (down && !wasDown) {
    downAt = now;
    forgotten = false;
  }
  if (down && !forgotten && now - downAt >= kForgetHoldMs) {
    padForget();
    Serial.println("Controller forgotten. Pair again.");
    forgotten = true;
  }
  wasDown = down;
}

void setup() {
  Serial.begin(115200);
  pinMode(kBootPin, INPUT_PULLUP);
  app = App(storeLoadBest());
  displayBegin();
  padBegin();
}

void loop() {
  static uint32_t last = millis();
  const uint32_t now = millis();
  const uint32_t elapsed = now - last;
  last = now;

  checkBootButton(now);
  app.update(padRead(), min(elapsed, kMaxStepMs), esp_random());
  if (app.takeBestChanged()) storeSaveBest(app.best());
  displayDraw(app);
  delay(5);  // lets the Bluetooth task run
}
