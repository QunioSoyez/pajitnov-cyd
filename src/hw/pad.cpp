#include "pad.h"

#include <Arduino.h>
#include <Bluepad32.h>

#include "reconnect.h"

static ControllerPtr player = nullptr;

// Stick positions run from about -512 to 511. Two thresholds stop flicker
// when the stick rests near the edge.
static const int kPress = 250;
static const int kRelease = 180;

static bool stickLeft, stickRight, stickDown;

static bool stick(int value, bool wasOn) {
  return value > (wasOn ? kRelease : kPress);
}

static void onConnect(ControllerPtr c) {
  Serial.printf("Connected: %s\n", c->getModelName().c_str());
  if (player == nullptr) player = c;
}

static void onDisconnect(ControllerPtr c) {
  Serial.println("Disconnected");
  if (player == c) {
    player = nullptr;
    stickLeft = stickRight = stickDown = false;
  }
}

void padBegin() {
  BP32.setup(&onConnect, &onDisconnect);
  BP32.enableVirtualDevice(false);
  reconnectBegin();
}

PadState padRead() {
  BP32.update();

  PadState s = {};
  if (player == nullptr || !player->isConnected()) return s;
  s.connected = true;
  if (!player->isGamepad()) return s;

  stickLeft = stick(-player->axisX(), stickLeft);
  stickRight = stick(player->axisX(), stickRight);
  stickDown = stick(player->axisY(), stickDown);

  const uint8_t dpad = player->dpad();
  s.left = stickLeft || (dpad & DPAD_LEFT);
  s.right = stickRight || (dpad & DPAD_RIGHT);
  s.down = stickDown || (dpad & DPAD_DOWN);
  s.a = player->a();
  s.b = player->b();
  s.menu = player->miscStart();
  return s;
}

void padForget() {
  if (player != nullptr) player->disconnect();
  BP32.forgetBluetoothKeys();
}

uint16_t padRawButtons() { return player ? player->buttons() : 0; }
uint16_t padRawMisc() { return player ? player->miscButtons() : 0; }
