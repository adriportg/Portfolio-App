// juegos.h - Selector de juegos y forma común de cada juego.

#pragma once
#include <Arduino.h>
#include "estado.h"

// Cada juego rellena esta estructura con sus funciones
struct Juego {
  const char* nombre;
  void (*iniciar)(); 
  void (*fotograma)(uint32_t ahora, float dt); 
  void (*giro)(int pasos);
  void (*pulsar)(); 
  void (*boton)(Accion a);
};

extern const Juego JUEGO_BREAKOUT;
extern const Juego JUEGO_GYRUSS;

void juegosGiro(int pasos);
void juegosCorto();
bool juegosLargo();   // false si ya estaba en el selector (toca salir al menú)
void juegosBoton(Accion a);

void pantallaJuegos(uint32_t ahora);
