// shim.cpp (web) - Implementación de Arduino.h. JavaScript escribe el nivel
// de los pines y el tiempo; el firmware los lee como si fuera el ESP32.
#include "Arduino.h"
#include "U8g2lib.h"

#define EXPORT(n) extern "C" __attribute__((export_name(n)))
extern "C" __attribute__((import_module("env"), import_name("js_proyecto"))) void js_proyecto(int i);

uint8_t pantallaWeb[128 * 128 / 8];

static uint32_t ms = 0;
static uint8_t pines[64];
static uint8_t salidas[64];
static void (*isr[64])() = {};
static uint32_t semilla = 12345;

uint32_t millis() { return ms; }
void delay(uint32_t) {}   // no se puede bloquear el navegador
void pinMode(int p, int) { if (p >= 0 && p < 64) pines[p] = HIGH; }   // reposo de INPUT_PULLUP
int  digitalRead(int p) { return (p >= 0 && p < 64) ? pines[p] : HIGH; }
void digitalWrite(int p, int v) { if (p >= 0 && p < 64) salidas[p] = v; }
void attachInterrupt(int p, void (*f)(), int) { if (p >= 0 && p < 64) isr[p] = f; }

// Generador xorshift: suficiente para efectos y juegos
static uint32_t aleatorio() { semilla ^= semilla << 13; semilla ^= semilla >> 17; semilla ^= semilla << 5; return semilla; }
long random(long hasta) { return hasta > 0 ? (long)(aleatorio() % (uint32_t)hasta) : 0; }
long random(long desde, long hasta) { return hasta > desde ? desde + random(hasta - desde) : desde; }
void randomSeed(unsigned long s) { if (s) semilla = (uint32_t)s; }
uint32_t esp_random() { return aleatorio(); }

void avisarProyectoAbierto(int i) { js_proyecto(i); }

// Funciones que llama JavaScript
EXPORT("web_tiempo") void web_tiempo(uint32_t ahora) { ms = ahora; }
EXPORT("web_pin") void web_pin(int p, int nivel) {
  if (p < 0 || p >= 64 || pines[p] == nivel) return;
  pines[p] = nivel;
  if (isr[p]) isr[p]();   // un cambio de nivel dispara la interrupción, como en el hardware
}
EXPORT("web_salida") int web_salida(int p) { return (p >= 0 && p < 64) ? salidas[p] : 0; }
EXPORT("web_pantalla") uint8_t* web_pantalla() { return pantallaWeb; }
