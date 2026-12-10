// U8g2lib.h (web) - La U8g2 real (su núcleo en C) con la misma interfaz que
// en Arduino. sendBuffer() deja la imagen en pantallaWeb para que JS la pinte.
#pragma once
#include "Arduino.h"
extern "C" {
#include "u8g2.h"
}

#ifndef U8X8_PIN_NONE
#define U8X8_PIN_NONE 255
#endif
extern uint8_t pantallaWeb[128 * 128 / 8];

class U8G2_SH1107_PIMORONI_128X128_F_HW_I2C {
 public:
  u8g2_t u8g2;
  // En la web se dibuja sin rotar (R0): la rotación solo era por el montaje físico
  U8G2_SH1107_PIMORONI_128X128_F_HW_I2C(const u8g2_cb_t*, int, int, int) {
    u8g2_Setup_sh1107_pimoroni_128x128_f(&u8g2, U8G2_R0, u8x8_byte_empty, u8x8_dummy_cb);
    u8g2_SetFontPosBaseline(&u8g2);
    u8g2_SetFontMode(&u8g2, 1);
  }
  void begin() {}
  void setI2CAddress(uint8_t) {}
  void setBusClock(uint32_t) {}

  void clearBuffer() { u8g2_ClearBuffer(&u8g2); }
  void sendBuffer() { memcpy(pantallaWeb, u8g2_GetBufferPtr(&u8g2), sizeof(pantallaWeb)); }
  uint8_t* getBufferPtr() { return u8g2_GetBufferPtr(&u8g2); }

  void setFont(const uint8_t* f) { u8g2_SetFont(&u8g2, f); }
  void setFontMode(uint8_t m) { u8g2_SetFontMode(&u8g2, m); }
  void setDrawColor(uint8_t c) { u8g2_SetDrawColor(&u8g2, c); }
  void setClipWindow(int x0, int y0, int x1, int y1) { u8g2_SetClipWindow(&u8g2, x0, y0, x1, y1); }
  void setMaxClipWindow() { u8g2_SetMaxClipWindow(&u8g2); }

  void drawPixel(int x, int y) { u8g2_DrawPixel(&u8g2, x, y); }
  void drawHLine(int x, int y, int w) { u8g2_DrawHLine(&u8g2, x, y, w); }
  void drawVLine(int x, int y, int h) { u8g2_DrawVLine(&u8g2, x, y, h); }
  void drawLine(int x0, int y0, int x1, int y1) { u8g2_DrawLine(&u8g2, x0, y0, x1, y1); }
  void drawBox(int x, int y, int w, int h) { u8g2_DrawBox(&u8g2, x, y, w, h); }
  void drawFrame(int x, int y, int w, int h) { u8g2_DrawFrame(&u8g2, x, y, w, h); }
  void drawRBox(int x, int y, int w, int h, int r) { u8g2_DrawRBox(&u8g2, x, y, w, h, r); }
  void drawRFrame(int x, int y, int w, int h, int r) { u8g2_DrawRFrame(&u8g2, x, y, w, h, r); }
  void drawCircle(int x, int y, int r, uint8_t o = U8G2_DRAW_ALL) { u8g2_DrawCircle(&u8g2, x, y, r, o); }
  void drawDisc(int x, int y, int r, uint8_t o = U8G2_DRAW_ALL) { u8g2_DrawDisc(&u8g2, x, y, r, o); }
  void drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2) { u8g2_DrawTriangle(&u8g2, x0, y0, x1, y1, x2, y2); }
  void drawXBM(int x, int y, int w, int h, const uint8_t* b) { u8g2_DrawXBM(&u8g2, x, y, w, h, b); }
  void drawXBMP(int x, int y, int w, int h, const uint8_t* b) { u8g2_DrawXBMP(&u8g2, x, y, w, h, b); }
  int drawStr(int x, int y, const char* s) { return u8g2_DrawStr(&u8g2, x, y, s); }
  int drawUTF8(int x, int y, const char* s) { return u8g2_DrawUTF8(&u8g2, x, y, s); }
  int getStrWidth(const char* s) { return u8g2_GetStrWidth(&u8g2, s); }
  int getUTF8Width(const char* s) { return u8g2_GetUTF8Width(&u8g2, s); }
};
