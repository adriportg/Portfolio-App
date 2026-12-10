// dibujo.h - Pantalla (u8g2) y utilidades de dibujo comunes.
#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include "config.h"
#include "estado.h"

extern TIPO_PANTALLA u8g2;

void centrado(int y, const char* txt);
void lineaPunteada(int y);
void marquesina(int x0, int y, int ancho, int altoFuente, const char* txt, uint32_t ahora);
int  textoAjustado(int x, int y, int ancho, int altoLinea, int maxLineas, const char* txt);
void iconoMenu(Modo m, int x, int y);

void enviarPantalla();
