#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

#define TFT_CS     4
#define TFT_DC     5
#define TFT_RST    9
#define TFT_MOSI   10
#define TFT_SCLK   13

#define TFT_WIDTH  240
#define TFT_HEIGHT 240

#define COL_BG        0x0000
#define COL_ACCENT    0xC81F
#define COL_WHITE     0xFFFF
#define COL_DARK      0x300C
#define COL_GREEN     0x87E0
#define COL_DONE_GOLD 0xFEA0
#define COL_WATER     0x051F
#define COL_BOTTLE    0x4228

enum OledState {
  OLED_IDLE,
  OLED_READY
};

class OLEDDISPLAY {
public:

  OLEDDISPLAY()
    : _display(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST)
  {}

  void oledBegin();
  void oledUpdate(OledState state);

private:

  Adafruit_ST7789 _display;

  OledState _prevState  = (OledState)-1;

  // ── Idle animation state ──────────────────────
  uint8_t       _idleFrame    = 0;
  int16_t       _prevWaterTop = -1;
  unsigned long _lastFrameMs  = 0;

  void _drawHeader();
  void _drawIdleScreen();
  void _tickIdleAnimation();
  void _drawBottleOutline();
  void _drawWaterLevel(uint8_t frame, bool fullRedraw);
  void _drawReadyScreen();
};

#endif