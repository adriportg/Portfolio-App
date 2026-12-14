// pantalla_proyectos.cpp - Lista de proyectos y ficha de cada uno.

#include "pantallas.h"
#include "dibujo.h"
#include "estado.h"
#include <math.h>
#include <stdio.h>
#include "fotos.h"

struct Proyecto {
  const char* nombre;
  const char* categoria;
  const char* resumen;
  const uint8_t* const* fotos;
  int nFotos;
};

static const Proyecto PROYECTOS[] = {
  { "SmartShoppingList", "TFG",
    "Comparador que busca la cesta de la compra más barata según dónde vives. Recoge precios de varios supermercados con web scraping, ordena sus catálogos con modelos de "
    "lenguaje pequeños y calcula la mejor combinación con OR-Tools. Backend en Python con FastAPI, front en Vue 3 y todo en Docker. Fue calificado con un 10. Para mayor "
    "detalle, puede consultarse la memoria del proyecto en mi perfil de LinkedIn.",
    FOTOS_PROYTFG, N_FOTOS_PROYTFG },
  { "Mando holograma", "Proyectos maker",
    "Este proyecto consiste en un controlador multimedia USB, fue construido con ESP32-S2 y una pantalla OLED la cual refleja la imagen en un metacrilato, creando el efecto "
    "holográfico (Pepper's Ghost). El mando cuenta con diferentes menús aparte del control multimedia, como reloj, calendario, avisos de Windows y algunos juegos. Todas estas "
    "funciones son controladas mediante tres switches mecánicos y un encoder. Este mando es en el que me he inspirado para realizar este portfolio web.",
    FOTOS_MANDO, N_FOTOS_MANDO },
  { "Portfolio web", "Programación",
    "Este proyecto consiste en un portfolio web personal, construido con HTML, CSS y JavaScript. El objetivo era crear una presentación profesional de mis proyectos y habilidades. "
    "El dispositivo que simula es un hardware que construí como un proyecto maker. Parte del código de este proyecto está reutilizado del firmware del mando holográfico real el "
    "cual está compilado a WebAssembly.",
    nullptr, 0 },
  { "Vault de memoria IA", "Programación",
    "Un único vault de Obsidian en Markdown que funciona como memoria compartida para todas mis IAs. Se organiza con el método PARA y unas carpetas operativas (Entrada, "
    "Diario, Recuerdos y Agentes), y un archivo común de instrucciones fija las reglas de cada agente. Los agentes de Claude trabajan por proyecto y dejan un resumen de "
    "cada sesión. Cada mañana, un script de Python con un modelo local de Ollama redacta el log del día anterior y el planning del día. Todo sincronizado con GitHub.",
    FOTOS_PROYVAULT, N_FOTOS_PROYVAULT },
  { "Otros proyectos", "Proyectos maker",
    "- Simulador de conducción: montaje de un volante y pedales de simracing a partir de un diseño abierto de DAZ projects (https://dazprojects.com). Aunque no es un diseño propio "
    "de hardware ni de software, me sirvió para aprender y mejorar mis habilidades de montaje, soldadura y configuración, además de conocer mejor el proceso de diseño y fabricación "
    "de productos electrónicos.",
    nullptr, 0 },
};
const int N_PROYECTOS = sizeof(PROYECTOS) / sizeof(PROYECTOS[0]);

static const int FOTO_ANCHO = 128;
static const int FOTO_ALTO  = 56;

static const int ALTO_LINEA_FICHA = 9;
static int totalLineasFicha = 0;

void proyectosGiro(int pasos) {
  portENTER_CRITICAL(&stMux);
  if (!st.proyAbierto) {
    st.proySel = ((st.proySel + pasos) % N_PROYECTOS + N_PROYECTOS) % N_PROYECTOS;
  } else {
    const int Y0_CONT = 25;
    const int Y1_CONT = 118;
    const int lineasVisibles = (Y1_CONT - Y0_CONT) / ALTO_LINEA_FICHA;
    int maxScroll = max(0, totalLineasFicha - lineasVisibles);
    st.proyScroll = constrain(st.proyScroll + pasos, 0, maxScroll);
  }
  portEXIT_CRITICAL(&stMux);
}

void proyectosPulsar() {
  portENTER_CRITICAL(&stMux);
  if (!st.proyAbierto) {
    st.proyAbierto = true;
    st.proyScroll = 0;
    st.proyFoto = 0;
  } else {
    int total = PROYECTOS[st.proySel].nFotos;
    if (total > 0) {
      st.proyFoto = (st.proyFoto + 1) % total;
      st.proyScroll = 0;
    }
  }
  portEXIT_CRITICAL(&stMux);
}

bool proyectosAtras() {
  if (!st.proyAbierto) return false;
  portENTER_CRITICAL(&stMux);
  st.proyAbierto = false;
  st.proyScroll = 0;
  st.proyFoto = 0;
  portEXIT_CRITICAL(&stMux);
  return true;
}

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

  if (p.fotos && p.nFotos > 0) {
    int idxFoto = ((e.proyFoto % p.nFotos) + p.nFotos) % p.nFotos;
    char contador[12];
    snprintf(contador, sizeof(contador), "%d/%d", idxFoto + 1, p.nFotos);
    int wCont = u8g2.getUTF8Width(contador);
    u8g2.drawUTF8(ox + 126 - wCont, 7, contador);
  }

  // Título y línea punteada
  u8g2.setFont(u8g2_font_helvB10_tf);
  if (ox == 0) marquesina(0, 20, 128, 11, p.nombre, ahora);
  else u8g2.drawUTF8(ox + 2, 20, p.nombre);
  punteadaX(ox, 23);

  // Scroll suave compartido por foto + texto
  static float scrollSuave = 0.0f;
  float objetivo = (float)e.proyScroll;
  if (fabsf(objetivo - scrollSuave) > 12.0f) scrollSuave = objetivo;
  scrollSuave += (objetivo - scrollSuave) * 0.35f;
  int despY = (int)(scrollSuave * ALTO_LINEA_FICHA);

  const int Y0_CONT = 25;
  const int Y1_CONT = 118;

  u8g2.setClipWindow(0, Y0_CONT, 128, Y1_CONT);

  int yFoto = Y0_CONT - despY;
  int yTextoBase = Y0_CONT + 7 - despY;
  int lineasFoto = 0;

  if (p.fotos && p.nFotos > 0) {
    int idxFoto = ((e.proyFoto % p.nFotos) + p.nFotos) % p.nFotos;
    u8g2.drawXBMP(ox, yFoto, FOTO_ANCHO, FOTO_ALTO, p.fotos[idxFoto]);
    yTextoBase = yFoto + FOTO_ALTO + 4 + 7;
    lineasFoto = (FOTO_ALTO + 4 + ALTO_LINEA_FICHA - 1) / ALTO_LINEA_FICHA;
  }

  u8g2.setFont(u8g2_font_5x8_tf);
  int usadas = textoAjustado(ox + 3, yTextoBase, 122, ALTO_LINEA_FICHA, 30, p.resumen);

  u8g2.setMaxClipWindow();

  if (ox == 0) {
    totalLineasFicha = lineasFoto + usadas;
  }

  u8g2.setFont(u8g2_font_4x6_tf);
    centradoX(ox, 126, (p.fotos && p.nFotos > 0) ? "gira: scroll  pulsa: foto" : "gira: scroll");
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