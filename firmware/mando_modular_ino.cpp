// mando_modular_ino.cpp - setup() y loop(), como en el .ino del mando.
#include <Arduino.h>
#include "config.h"
#include "entradas.h"

void setup() {
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);
  iniciarEntradas();
  randomSeed(esp_random());
}

void loop() {
  actualizarEntradas(millis());
  delay(1);
}
