#include "juegos.h"
#include "dibujo.h"
#include "efectos.h"

// Variables del juego
static float angNave;
static const int CX = 64;
static const int CY = 67;
static const int R_ORBITA = 50;
static int PUNTOS = 0;
static int VIDAS = 3;
static int ox = 0, oy = 0;
static const int MAX_DISPAROS = 6;
static const int MAX_ENEMIGOS = 8;
static float VEL_DISPARO = 90.0f;
static float timerSpawn = 0.0f;
static bool bombaLista = true;

enum FaseGyruss { JUGANDO,
                  PAUSA,
                  GAMEOVER };
static FaseGyruss fase = JUGANDO;

struct Punto {
  int x;
  int y;
};

struct Disparo {
  bool activo;
  float ang;
  float r;
};

struct Enemigo {
  bool activo;
  float ang;
  float r;
  float velAng;
};

static Disparo disparos[MAX_DISPAROS];

static Enemigo enemigos[MAX_ENEMIGOS];

static Punto polar(float ang, float r) {
  float rad = ang * PI / 180;
  Punto p;
  p.x = CX + r * cosf(rad);
  p.y = CY + r * sinf(rad);
  return p;
}

static void activarBomba(uint32_t ahora) {
  if (!bombaLista) return;
  bombaLista = false;
  temblorEmpezar(ahora, 250);
  for (int e = 0; e < MAX_ENEMIGOS; e++) {
    if (!enemigos[e].activo) continue;
    Punto pe = polar(enemigos[e].ang, enemigos[e].r);
    explosion(pe.x, pe.y, 8);
    enemigos[e].activo = false;
    PUNTOS += 100;
  }
}

static float velocidadEnemigoActual() {
  float vel = 10.0f + (PUNTOS / 500.0f) * 3.0f;
  return fminf(20.0f, vel);
}

static float intervaloSpawnActual() {
  float inv = 1.5f - (PUNTOS / 1000.0f) * 0.35f;
  return fmaxf(0.45f, inv);
}

static void iniciar() {
  efectosLimpiar();
  PUNTOS = 0;
  VIDAS = 3;
  fase = JUGANDO;
  angNave = -90.0f;
  bombaLista = true;
  for (int d = 0; d < MAX_DISPAROS; d++) {
    disparos[d] = { false, 0, R_ORBITA };
  }
  timerSpawn = 0.0f;
  for (int e = 0; e < MAX_ENEMIGOS; e++) {
    enemigos[e] = { false, 0, R_ORBITA, 0.0f };
  }
}

static void giro(int pasos) {
  if (fase != JUGANDO) return;
  angNave += pasos * 12;
  // Mantener el angulo entre 0 y 360 para que no crezca sin limite
  if (angNave >= 360) angNave -= 360;
  if (angNave < 0) angNave += 360;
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
    default:
      break;
  }
}

static void boton(Accion a) {
  switch (fase) {
    case JUGANDO:
      if (a == A_PLAY) {
        for (int i = 0; i < MAX_DISPAROS; i++) {
          if (!disparos[i].activo) {
            disparos[i] = { true, angNave, R_ORBITA };
            break;
          }
        }
      }
      if (a == A_PREV || a == A_NEXT) activarBomba(millis());

      break;

    case GAMEOVER:
      if (a == A_PLAY) iniciar();

      break;

    case PAUSA:
      if (a == A_PLAY) fase = JUGANDO;

      break;

    default:
      break;
  }
}

static void fotograma(uint32_t ahora, float dt) {
  u8g2.setFont(u8g2_font_6x10_tf);

  temblorActual(ahora, ox, oy);

  for (int a = 0; a < 360; a += 10) {
    Punto p = polar(a, R_ORBITA);
    u8g2.drawPixel(p.x + ox, p.y + oy);
  }

  estrellasFondo(CX, CY, dt);

  Punto punta = polar(angNave, R_ORBITA - 9);
  Punto izq = polar(angNave - 5, R_ORBITA + 3);
  Punto der = polar(angNave + 5, R_ORBITA + 3);
  u8g2.drawTriangle(punta.x + ox, punta.y + oy, izq.x + ox, izq.y + oy, der.x + ox, der.y + oy);

  char puntos[16];
  snprintf(puntos, sizeof(puntos), "PUNTOS: %04d", PUNTOS);
  u8g2.drawStr(2 + ox, 10 + oy, puntos);

  for (int i = 0; i < VIDAS; i++) {
    int vx = 122 - i * 7 + ox;
    int vy = 6 + oy;
    u8g2.drawTriangle(vx, vy - 3, vx - 2, vy + 2, vx + 2, vy + 2);
  }

  if (bombaLista) {
    u8g2.drawDisc(122 + ox, 14 + oy, 2);
  }

  if (fase == JUGANDO) {
    particulasActualizar(dt);

    if ((ahora / 50) % 2) {
      Punto pBase = polar(angNave, R_ORBITA + 3);
      Punto pLlama = polar(angNave, R_ORBITA + 7);
      u8g2.drawLine(pBase.x + ox, pBase.y + oy, pLlama.x + ox, pLlama.y + oy);
    }

    // Disparos
    for (int i = 0; i < MAX_DISPAROS; i++) {
      if (!disparos[i].activo) continue;

      disparos[i].r -= VEL_DISPARO * dt;

      if (disparos[i].r < 4.0f) {
        disparos[i].activo = false;
        continue;
      }

      float largo = 5.0f;
      if (disparos[i].r < 10.0f) {
        float t = (disparos[i].r - 4.0f) / 6.0f;
        if (t < 0.0f) t = 0.0f;
        largo = 5.0f * t;
      }

      Punto pPunta = polar(disparos[i].ang, disparos[i].r);

      if (largo >= 1.0f) {
        Punto pCola = polar(disparos[i].ang, disparos[i].r + largo);
        u8g2.drawLine(pPunta.x + ox, pPunta.y + oy, pCola.x + ox, pCola.y + oy);
      } else if ((ahora / 60) % 2) {
        u8g2.drawPixel(pPunta.x + ox, pPunta.y + oy);
      }
    }

    //enemigos
    timerSpawn += dt;
    float cadencia = intervaloSpawnActual();
    if (timerSpawn >= cadencia) {
      timerSpawn = 0.0f;
      for (int e = 0; e < MAX_ENEMIGOS; e++) {
        if (!enemigos[e].activo) {
          float angIni = (float)random(0, 360);
          float giroEspiral = (PUNTOS >= 200 && random(0, 100) < 55)
                                ? ((random(0, 2) == 0 ? 1.0f : -1.0f) * random(25, 56))
                                : 0.0f;
          enemigos[e] = { true, angIni, 2.0f, giroEspiral };
          break;
        }
      }
    }

    // Enemigos: movimiento, llegada a la órbita y dibujo
    float velEnem = velocidadEnemigoActual();
    for (int e = 0; e < MAX_ENEMIGOS; e++) {
      if (!enemigos[e].activo) continue;

      enemigos[e].r += velEnem * dt;
      enemigos[e].ang += enemigos[e].velAng * dt;

      if (enemigos[e].r >= R_ORBITA) {
        enemigos[e].activo = false;
        VIDAS--;
        temblorEmpezar(ahora, 250);
        if (VIDAS <= 0) {
          VIDAS = 0;
          fase = GAMEOVER;
        }
        continue;
      }

      float rEnem = enemigos[e].r;
      float angEnem = enemigos[e].ang;

      float s = 2.0f + (rEnem / (float)R_ORBITA) * 4.0f;
      float baseR = s * 0.7f;
      float rBase = fmaxf(1.0f, rEnem - baseR);
      float abertura = 6.0f + (rEnem / (float)R_ORBITA) * 4.0f;

      Punto pPunta = polar(angEnem, rEnem + s);
      Punto pIzq = polar(angEnem - abertura, rBase);
      Punto pDer = polar(angEnem + abertura, rBase);

      u8g2.drawTriangle(
        pPunta.x + ox, pPunta.y + oy,
        pIzq.x + ox, pIzq.y + oy,
        pDer.x + ox, pDer.y + oy);
    }

    // Colisiones disparo vs enemigo
    for (int i = 0; i < MAX_DISPAROS; i++) {
      if (!disparos[i].activo) continue;

      Punto pd = polar(disparos[i].ang, disparos[i].r);

      for (int e = 0; e < MAX_ENEMIGOS; e++) {
        if (!enemigos[e].activo) continue;

        Punto pe = polar(enemigos[e].ang, enemigos[e].r);
        int dx = pd.x - pe.x;
        int dy = pd.y - pe.y;
        int hitR = 4 + (int)(enemigos[e].r / 18.0f);

        if (dx * dx + dy * dy < hitR * hitR) {
          disparos[i].activo = false;
          enemigos[e].activo = false;

          explosion(pe.x, pe.y, 10);
          textoFlotante(pe.x, pe.y, "+100", ahora, true);

          PUNTOS += 100;
          break;
        }
      }
    }
  }
  else if (fase == PAUSA) {
    u8g2.drawStr(46 + ox, 66 + oy, "PAUSA");
  }
  else if (fase == GAMEOVER) {
    particulasActualizar(dt);   // que la ultima explosion termine de caer
    u8g2.drawStr(34 + ox, 66 + oy, "GAME OVER");
  }

  // Efectos: se dibujan en todas las fases (fuera del if/else)
  particulasDibujar(ox, oy);
  textosDibujar(ahora, ox, oy);
}
const Juego JUEGO_GYRUSS = { "Gyruss", iniciar, fotograma, giro, pulsar, boton };
