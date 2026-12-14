// estado.cpp - Menú principal y cambios de pantalla.
#include "estado.h"

const char* const NOMBRES_MENU[] = { "Contacto", "Sobre mí", "Proyectos", "Juegos" };
const Modo MODOS_MENU[]          = { M_CONTACTO, M_SOBREMI, M_PROYECTOS, M_JUEGOS };
const int N_MENU = sizeof(MODOS_MENU) / sizeof(MODOS_MENU[0]);

Estado st;
portMUX_TYPE stMux = portMUX_INITIALIZER_UNLOCKED;

void abrirModo(Modo m) {
  portENTER_CRITICAL(&stMux);
  st.modo = m;
  if (m == M_PROYECTOS) st.proyAbierto = false;
  portEXIT_CRITICAL(&stMux);
}

// Abre el menú con el cursor sobre la pantalla de la que venimos
void abrirMenu() {
  portENTER_CRITICAL(&stMux);
  for (int i = 0; i < N_MENU; i++)
    if (MODOS_MENU[i] == st.modo) st.menuSel = i;
  st.modo = M_MENU;
  portEXIT_CRITICAL(&stMux);
}
