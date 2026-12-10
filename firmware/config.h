// config.h - Pines y ajustes del mando.
#pragma once
#include <Arduino.h>

constexpr int PIN_SDA  = 9;
constexpr int PIN_SCL  = 7;
constexpr int BTN_PREV = 39;
constexpr int BTN_PLAY = 34;
constexpr int BTN_NEXT = 37;
constexpr int ENC_CLK  = 18;
constexpr int ENC_DT   = 36;
constexpr int ENC_SW   = 40;
constexpr int LED      = 15;

#define TIPO_PANTALLA U8G2_SH1107_PIMORONI_128X128_F_HW_I2C
#define ROTACION_PANTALLA U8G2_R1
constexpr bool ESPEJO = true;   // la imagen se refleja en el metacrilato

constexpr int      PASOS_POR_CLIC     = 4;
constexpr uint32_t ANTIRREBOTE_MS     = 30;
constexpr uint32_t PULSACION_LARGA_MS = 700;
