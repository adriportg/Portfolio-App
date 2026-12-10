#!/bin/bash
# Compila firmware/ + shim/ + web/ a dist/mando.wasm
set -e
cd "$(dirname "$0")"
W=$HOME/herramientas/wasi-sdk-25.0-x86_64-linux
U8=$HOME/herramientas/u8g2/csrc
mkdir -p obj dist
rm -f obj/fw_*.o   # objetos de nuestro código: se rehacen siempre (y no quedan restos de archivos borrados)
FLAGS="--target=wasm32-wasip1 --sysroot=$W/share/wasi-sysroot -O2 -I shim -I firmware -I $U8"

# U8g2 solo se compila la primera vez
for f in $U8/u8g2_*.c $U8/u8x8_*.c $U8/u8log*.c; do
  o=obj/u8_$(basename $f .c).o
  [ -f $o ] || $W/bin/clang $FLAGS -ffunction-sections -fdata-sections -c $f -o $o
done
for f in firmware/*.cpp shim/*.cpp web/*.cpp; do
  $W/bin/clang++ $FLAGS -std=c++17 -fno-exceptions -fno-rtti -Wno-c++11-narrowing -c $f -o obj/fw_$(basename $f .cpp).o
done
$W/bin/clang++ $FLAGS -mexec-model=reactor -Wl,--gc-sections -Wl,--allow-undefined-file=web/imports.txt -o dist/mando.wasm obj/*.o
ls -la dist/mando.wasm
