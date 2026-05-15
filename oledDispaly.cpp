#include "oledDisplay.h"

// ── Bottle geometry ────────────────────────────────────────────
static const int16_t BTL_CX      = 120;
static const int16_t CAP_W       = 28;
static const int16_t CAP_H       = 7;
static const int16_t CAP_Y       = 100;
static const int16_t NECK_W      = 18;
static const int16_t NECK_Y      = CAP_Y + CAP_H;   // 107
static const int16_t NECK_H      = 11;
static const int16_t BODY_W      = 54;
static const int16_t BODY_Y      = NECK_Y + NECK_H;  // 118
static const int16_t BODY_BOTTOM = 210;
static const int16_t BODY_H      = BODY_BOTTOM - BODY_Y; // 92

static const int16_t FILL_X      = BTL_CX - BODY_W/2 + 2;  // 94
static const int16_t FILL_W      = BODY_W - 4;              // 50
static const int16_t FILL_BOTTOM = BODY_BOTTOM - 2;         // 208
static const int16_t FILL_MAX_H  = BODY_H - 4;              // 88

// ─────────────────────────────────────────────
// BEGIN
// ─────────────────────────────────────────────
void OLEDDISPLAY::oledBegin() {
  _display.init(240, 240);
  _display.setRotation(0);
  _display.fillScreen(COL_BG);

  _display.setTextColor(COL_ACCENT);
  _display.setTextSize(2);
  _display.setCursor(40, 95);
  _display.print("WATER DISP");

  _display.setTextSize(1);
  _display.setTextColor(COL_WHITE);
  _display.setCursor(60, 120);
  _display.print("Initializing...");

  delay(1200);
  _display.fillScreen(COL_BG);
}

// ─────────────────────────────────────────────
// HEADER
// ─────────────────────────────────────────────
void OLEDDISPLAY::_drawHeader() {
  _display.fillRect(0, 0, 240, 22, COL_DARK);
  _display.setTextSize(1);
  _display.setTextColor(COL_ACCENT);
  _display.setCursor(48, 7);
  _display.print("WATER DISPENSER");
  _display.drawLine(0, 22, 240, 22, COL_ACCENT);
}

// ─────────────────────────────────────────────
// MAIN UPDATE
// ─────────────────────────────────────────────
void OLEDDISPLAY::oledUpdate(OledState state) {
  unsigned long now = millis();

  if (state != _prevState) {
    _display.fillScreen(COL_BG);
    _drawHeader();

    switch (state) {
      case OLED_IDLE:
        _idleFrame    = 0;
        _prevWaterTop = -1;
        _lastFrameMs  = now;
        _drawIdleScreen();
        break;
      case OLED_READY:
        _drawReadyScreen();
        break;
    }

    _prevState = state;
    return;
  }

  // ── Idle: tick animation every 80 ms ─────────
  if (state == OLED_IDLE && (now - _lastFrameMs >= 80UL)) {
    _lastFrameMs = now;
    _tickIdleAnimation();
  }
}

// ─────────────────────────────────────────────
// IDLE SCREEN
// ─────────────────────────────────────────────
void OLEDDISPLAY::_drawIdleScreen() {
  _display.setTextSize(1);
  _display.setTextColor(0x8410);
  _display.setCursor(10, 30);
  _display.print("STATUS");

  _display.setTextSize(2);
  _display.setTextColor(COL_GREEN);
  _display.setCursor(10, 44);
  _display.print("IDLE");

  _display.drawLine(10, 68, 230, 68, COL_DARK);

  _display.setTextSize(1);
  _display.setTextColor(COL_WHITE);
  _display.setCursor(10, 78);
  _display.print("Place cup on platform");
  _display.setCursor(10, 91);
  _display.print("to begin.");

  _drawBottleOutline();

  _display.fillRoundRect(60, 215, 120, 18, 4, COL_DARK);
  _display.setTextSize(1);
  _display.setTextColor(COL_ACCENT);
  _display.setCursor(65, 220);
  _display.print("Bottle Accepted");

  _drawWaterLevel(0, true);
}

// ─────────────────────────────────────────────
// BOTTLE OUTLINE
// ─────────────────────────────────────────────
void OLEDDISPLAY::_drawBottleOutline() {
  uint16_t c = COL_WHITE;

  _display.fillRect(BTL_CX - CAP_W/2, CAP_Y, CAP_W, CAP_H, COL_ACCENT);

  _display.drawRect(BTL_CX - NECK_W/2, NECK_Y, NECK_W, NECK_H, c);
  _display.fillRect(BTL_CX - NECK_W/2 + 1, NECK_Y + 1,
                    NECK_W - 2, NECK_H - 1, COL_BG);

  _display.drawRect(BTL_CX - BODY_W/2, BODY_Y, BODY_W, BODY_H, c);
}

// ─────────────────────────────────────────────
// WATER LEVEL ANIMATION
// ─────────────────────────────────────────────
void OLEDDISPLAY::_drawWaterLevel(uint8_t frame, bool fullRedraw) {
  float ratio;
  if (frame < 20) {
    ratio = frame / 19.0f;
  } else {
    ratio = 1.0f - (frame - 20) / 19.0f;
  }

  int16_t fillH    = (int16_t)(ratio * FILL_MAX_H);
  int16_t waterTop = FILL_BOTTOM - fillH;

  if (!fullRedraw && waterTop == _prevWaterTop) return;

  if (fullRedraw || waterTop < _prevWaterTop) {
    int16_t eraseH = fullRedraw ? (FILL_MAX_H - fillH)
                                : (_prevWaterTop - waterTop);

    if (!fullRedraw && eraseH > 0) {
      _display.fillRect(FILL_X, waterTop, FILL_W, eraseH, COL_BG);
    } else if (fullRedraw) {
      _display.fillRect(FILL_X, FILL_BOTTOM - FILL_MAX_H,
                        FILL_W, FILL_MAX_H, COL_BG);
    }

    if (fillH > 0) {
      _display.fillRect(FILL_X, waterTop, FILL_W, fillH, COL_WATER);
      _display.drawFastHLine(FILL_X + 2, waterTop, FILL_W - 4, 0x3DFF);
    }

  } else {
    int16_t drainTop = _prevWaterTop;
    int16_t drainH   = waterTop - _prevWaterTop;
    _display.fillRect(FILL_X, drainTop, FILL_W, drainH, COL_BG);

    if (fillH > 0) {
      _display.drawFastHLine(FILL_X + 2, waterTop, FILL_W - 4, 0x3DFF);
    }
  }

  _display.drawRect(BTL_CX - BODY_W/2, BODY_Y, BODY_W, BODY_H, COL_WHITE);
  _prevWaterTop = waterTop;
}

// ─────────────────────────────────────────────
// IDLE ANIMATION TICK
// ─────────────────────────────────────────────
void OLEDDISPLAY::_tickIdleAnimation() {
  _drawWaterLevel(_idleFrame, false);
  _idleFrame = (_idleFrame + 1) % 40;
}

// ─────────────────────────────────────────────
// READY SCREEN
// ─────────────────────────────────────────────
void OLEDDISPLAY::_drawReadyScreen() {
  _display.setTextSize(1);
  _display.setTextColor(0x8410);
  _display.setCursor(10, 30);
  _display.print("STATUS");

  _display.setTextSize(2);
  _display.setTextColor(COL_GREEN);
  _display.setCursor(10, 44);
  _display.print("CUP DETECTED");

  _display.drawLine(10, 68, 230, 68, COL_DARK);

  _display.setTextSize(2);
  _display.setTextColor(COL_ACCENT);
  _display.setCursor(10, 100);
  _display.print("PRESS BUTTON");

  _display.setCursor(10, 124);
  _display.print("TO DISPENSE");

  _display.drawLine(10, 155, 230, 155, COL_DARK);

  _display.setTextSize(1);
  _display.setTextColor(COL_WHITE);
  _display.setCursor(10, 165);
  _display.print("Scan complete.");
  _display.setCursor(10, 178);
  _display.print("Waiting for your input...");
}