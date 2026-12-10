// efectos.cpp - Efectos para los juegos: temblor, textos flotantes, partículas y estrellas.

#include "efectos.h"
#include "dibujo.h"

static uint32_t tTemblor = 0;
static uint32_t durTemblor = 0;

void temblorEmpezar(uint32_t ahora, uint32_t duracion) {
  tTemblor = ahora;
  durTemblor = duracion;
}

void temblorActual(uint32_t ahora, int& ox, int& oy) {
  if (durTemblor && ahora - tTemblor < durTemblor) {
    ox = random(-2, 3);
    oy = random(-2, 3);
  } else {
    ox = 0;
    oy = 0;
  }
}

struct TextoFlotante {
  bool activo;
  int x, y;
  char txt[8];
  uint32_t t;
  bool sube;
};
static const int N_TEXTOS = 4;
static const uint32_t DUR_TEXTO = 500;
static TextoFlotante textos[N_TEXTOS];

void textoFlotante(int x, int y, const char* txt, uint32_t ahora, bool sube) {
  int elegido = 0;
  for (int i = 0; i < N_TEXTOS; i++) {
    if (!textos[i].activo) { elegido = i; break; }
    if (textos[i].t < textos[elegido].t) elegido = i;
  }
  TextoFlotante& tf = textos[elegido];
  tf.activo = true;
  tf.x = x;
  tf.y = y;
  strncpy(tf.txt, txt, sizeof(tf.txt) - 1);
  tf.txt[sizeof(tf.txt) - 1] = 0;
  tf.t = ahora;
  tf.sube = sube;
}

void textosDibujar(uint32_t ahora, int ox, int oy) { 
  u8g2.setFont(u8g2_font_4x6_tf);
  for (int i = 0; i < N_TEXTOS; i++) {
    TextoFlotante& tf = textos[i];
    if (!tf.activo) continue;
    uint32_t t = ahora - tf.t;
    if (t >= DUR_TEXTO) { tf.activo = false; continue; }
    int dy = (int)(t / 30);
    if (tf.sube) dy = -dy;
    u8g2.drawStr(tf.x + ox, tf.y + dy + oy, tf.txt);
    
  }
}

struct Particula {
  bool activa;
  float x, y, vx, vy;
  float vida;
};
static const int N_PARTICULAS = 32;
static Particula particulas[N_PARTICULAS];

void explosion(int x, int y, int cantidad) {
  for (int i = 0; i < N_PARTICULAS && cantidad > 0; i++) {
    if (particulas[i].activa) continue;
    float ang = random(0, 360) * PI / 180;
    float vel = random(20, 61);
    Particula& p = particulas[i];
    p.activa = true;
    p.x = x;
    p.y = y;
    p.vx = vel * cosf(ang);
    p.vy = vel * sinf(ang);
    p.vida = random(30, 71) / 100.0f;
    cantidad--;
  }
}

void particulasActualizar(float dt) {
  for (int i = 0; i < N_PARTICULAS; i++) {
    Particula& p = particulas[i];
    if (!p.activa) continue;
    p.vy += 80 * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    p.vida -= dt;
    if (p.vida <= 0 || p.x < 0 || p.x > 127 || p.y < 0 || p.y > 127) p.activa = false;
  }
}

void particulasDibujar(int ox, int oy) {
  for (int i = 0; i < N_PARTICULAS; i++) {
    if (particulas[i].activa) u8g2.drawPixel(particulas[i].x + ox, particulas[i].y + oy);
  }
}

struct Estrella { float x, y, z; };
static const int N_ESTRELLAS = 25;
static Estrella estrellas[N_ESTRELLAS];
static bool estrellasIniciadas = false;

static void estrellaNueva(Estrella& s, bool lejos) {
  s.x = random(-64, 64);
  s.y = random(-64, 64);
  s.z = lejos ? 64 : random(1, 64);
}

void estrellasFondo(int cx, int cy, float dt) {
  if (!estrellasIniciadas) {
    for (int i = 0; i < N_ESTRELLAS; i++) estrellaNueva(estrellas[i], false);
    estrellasIniciadas = true;
  }
  for (int i = 0; i < N_ESTRELLAS; i++) {
    Estrella& s = estrellas[i];
    s.z -= 24 * dt;
    int sx = cx + (int)(s.x * 48 / s.z);
    int sy = cy + (int)(s.y * 48 / s.z);
    if (s.z < 1 || sx < 0 || sx > 127 || sy < 0 || sy > 127) {
      estrellaNueva(s, true);
      continue;
    }
    u8g2.drawPixel(sx, sy);
  }
}

void efectosLimpiar() {
  durTemblor = 0;
  for (int i = 0; i < N_TEXTOS; i++) textos[i].activo = false;
  for (int i = 0; i < N_PARTICULAS; i++) particulas[i].activa = false;
}
