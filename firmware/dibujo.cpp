// dibujo.cpp - Utilidades de dibujo comunes.

#include "dibujo.h"

TIPO_PANTALLA u8g2(ROTACION_PANTALLA, U8X8_PIN_NONE, PIN_SCL, PIN_SDA);

void centrado(int y, const char* txt) {
  u8g2.drawUTF8((128 - u8g2.getUTF8Width(txt)) / 2, y, txt);
}

void lineaPunteada(int y) {
  for (int x = 0; x < 128; x += 3) u8g2.drawPixel(x, y);
}

// Si el texto no cabe en "ancho", lo desplaza en bucle
void marquesina(int x0, int y, int ancho, int altoFuente, const char* txt, uint32_t ahora) {
  int w = u8g2.getUTF8Width(txt);
  if (w <= ancho) { u8g2.drawUTF8(x0 + (ancho - w) / 2, y, txt); return; }
  const int hueco = 30;
  int ciclo = w + hueco;
  int t = (ahora / 35) % (ciclo + 40);
  int off = t < 40 ? 0 : t - 40;
  u8g2.setClipWindow(x0, y - altoFuente, x0 + ancho, y + 3);
  u8g2.drawUTF8(x0 - off, y, txt);
  u8g2.drawUTF8(x0 - off + ciclo, y, txt);
  u8g2.setMaxClipWindow();
}

// Escribe el texto partiendo por palabras; si no cabe, termina en "...".
// Devuelve las líneas usadas.
int textoAjustado(int x, int y, int ancho, int altoLinea, int maxLineas, const char* txt) {
  char linea[80];
  int lineas = 0;
  const char* p = txt;
  while (*p && lineas < maxLineas) {
    while (*p == ' ') p++;
    int len = 0, corte = 0;
    while (p[len] && len < (int)sizeof(linea) - 1) {
      memcpy(linea, p, len + 1); linea[len + 1] = 0;
      if (u8g2.getUTF8Width(linea) > ancho) break;
      len++;
      if (p[len] == ' ' || p[len] == 0) corte = len;
    }
    if (!p[len]) corte = len;
    if (corte == 0) {
      corte = len;
      while (corte > 0 && (p[corte] & 0xC0) == 0x80) corte--;
      if (corte == 0) corte = 1;
    }
    memcpy(linea, p, corte); linea[corte] = 0;
    if (lineas == maxLineas - 1 && p[corte]) {
      while (corte > 0 && u8g2.getUTF8Width(linea) + u8g2.getStrWidth("...") > ancho) {
        corte--;
        while (corte > 0 && (p[corte] & 0xC0) == 0x80) corte--;
        linea[corte] = 0;
      }
      strcat(linea, "...");
    }
    u8g2.drawUTF8(x, y + lineas * altoLinea, linea);
    lineas++;
    p += corte;
  }
  return lineas;
}

void iconoMenu(Modo m, int x, int y) {
  switch (m) {
    case M_CONTACTO:  // sobre
      u8g2.drawFrame(x, y + 3, 13, 9);
      u8g2.drawLine(x, y + 3, x + 6, y + 8);
      u8g2.drawLine(x + 12, y + 3, x + 6, y + 8);
      break;
    case M_SOBREMI:   // persona
      u8g2.drawCircle(x + 5, y + 3, 2, U8G2_DRAW_ALL);
      u8g2.drawRFrame(x + 1, y + 7, 10, 4, 2);
      break;
    case M_JUEGOS:    // mando de juegos
      u8g2.drawRFrame(x, y + 3, 13, 8, 3);
      u8g2.drawHLine(x + 2, y + 7, 3); u8g2.drawVLine(x + 3, y + 6, 3);
      u8g2.drawPixel(x + 9, y + 6); u8g2.drawPixel(x + 10, y + 8);
      break;
    case M_PROYECTOS: // carpeta
      u8g2.drawFrame(x, y + 3, 13, 9);
      u8g2.drawHLine(x, y + 2, 5);
      u8g2.drawPixel(x + 5, y + 3);
      u8g2.drawHLine(x + 1, y + 5, 11);
      break;
    default:
      break;
  }
}

// Invierte cada fila (efecto espejo del holograma) y envía el buffer
void enviarPantalla() {
  if (ESPEJO) {
    uint8_t* buf = u8g2.getBufferPtr();
    for (int fila = 0; fila < 16; fila++) {
      uint8_t* p = buf + fila * 128;
      for (int i = 0; i < 64; i++) { uint8_t t = p[i]; p[i] = p[127 - i]; p[127 - i] = t; }
    }
  }
  u8g2.sendBuffer();
}
