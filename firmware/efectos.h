// efectos.h - Efectos reutilizables para los juegos.

#pragma once
#include <Arduino.h>
#include "config.h"

// Temblor: empezarlo y leer el desplazamiento del fotograma actual
void temblorEmpezar(uint32_t ahora, uint32_t duracion);
void temblorActual(uint32_t ahora, int& ox, int& oy);

// Puntos flotantes
void textoFlotante(int x, int y, const char* txt, uint32_t ahora, bool sube);
void textosDibujar(uint32_t ahora, int ox, int oy);

// Partículas
void explosion(int x, int y, int cantidad);
void particulasActualizar(float dt);
void particulasDibujar(int ox, int oy);

// Fondo de estrellas desde un centro
void estrellasFondo(int cx, int cy, float dt);

// Limpiar todo al empezar una partida
void efectosLimpiar();
