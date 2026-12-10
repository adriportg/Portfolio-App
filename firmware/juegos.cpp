// juegos.cpp - Lista de juegos y selector animado (el juego se encoge para elegir).

#include "juegos.h"
#include "dibujo.h"

static const Juego* const LISTA[] = {
  &JUEGO_BREAKOUT,
  &JUEGO_GYRUSS,
};
static const int N_JUEGOS = sizeof(LISTA) / sizeof(LISTA[0]);

static int actual = 0;
static bool iniciado[N_JUEGOS] = {};
static uint32_t tAnterior = 0;

enum FaseSelector { SEL_JUGANDO, SEL_ABRIENDO, SEL_ELIGIENDO, SEL_CERRANDO };
static FaseSelector faseSel = SEL_JUGANDO;
static int seleccion = 0;
static uint32_t tAnim = 0;
static const uint32_t ANIM_MS = 250;
static const float ESCALA_MIN = 0.55f;
static uint8_t foto[128 * 128 / 8];

// Las entradas llegan desde otra tarea: se apuntan aquí y la pantalla las consume
static portMUX_TYPE recMux = portMUX_INITIALIZER_UNLOCKED;
static int recGiro = 0;
static int recPulsar = 0;
static int recLargo = 0;
static int recBoton[3] = { 0, 0, 0 };

void juegosGiro(int pasos) {
  portENTER_CRITICAL(&recMux);
  recGiro += pasos;
  portEXIT_CRITICAL(&recMux);
}

void juegosCorto() {
  portENTER_CRITICAL(&recMux);
  recPulsar++;
  portEXIT_CRITICAL(&recMux);
}

void juegosBoton(Accion a) {
  portENTER_CRITICAL(&recMux);
  if (a == A_PREV) recBoton[0]++;
  if (a == A_PLAY) recBoton[1]++;
  if (a == A_NEXT) recBoton[2]++;
  portEXIT_CRITICAL(&recMux);
}

bool juegosLargo() {
  if (faseSel == SEL_ELIGIENDO) {
    faseSel = SEL_JUGANDO;
    return false;
  }
  portENTER_CRITICAL(&recMux);
  recLargo++;
  portEXIT_CRITICAL(&recMux);
  return true;
}

static bool leerPixel(const uint8_t* buf, int x, int y) {
  return buf[(y >> 3) * 128 + x] & (1 << (y & 7));
}
static void encenderPixel(uint8_t* buf, int x, int y) {
  buf[(y >> 3) * 128 + x] |= (1 << (y & 7));
}

// Copia la captura del juego (foto) reducida al centro de la pantalla
static void dibujarEncogido(float escala) {
  uint8_t* pantalla = u8g2.getBufferPtr();
  int lado = (int)(128 * escala);
  int margen = (128 - lado) / 2;
  for (int dy = 0; dy < lado; dy++) {
    for (int dx = 0; dx < lado; dx++) {
      int sx = dx * 128 / lado;
      int sy = dy * 128 / lado;
      if (leerPixel(foto, sx, sy)) encenderPixel(pantalla, margen + dx, margen + dy);
    }
  }
  if (escala < 0.99f) u8g2.drawFrame(margen - 2, margen - 2, lado + 4, lado + 4);
}

static void prepararJuego(int i) {
  if (!iniciado[i]) {
    LISTA[i]->iniciar();
    iniciado[i] = true;
  }
}

static int vuelta(int n) {
  return ((n % N_JUEGOS) + N_JUEGOS) % N_JUEGOS;
}

void pantallaJuegos(uint32_t ahora) {
  int giro, pulsar, largo, boton[3];
  portENTER_CRITICAL(&recMux);
  giro = recGiro; pulsar = recPulsar; largo = recLargo;
  for (int i = 0; i < 3; i++) { boton[i] = recBoton[i]; recBoton[i] = 0; }
  recGiro = 0; recPulsar = 0; recLargo = 0;
  portEXIT_CRITICAL(&recMux);

  float dt = (ahora - tAnterior) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  tAnterior = ahora;

  if (faseSel == SEL_JUGANDO) {
    const Juego* j = LISTA[actual];
    if (!iniciado[actual]) {
      prepararJuego(actual);
      giro = pulsar = 0;
      boton[0] = boton[1] = boton[2] = 0;
    }
    if (largo) {
      faseSel = SEL_ABRIENDO;
      tAnim = ahora;
      seleccion = actual;
      j->fotograma(ahora, 0);
      return;
    }
    if (giro && j->giro) j->giro(giro);
    while (pulsar-- > 0 && j->pulsar) j->pulsar();
    const Accion acciones[3] = { A_PREV, A_PLAY, A_NEXT };
    for (int i = 0; i < 3; i++)
      while (boton[i]-- > 0 && j->boton) j->boton(acciones[i]);
    j->fotograma(ahora, dt);
    return;
  }

  if (faseSel == SEL_ELIGIENDO) {
    seleccion = vuelta(seleccion + giro - boton[0] + boton[2]);
    if (pulsar || boton[1]) { faseSel = SEL_CERRANDO; tAnim = ahora; }
  }

  float p = min(1.0f, (ahora - tAnim) / (float)ANIM_MS);
  float escala = ESCALA_MIN;
  if (faseSel == SEL_ABRIENDO) escala = 1.0f - (1.0f - ESCALA_MIN) * p;
  if (faseSel == SEL_CERRANDO) escala = ESCALA_MIN + (1.0f - ESCALA_MIN) * p;

  // Se dibuja el juego normal, se captura y se repinta encogido
  prepararJuego(seleccion);
  LISTA[seleccion]->fotograma(ahora, 0);
  memcpy(foto, u8g2.getBufferPtr(), sizeof(foto));
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  dibujarEncogido(escala);

  if (faseSel == SEL_ELIGIENDO) {
    u8g2.drawTriangle(10, 64, 18, 56, 18, 72); 
    u8g2.drawTriangle(118, 64, 110, 56, 110, 72); 
    u8g2.setFont(u8g2_font_helvB10_tf);
    centrado(14, LISTA[seleccion]->nombre);
    u8g2.setFont(u8g2_font_4x6_tf);
    centrado(124, "pulsa: jugar   mantén: salir");
  }

  if (faseSel == SEL_ABRIENDO && p >= 1) faseSel = SEL_ELIGIENDO;
  if (faseSel == SEL_CERRANDO && p >= 1) {
    actual = seleccion;
    faseSel = SEL_JUGANDO;
  }
}
