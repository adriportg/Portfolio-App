// pantalla_proyectos.cpp - Lista de proyectos y ficha de cada uno.

#include "pantallas.h"
#include "dibujo.h"
#include "estado.h"

struct Proyecto {
  const char* nombre;
  const char* categoria;
  const char* resumen;
};

static const Proyecto PROYECTOS[] = {
  { "Mando holograma", "Electrónica",
    "Mando multimedia USB con ESP32-S2 y OLED reflejada en metacrilato a 45º. Teclado HID, menús, juegos y programa de PC en Python." },
  { "Ambilight", "Electrónica",
    "Iluminación reactiva para el monitor con ESP32: los LED copian los colores de los bordes de la pantalla." },
  { "Espresso por peso", "Automatización",
    "Automatización de una cafetera HiBREW H10A: el café se corta solo al llegar al peso objetivo." },
  { "Sim racing", "Periféricos",
    "Montaje del puesto de conducción y periféricos caseros a medida." },
};
const int N_PROYECTOS = sizeof(PROYECTOS) / sizeof(PROYECTOS[0]);

// La versión web la sustituye para abrir el panel de fotos
__attribute__((weak)) void avisarProyectoAbierto(int) {}

void proyectosGiro(int pasos) {
  portENTER_CRITICAL(&stMux);
  if (!st.proyAbierto)
    st.proySel = ((st.proySel + pasos) % N_PROYECTOS + N_PROYECTOS) % N_PROYECTOS;
  portEXIT_CRITICAL(&stMux);
}

void proyectosPulsar() {
  if (!st.proyAbierto) {
    portENTER_CRITICAL(&stMux);
    st.proyAbierto = true;
    portEXIT_CRITICAL(&stMux);
  } else {
    avisarProyectoAbierto(st.proySel);
  }
}

bool proyectosAtras() {
  if (!st.proyAbierto) return false;
  portENTER_CRITICAL(&stMux);
  st.proyAbierto = false;
  portEXIT_CRITICAL(&stMux);
  return true;
}

// centrado() y lineaPunteada() desplazadas ox píxeles, para la transición
static void centradoX(int ox, int y, const char* txt) {
  u8g2.drawUTF8(ox + (128 - u8g2.getUTF8Width(txt)) / 2, y, txt);
}
static void punteadaX(int ox, int y) {
  for (int x = 0; x < 128; x += 3) u8g2.drawPixel(ox + x, y);
}

static void dibujarLista(const Estado& e, int ox) {
  static float scroll = 0;
  float objetivo = e.proySel * 24.0f;
  if (fabsf(objetivo - scroll) > 24 * 2.5f) scroll = objetivo;
  scroll += (objetivo - scroll) * 0.35f;

  u8g2.setFont(u8g2_font_6x10_tf);
  centradoX(ox, 10, "PROYECTOS");
  punteadaX(ox, 14);

  const int cy = 62;
  u8g2.setClipWindow(0, 16, 128, 112);
  u8g2.drawRBox(ox + 4, cy - 11, 120, 22, 5);
  for (int i = 0; i < N_PROYECTOS; i++) {
    int y = cy + i * 24 - (int)scroll;
    if (y < 8 || y > 124) continue;
    bool dentro = abs(y - cy) < 11;
    u8g2.setDrawColor(dentro ? 0 : 1);
    u8g2.setFont(u8g2_font_helvB08_tf);
    u8g2.drawUTF8(ox + 10, y + 1, PROYECTOS[i].nombre);
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawUTF8(ox + 10, y + 8, PROYECTOS[i].categoria);
  }
  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();

  int x0 = 64 - N_PROYECTOS * 3;
  for (int i = 0; i < N_PROYECTOS; i++) {
    if (i == e.proySel) u8g2.drawBox(ox + x0 + i * 6, 116, 3, 3);
    else u8g2.drawPixel(ox + x0 + i * 6 + 1, 117);
  }
  u8g2.setFont(u8g2_font_4x6_tf);
  centradoX(ox, 126, "gira: elegir   pulsa: abrir");
}

static void dibujarFicha(const Estado& e, int ox, uint32_t ahora) {
  const Proyecto& p = PROYECTOS[e.proySel];

  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawUTF8(ox + 2, 7, p.categoria);
  u8g2.setFont(u8g2_font_helvB10_tf);
  if (ox == 0) marquesina(0, 22, 128, 11, p.nombre, ahora);
  else u8g2.drawUTF8(ox + 2, 22, p.nombre);
  punteadaX(ox, 27);

  u8g2.setFont(u8g2_font_5x8_tf);
  textoAjustado(ox + 3, 39, 122, 9, 8, p.resumen);

  u8g2.setFont(u8g2_font_4x6_tf);
  centradoX(ox, 126, "pulsa: fotos   mantén: volver");
}

void pantallaProyectos(const Estado& e, uint32_t ahora) {
  static bool abiertoAntes = false;
  static uint32_t tCambio = 0;
  if (e.proyAbierto != abiertoAntes) { abiertoAntes = e.proyAbierto; tCambio = ahora; }

  // La ficha entra por la derecha y la lista sale por la izquierda (y al revés)
  const uint32_t ANIM_MS = 220;
  float t = min(1.0f, (ahora - tCambio) / (float)ANIM_MS);
  t = 1 - (1 - t) * (1 - t) * (1 - t);
  int desp = (int)((1 - t) * 128);

  if (e.proyAbierto) {
    if (desp > 0) dibujarLista(e, -128 + desp);
    dibujarFicha(e, desp, ahora);
  } else {
    if (desp > 0) dibujarFicha(e, 128 - desp, ahora);
    dibujarLista(e, desp > 0 ? -desp : 0);
  }
}
