//pantalla_sobremi.cpp - Información sobre mí.
#include "pantallas.h"
#include "dibujo.h"
#include "estado.h"

static int totalLineas = 0;
static int scroll = 0;
static float suave = 0;

static int Y_TEXTO = 30;
static const int ALTO_LINEA = 10;
static const int LINEAS_VISIBLES = 8;   // (118 - 30) / 10

static const char* TEXTO =
  "¡Hola! Gracias por visitar mi portfolio web. " 
  "Me presento, soy Adrián, ingeniero de telecomunicación con mención en telemática por la Universidad de Sevilla y estoy cursando el máster en ingeniería de telecomunicación. "
  "Me encanta todo lo relacionado con las redes, la programación y tengo un gran interés en proyectos de IA y en el mundo maker. "
  "En este portfolio muestro algunos de mis proyectos más interesantes: "
  "TFG (SmartShoppingList), mando holográfico, portfolio web, Vault de memoria IA, otros proyectos personales y próximos.";

void pantallaSobreMi(const Estado& e, uint32_t ahora) {
  u8g2.setFont(u8g2_font_6x10_tf);
  centrado(10, "SOBRE MÍ");
  lineaPunteada(15);

  suave += (scroll - suave) * 0.35f;

  u8g2.setClipWindow(0, Y_TEXTO, 128, 118);
  totalLineas = textoAjustado(4, Y_TEXTO + 8 - (int)(suave * ALTO_LINEA),
                              120, ALTO_LINEA, 99, TEXTO);
  u8g2.setMaxClipWindow();
}

void sobremiGiro(int pasos) {
  scroll = constrain(scroll + pasos, 0, max(0, totalLineas - LINEAS_VISIBLES));
}