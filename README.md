# Adrián Pulido Ortega · Portfolio

**[Ver la web →](https://adriportg.github.io/Portfolio-App/)**

Web del portfolio con la estética de mi mando holográfico (ESP32-S2 + OLED SH1107).
El firmware en C++ se compila a WebAssembly y corre en el navegador.

## Probarlo
Abre `docs/` con un servidor local (por ejemplo, Live Server de VS Code).
Con doble clic en index.html no funciona: el navegador no carga el .wasm desde un archivo local.

## Estructura
- `firmware/`  pantallas, entradas, juegos y efectos (C++).
- `shim/`      versiones web de Arduino.h y U8g2lib.h: imitan el hardware.
- `web/tarea_web.cpp`  puente entre el firmware y JavaScript.
- `docs/`      la web: index.html, style.css, mando.js y mando.wasm.

## Compilar
Necesita Linux o WSL con wasi-sdk 25 y u8g2 en `~/herramientas` (ver rutas en `build.sh`):

    ./build.sh
