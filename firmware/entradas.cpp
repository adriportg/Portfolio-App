// entradas.cpp - Lee botones y encoder y decide qué hacer según la pantalla.
// Regla general: pulsación larga = subir un nivel (ficha -> lista -> menú -> portada).
#include "entradas.h"
#include "config.h"
#include "estado.h"
#include "pantallas.h"
#include "juegos.h"

// Encoder por interrupciones: cada cambio de CLK/DT se decodifica con la tabla
static volatile int32_t encAcum = 0;
static volatile uint8_t encEstado = 0;
static portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;
DRAM_ATTR static const int8_t TABLA_ENC[16] = {
  0, -1,  1,  0,
  1,  0,  0, -1,
 -1,  0,  0,  1,
  0,  1, -1,  0
};

static void IRAM_ATTR isrEncoder() {
  uint8_t ab = (digitalRead(ENC_CLK) << 1) | digitalRead(ENC_DT);
  portENTER_CRITICAL_ISR(&encMux);
  encEstado = ((encEstado << 2) | ab) & 0x0F;
  encAcum += TABLA_ENC[encEstado];
  portEXIT_CRITICAL_ISR(&encMux);
}

struct Boton {
  int pin;
  bool estable;
  bool lectura;
  uint32_t t;
  uint32_t tPulsado;
};
static Boton bPrev = { BTN_PREV, HIGH, HIGH, 0, 0 };
static Boton bPlay = { BTN_PLAY, HIGH, HIGH, 0, 0 };
static Boton bNext = { BTN_NEXT, HIGH, HIGH, 0, 0 };
static Boton bEnc  = { ENC_SW,   HIGH, HIGH, 0, 0 };

// Antirrebote. Devuelve 1 al pulsar, 2 al soltar y 0 si no hay cambio
static int actualizarBoton(Boton& b, uint32_t ahora) {
  bool lect = digitalRead(b.pin);
  if (lect != b.lectura) { b.lectura = lect; b.t = ahora; }
  if ((ahora - b.t) > ANTIRREBOTE_MS && lect != b.estable) {
    b.estable = lect;
    if (b.estable == LOW) { b.tPulsado = ahora; return 1; }
    return 2;
  }
  return 0;
}

static void moverMenu(int pasos) {
  portENTER_CRITICAL(&stMux);
  st.menuSel = ((st.menuSel + pasos) % N_MENU + N_MENU) % N_MENU;
  portEXIT_CRITICAL(&stMux);
}

static void tecla(Accion a) {
  switch (st.modo) {
    case M_CONTACTO:
      if (a == A_PLAY) abrirMenu();
      else contactoGiro(a == A_NEXT ? 1 : -1);
      return;
    case M_SOBREMI:
      if (a == A_PLAY) return;
      else sobremiGiro(a == A_NEXT ? 1 : -1);
      return;
    case M_MENU:
      if (a == A_PLAY) abrirModo(MODOS_MENU[st.menuSel]);
      else moverMenu(a == A_NEXT ? 1 : -1);
      return;
    case M_JUEGOS:
      juegosBoton(a);
      return;
    case M_PROYECTOS:
      if (a == A_PLAY) proyectosPulsar();
      else proyectosGiro(a == A_NEXT ? 1 : -1);
      return;
  }
}

static void encoderCorto() {
  switch (st.modo) {
    case M_CONTACTO:  abrirMenu(); return;
    case M_SOBREMI:   abrirMenu(); return;
    case M_MENU:      abrirModo(MODOS_MENU[st.menuSel]); return;
    case M_JUEGOS:    juegosCorto(); return;
    case M_PROYECTOS: proyectosPulsar(); return;
  }
}

static void encoderLargo() {
  switch (st.modo) {
    case M_CONTACTO:  abrirMenu(); return;
    case M_SOBREMI:   abrirMenu(); return;
    case M_MENU:      abrirModo(M_CONTACTO); return;
    case M_JUEGOS:    if (!juegosLargo()) abrirMenu(); return;
    case M_PROYECTOS: if (!proyectosAtras()) abrirMenu(); return;
  }
}

static void encoderGiro(int pasos) {
  switch (st.modo) {
    case M_CONTACTO:  contactoGiro(pasos); return;
    case M_SOBREMI:   sobremiGiro(pasos); return;
    case M_MENU:      moverMenu(pasos); return;
    case M_JUEGOS:    juegosGiro(pasos); return;
    case M_PROYECTOS: proyectosGiro(pasos); return;
  }
}

void iniciarEntradas() {
  pinMode(BTN_PREV, INPUT_PULLUP);
  pinMode(BTN_PLAY, INPUT_PULLUP);
  pinMode(BTN_NEXT, INPUT_PULLUP);
  pinMode(ENC_SW,   INPUT_PULLUP);
  pinMode(ENC_CLK,  INPUT_PULLUP);
  pinMode(ENC_DT,   INPUT_PULLUP);
  encEstado = (digitalRead(ENC_CLK) << 1) | digitalRead(ENC_DT);
  attachInterrupt(digitalPinToInterrupt(ENC_CLK), isrEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_DT),  isrEncoder, CHANGE);
}

void actualizarEntradas(uint32_t ahora) {
  static bool largoHecho = false;

  if (actualizarBoton(bPrev, ahora) == 2) tecla(A_PREV);
  if (actualizarBoton(bPlay, ahora) == 2) tecla(A_PLAY);
  if (actualizarBoton(bNext, ahora) == 2) tecla(A_NEXT);

  // Pulsación larga: salta al cumplir el tiempo, sin esperar a soltar
  int eEnc = actualizarBoton(bEnc, ahora);
  if (eEnc == 1) largoHecho = false;
  if (bEnc.estable == LOW && !largoHecho && ahora - bEnc.tPulsado > PULSACION_LARGA_MS) {
    largoHecho = true;
    encoderLargo();
  }
  if (eEnc == 2 && !largoHecho) encoderCorto();

  int32_t pasos;
  portENTER_CRITICAL(&encMux);
  pasos = encAcum / PASOS_POR_CLIC;
  encAcum -= pasos * PASOS_POR_CLIC;
  portEXIT_CRITICAL(&encMux);
  if (pasos) encoderGiro(pasos);
}
