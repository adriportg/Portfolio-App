// tarea_web.cpp - Puente entre el firmware y el navegador.
// Sustituye a la tarea de pantalla del ESP32: en vez de un bucle infinito,
// JavaScript llama a web_fotograma() en cada fotograma.
#include "pantallas.h"
#include "dibujo.h"
#include "estado.h"
#include "juegos.h"

#define EXPORT(n) extern "C" __attribute__((export_name(n)))

void setup();
void loop();

EXPORT("web_setup") void web_setup() { setup(); }
EXPORT("web_loop")  void web_loop()  { loop(); }

EXPORT("web_fotograma") void web_fotograma() {
  uint32_t ahora = millis();
  Estado e = st;

  u8g2.clearBuffer();
  u8g2.setFontMode(1);
  u8g2.setDrawColor(1);
  switch (e.modo) {
    case M_CONTACTO:  pantallaContacto(e, ahora); break;
    case M_SOBREMI:   pantallaSobreMi(e, ahora); break;
    case M_MENU:      pantallaMenu(e); break;
    case M_JUEGOS:    pantallaJuegos(ahora); break;
    case M_PROYECTOS: pantallaProyectos(e, ahora); break;
  }
  enviarPantalla();
}
