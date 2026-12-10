#include "juegos.h"
#include "dibujo.h"
#include "efectos.h"

// Variables del juego
static float x;
static const int ANCHO_PALA = 30;
static const int ALTO_PALA = 7;
static const int Y_PALA = 118;
static const int SEPARACION = 2;
static const int ANCHO_B = 18;
static const int ALTO_B = 5;
static int PUNTOS = 0;
static int VIDAS = 3;
static float velx = 0;
static float vely = 0;
static float bolax = 64;
static float bolay = 100;
static const int RADIO_B = 2;
static const int FILAS = 5;
static const int COLUMNAS = 6;
static const int X0 = 4;
static const int Y0 = 18;
static int vida[FILAS][COLUMNAS];
static int ladrillosVivos = FILAS * COLUMNAS;
static int potencia = 0;
static uint32_t tInicioMedidor = 0;
static uint32_t tAhora = 0;
static int angulo = 0;
static int perforaciones;
static const int LARGO_MIRA = 30;
static int nivel = 1;
static uint32_t tGolpePala = 0;
static int recompensa = 10;
static int ox = 0;
static int oy = 0;
static const int LESTELA = 5;
static float estelaX[LESTELA];
static float estelaY[LESTELA];

enum FaseBreakout {
  ESPERANDO,
  APUNTANDO,
  JUGANDO,
  GAMEOVER,
  ALLDOWN,
  PAUSA
};
static FaseBreakout fase;

struct Ladrillo {
  int x, y;
};

static Ladrillo ladrilloXY(int fila, int colum) {
  Ladrillo ladrillo;
  ladrillo.x = X0 + colum * (ANCHO_B + SEPARACION);
  ladrillo.y = Y0 + fila * (ALTO_B + SEPARACION);
  return ladrillo;
}

static void nuevoNivel() {
  float factor = 1.0f + (nivel - 1) * 0.15;
  recompensa = 10 * factor;
  ladrillosVivos = FILAS * COLUMNAS;
  x = 64;
  bolax = x;
  bolay = Y_PALA - RADIO_B - 1;
  for (int fila = 0; fila < FILAS; fila++) {
    for (int colum = 0; colum < COLUMNAS; colum++) {
      int maxDureza = min(nivel, 3);
      vida[fila][colum] = random(1, maxDureza + 1);
    }
  }
  fase = ESPERANDO;
}

static void comprobarColision() {
  if (bolax - RADIO_B <= 1) {
    velx = fabs(velx);
    bolax = 1 + RADIO_B;
  }
  if (bolax + RADIO_B >= 126) {
    velx = -fabs(velx);
    bolax = 126 - RADIO_B;
  }
  if (bolay - RADIO_B <= 15) {
    vely = fabs(vely);
    bolay = 15 + RADIO_B;
  }
  if (bolay - RADIO_B > 127) {
    if (--VIDAS > 0) {
      fase = ESPERANDO;
      temblorEmpezar(tAhora, 250);
    } else fase = GAMEOVER;
  }

  bool roto = false;
  for (int i = 0; i < FILAS && !roto; i++) {
    int fila = (vely < 0) ? (FILAS - 1 - i) : i;
    for (int colum = 0; colum < COLUMNAS && !roto; colum++) {
      Ladrillo lad = ladrilloXY(fila, colum);
      if (!((bolax + RADIO_B) < lad.x || (bolax - RADIO_B) > (lad.x + ANCHO_B))) {
        if (!((bolay + RADIO_B) < lad.y || (bolay - RADIO_B) > (lad.y + ALTO_B))) {
          if (vida[fila][colum] > 0) {
            vida[fila][colum]--;
            roto = true;

            if (vida[fila][colum] == 0) {
              PUNTOS += recompensa;
              ladrillosVivos--;
              explosion(lad.x + ANCHO_B / 2, lad.y + ALTO_B / 2, 8);
              char txt[8];
              snprintf(txt, sizeof(txt), "+%d", recompensa);
              textoFlotante(lad.x, lad.y, txt, tAhora, false);
              if (perforaciones > 0) perforaciones--;
              else vely = -vely;
            } else {
              vely = -vely;
            }
          }
        }
      }
    }
  }

  if (!((bolax + RADIO_B) < (x - ANCHO_PALA / 2) || (bolax - RADIO_B) > (x + ANCHO_PALA / 2))) {
    if ((bolay + RADIO_B) >= Y_PALA && !((bolay - RADIO_B) > (Y_PALA + ALTO_PALA)) && vely > 0) {
      float impacto = (bolax - x) / (ANCHO_PALA / 2.0f);
      impacto = constrain(impacto, -1.0f, 1.0f);
      float anguloRebote = impacto * 60;
      float vel = sqrtf(velx * velx + vely * vely);
      velx = vel * sinf(anguloRebote * PI / 180);
      vely = -vel * cosf(anguloRebote * PI / 180);
      bolay = Y_PALA - RADIO_B - 1;
      perforaciones = 0;

      tGolpePala = tAhora;
    }
  }
}

static void iniciar() {
  efectosLimpiar();
  PUNTOS = 0;
  VIDAS = 3;
  nivel = 1;
  recompensa = 10;
  nuevoNivel();
}

static void giro(int pasos) {
  if (fase == PAUSA) return;
  x += pasos * 4;
  x = constrain(x, ANCHO_PALA / 2.0f, 128 - ANCHO_PALA / 2.0f);  // que no se salga
}

static void pulsar() {
  switch (fase) {
    case GAMEOVER:
      iniciar();
      break;
    case JUGANDO:
      fase = PAUSA;
      break;
    case PAUSA:
      fase = JUGANDO;
      break;
    case ALLDOWN:
      nuevoNivel();
      break;
    default:
      break;
  }
}

static void lanzar() {
  float factor = 1.0f + (nivel - 1) * 0.15;
  int velocidad = (40 + potencia * 80 / 100) * factor;
  float rad = angulo * PI / 180;
  velx = velocidad * sinf(rad);
  vely = -velocidad * cosf(rad);
  fase = JUGANDO;
  perforaciones = potencia / 40;
}

static void dibujarMira(bool conPotencia) {
  float rad = angulo * PI / 180;
  float dx = sinf(rad);
  float dy = -cosf(rad);

  for (int d = 4; d <= LARGO_MIRA; d += 3) {
    u8g2.drawPixel(bolax + dx * d, bolay + dy * d);
  }
  u8g2.drawDisc(bolax + dx * (LARGO_MIRA + 3), bolay + dy * (LARGO_MIRA + 3), 1);

  if (conPotencia) {
    float largo = LARGO_MIRA * potencia / 100.0f;
    float lx = -dy, ly = dx;
    for (int k = -1; k <= 1; k++) {
      u8g2.drawLine(bolax + lx * k, bolay + ly * k,
                    bolax + lx * k + dx * largo, bolay + ly * k + dy * largo);
    }
  }
}

static void boton(Accion a) {
  switch (fase) {
    case ESPERANDO:
      switch (a) {
        case A_PREV:
          angulo = constrain(angulo - 5, -60, 60);
          break;
        case A_PLAY:
          fase = APUNTANDO;
          tInicioMedidor = tAhora;
          break;
        case A_NEXT:
          angulo = constrain(angulo + 5, -60, 60);
          break;
        default:
          break;
      }
      break;

    case APUNTANDO:
      if (a == A_PLAY) lanzar();

      break;

    case GAMEOVER:
      if (a == A_PLAY) iniciar();

      break;

    case ALLDOWN:
      if (a == A_PLAY) nuevoNivel();
      break;

    case PAUSA:
      if (a == A_PLAY) fase = JUGANDO;

      break;

    default:
      break;
  }
}

static void bloqueRayado(int x, int y, int w, int h) {
  u8g2.drawFrame(x, y, w, h);
  for (int yy = y + 2; yy < y + h - 1; yy += 2) {
    u8g2.drawHLine(x + 1, yy, w - 2);
  }
}

static void fotograma(uint32_t ahora, float dt) {
  u8g2.setFont(u8g2_font_6x10_tf);

  temblorActual(ahora, ox, oy);

  u8g2.drawFrame(0 + ox, 14 + oy, 128, 114);

  tAhora = ahora;

  switch (fase) {
    case ESPERANDO:
      bolax = x;
      bolay = Y_PALA - RADIO_B - 1;
      dibujarMira(false);
      break;

    case APUNTANDO:
      {
        bolax = x;
        bolay = Y_PALA - RADIO_B - 1;
        uint32_t t = (ahora - tInicioMedidor) % 2000;  // 0..1999, se repite cada 2 s
        if (t < 1000) potencia = t / 10;               // primer segundo: sube 0 -> 100
        else potencia = (2000 - t) / 10;               // segundo segundo: baja 100 -> 0
        dibujarMira(true);
        break;
      }

    case JUGANDO:
      {
        float rapidez = sqrtf(velx * velx + vely * vely);
        float distancia = rapidez * dt;
        int pasos = distancia / 2 + 1;
        for (int i = 0; i < pasos && fase == JUGANDO; i++) {
          bolax += velx * dt / pasos;
          bolay += vely * dt / pasos;
          comprobarColision();
        }

        for (int k = LESTELA - 1; k > 0; k--) {
          estelaX[k] = estelaX[k - 1];
          estelaY[k] = estelaY[k - 1];
        }
        estelaX[0] = bolax;
        estelaY[0] = bolay;

        break;
      }

    case GAMEOVER:
      {
        centrado(64, "GAME OVER");

        char puntos[16];
        snprintf(puntos, sizeof(puntos), "PUNTOS: %04d", PUNTOS);
        centrado(100, puntos);

        break;
      }

    case ALLDOWN:
      char level[16];
      snprintf(level, sizeof(level), "NIVEL: %02d", nivel);
      centrado(50, level);
      centrado(64, "ALL DOWN!");
      centrado(100, "Siguiente nivel...");

      break;

    case PAUSA:
      centrado(64, "PAUSE");

      break;
  }

  u8g2.drawDisc(bolax + ox, bolay + oy, RADIO_B);  // ox y oy manejan el temblor tras perder una vida

  if (fase == JUGANDO && potencia >= 60) {
    for (int i = 1; i < LESTELA; i++) {
      int xe = estelaX[i];
      int ye = estelaY[i];

      int l = random(-2, 3);
      int xe_ = xe + l + ox;

      int xdentro[2] = { xe_, xe };
      bool b = 0;
      if (0 < xe_ && xe_ < 127) b = 0;
      else b = 1;

      if (i <= 2 || (ahora / 60) % 2) u8g2.drawPixel(xdentro[b], ye);
    }
  }

  char puntos[16];
  snprintf(puntos, sizeof(puntos), "PUNTOS: %04d", PUNTOS);
  u8g2.drawStr(2 + ox, 10 + oy, puntos);

  for (int i = 0; i < VIDAS; i++) {
    u8g2.drawDisc(122 - i * 6 + ox, 6 + oy, 2);
  }

  int px = (int)x - ANCHO_PALA / 2;
  if (ahora - tGolpePala < 80) {
    u8g2.drawBox(px - 1 + ox, Y_PALA - 1 + oy, ANCHO_PALA + 2, ALTO_PALA + 2);
  } else {
    u8g2.drawBox(px + ox, Y_PALA + oy, ANCHO_PALA, ALTO_PALA);
  }

  // Ladrillos vivos
  for (int fila = 0; fila < FILAS; fila++) {
    for (int colum = 0; colum < COLUMNAS; colum++) {
      Ladrillo lad = ladrilloXY(fila, colum);

      switch (vida[fila][colum]) {
        case 1: u8g2.drawFrame(lad.x + ox, lad.y + oy, ANCHO_B, ALTO_B); break;  // 1 golpe: solo borde
        case 2: bloqueRayado(lad.x + ox, lad.y + oy, ANCHO_B, ALTO_B); break;    // 2 golpes: rayado
        case 3: u8g2.drawBox(lad.x + ox, lad.y + oy, ANCHO_B, ALTO_B); break;    // 3 golpes: relleno
      }
    }
  }

  particulasActualizar(dt);
  particulasDibujar(ox, oy);
  textosDibujar(ahora, ox, oy);

  if (ladrillosVivos == 0 && fase != ALLDOWN) {
    PUNTOS += 100;
    nivel++;
    fase = ALLDOWN;
  }
}

const Juego JUEGO_BREAKOUT = { "Breakout", iniciar, fotograma, giro, pulsar, boton };
