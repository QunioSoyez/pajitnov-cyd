#include "display.h"

// If the proof test colors are wrong, change these two:
//   red and blue swapped  -> flip kRgbOrder
//   everything a negative -> flip kInvert
static const bool kRgbOrder = false;
static const bool kInvert = false;

LGFX tft;

LGFX::LGFX() {
  auto bus = bus_.config();
  bus.spi_host = HSPI_HOST;
  bus.spi_mode = 0;
  bus.freq_write = 40000000;
  bus.freq_read = 16000000;
  bus.pin_sclk = 14;
  bus.pin_mosi = 13;
  bus.pin_miso = 12;
  bus.pin_dc = 2;
  bus_.config(bus);
  panel_.setBus(&bus_);

  auto panel = panel_.config();
  panel.pin_cs = 15;
  panel.pin_rst = -1;  // tied to the board's reset line
  panel.pin_busy = -1;
  panel.panel_width = 320;
  panel.panel_height = 480;
  panel.rgb_order = kRgbOrder;
  panel.invert = kInvert;
  panel_.config(panel);

  auto light = light_.config();
  light.pin_bl = 27;
  light.pwm_channel = 7;
  light_.config(light);
  panel_.setLight(&light_);

  setPanel(&panel_);
}

void displayBegin() {
  tft.init();
  tft.setRotation(0);  // portrait
  tft.setBrightness(200);
  tft.fillScreen(TFT_BLACK);
}
