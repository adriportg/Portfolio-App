// estado.h - Estado compartido entre las entradas y la pantalla.
#pragma once
#include <Arduino.h>
#include "config.h"

enum Modo : uint8_t { M_CONTACTO, M_SOBREMI, M_MENU, M_PROYECTOS, M_JUEGOS };
enum Accion : uint8_t { A_NADA, A_PREV, A_PLAY, A_NEXT };

extern const char* const NOMBRES_MENU[];
extern const Modo MODOS_MENU[];
extern const int N_MENU;

struct Estado {
  Modo modo = M_CONTACTO;
  int  menuSel = 0;
  int  proySel = 0;
  bool proyAbierto = false;
  int  proyScroll = 0;
  int proyFoto = 0;
};
extern Estado st;
extern portMUX_TYPE stMux;   // protege "st" si se lee y escribe desde tareas distintas

void abrirModo(Modo m);
void abrirMenu();
