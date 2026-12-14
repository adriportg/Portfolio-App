// pantallas.h - Pantallas del portfolio (cada una en su pantalla_xxx.cpp).
#pragma once
#include <Arduino.h>
#include "estado.h"

void pantallaContacto(const Estado& e, uint32_t ahora);
void pantallaSobreMi(const Estado& e, uint32_t ahora);
void pantallaMenu(const Estado& e);
void pantallaProyectos(const Estado& e, uint32_t ahora);

void contactoGiro(int pasos);
void sobremiGiro(int pasos);

void proyectosGiro(int pasos);
void proyectosPulsar();
bool proyectosAtras();
void avisarProyectoAbierto(int i);
