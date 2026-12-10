// pantalla_menu.cpp - Menú principal con desplazamiento suave.

#include "pantallas.h"
#include "dibujo.h"
#include "estado.h"

void pantallaMenu(const Estado& e) {
  static float scroll = 0;
  float objetivo = e.menuSel * 24.0f;
  if (fabsf(objetivo - scroll) > 24 * 2.5f) scroll = objetivo;
  scroll += (objetivo - scroll) * 0.35f;

  u8g2.setFont(u8g2_font_6x10_tf);
  centrado(10, "MENÚ");
  lineaPunteada(14);

  const int cy = 62;
  u8g2.setClipWindow(0, 16, 128, 114);
  u8g2.drawRBox(6, cy - 11, 116, 22, 5);
  u8g2.setFont(u8g2_font_helvB10_tf);
  for (int i = 0; i < N_MENU; i++) {
    int y = cy + i * 24 - (int)scroll;
    if (y < 8 || y > 124) continue;
    bool dentro = abs(y - cy) < 11;
    u8g2.setDrawColor(dentro ? 0 : 1);
    iconoMenu(MODOS_MENU[i], 14, y - 6);
    u8g2.drawUTF8(34, y + 5, NOMBRES_MENU[i]);
  }
  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();

  u8g2.setFont(u8g2_font_4x6_tf);
  centrado(124, "pulsa: abrir   mantén: salir");
}
