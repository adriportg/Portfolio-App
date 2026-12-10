// Arduino.h (web) - Lo justo de Arduino/ESP32 para compilar el firmware
// para el navegador. Pines y tiempo los controla JavaScript (ver shim.cpp).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <algorithm>
#include <type_traits>

#ifndef PI
#define PI 3.14159265358979323846f
#endif
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define CHANGE 3
#define IRAM_ATTR
#define DRAM_ATTR

template <class A, class B> inline auto min(A a, B b) -> typename std::common_type<A, B>::type { return a < b ? a : b; }
template <class A, class B> inline auto max(A a, B b) -> typename std::common_type<A, B>::type { return a > b ? a : b; }
template <class T, class L, class H> inline T constrain(T x, L lo, H hi) { return x < lo ? (T)lo : (x > hi ? (T)hi : x); }

uint32_t millis();
void delay(uint32_t ms);
void pinMode(int pin, int modo);
int  digitalRead(int pin);
void digitalWrite(int pin, int valor);
inline int digitalPinToInterrupt(int pin) { return pin; }
void attachInterrupt(int pin, void (*isr)(), int modo);
long random(long hasta);
long random(long desde, long hasta);
void randomSeed(unsigned long s);
uint32_t esp_random();

// En el navegador todo corre en un solo hilo: las secciones críticas no hacen nada
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) ((void)(m))
#define portEXIT_CRITICAL(m) ((void)(m))
#define portENTER_CRITICAL_ISR(m) ((void)(m))
#define portEXIT_CRITICAL_ISR(m) ((void)(m))
