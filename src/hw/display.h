#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include "../core/app.h"

// 4.0" ESP32-32E board: ST7796S, 320x480
class LGFX : public lgfx::LGFX_Device {
 public:
  LGFX();

 private:
  lgfx::Bus_SPI bus_;
  lgfx::Panel_ST7796 panel_;
  lgfx::Light_PWM light_;
};

extern LGFX tft;

void displayBegin();
void displayDraw(const App& app);  // draws only what changed since the last call
