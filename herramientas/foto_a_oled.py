#!/usr/bin/env python3
"""Convierte fotos de proyectos en bitmaps XBM de contornos (128x56, 896 bytes)
y genera firmware/fotos.h junto con vistas previas ampliadas x4."""

from pathlib import Path
import re
import cv2
import numpy as np

ANCHO_FINAL = 128
ALTO_FINAL = 56
ESCALA = 4
ANCHO_TRABAJO = ANCHO_FINAL * ESCALA  # 512
ALTO_TRABAJO = ALTO_FINAL * ESCALA    # 224
BYTES_POR_FILA = ANCHO_FINAL // 8     # 16
EXTENSIONES = {".jpg", ".jpeg", ".png", ".webp", ".bmp"}


def identificar_slug(nombre_carpeta: str) -> str:
    """Normaliza el nombre de carpeta para identificadores C++."""
    base = nombre_carpeta.lower()
    if "mando" in base or "hologram" in base:
        return "MANDO"
    if "ambil" in base:
        return "AMBILIGHT"
    if "espresso" in base or "cafe" in base or "hibrew" in base:
        return "ESPRESSO"
    if "sim" in base or "racing" in base:
        return "SIMRACING"
    limpio = re.sub(r"[^A-Za-z0-9]+", "_", base).strip("_").upper()
    return limpio or "PROYECTO"


def recortar_proporcion_128_56(img: np.ndarray) -> np.ndarray:
    """Recorta el centro manteniendo la relación de aspecto 128:56 (16:7)."""
    h, w = img.shape[:2]
    objetivo_ratio = ANCHO_FINAL / ALTO_FINAL  # 128 / 56 = 16/7
    ratio_actual = w / h

    if ratio_actual > objetivo_ratio:
        # Más ancha: recortar izquierda y derecha
        nuevo_w = int(round(h * objetivo_ratio))
        x0 = (w - nuevo_w) // 2
        return img[:, x0 : x0 + nuevo_w]
    elif ratio_actual < objetivo_ratio:
        # Más alta: recortar arriba y abajo
        nuevo_h = int(round(w / objetivo_ratio))
        y0 = (h - nuevo_h) // 2
        return img[y0 : y0 + nuevo_h, :]
    return img


def foto_a_xbm_y_preview(ruta_img: Path, sensibilidad: float = 1.0) -> tuple[bytes, np.ndarray]:
    """Devuelve (896 bytes XBM, imagen preview 512x224 BGR)."""
    img = cv2.imread(str(ruta_img), cv2.IMREAD_COLOR)
    if img is None:
        raise ValueError(f"No se pudo leer la imagen: {ruta_img}")

    recortada = recortar_proporcion_128_56(img)
    gris = cv2.cvtColor(recortada, cv2.COLOR_BGR2GRAY)
    trabajo = cv2.resize(gris, (ANCHO_TRABAJO, ALTO_TRABAJO), interpolation=cv2.INTER_AREA)
    suavizada = cv2.bilateralFilter(trabajo, 9, 60, 60)

    m = float(np.median(suavizada))
    bajo = max(10.0, (0.67 * m) / sensibilidad)
    alto = max(bajo + 20.0, (1.33 * m) / sensibilidad)
    bordes = cv2.Canny(suavizada, bajo, alto)

    mask_128x56 = bordes.reshape(ALTO_FINAL, ESCALA, ANCHO_FINAL, ESCALA).max(axis=(1, 3)) > 0
    xbm = bytearray()
    for y in range(ALTO_FINAL):
        fila = mask_128x56[y]
        for b in range(BYTES_POR_FILA):
            byte_val = 0
            for bit in range(8):
                if fila[b * 8 + bit]:
                    byte_val |= (1 << bit)
            xbm.append(byte_val)

    preview_128x56 = np.where(mask_128x56, 255, 0).astype(np.uint8)
    preview_x4 = cv2.resize(
        preview_128x56, (ANCHO_TRABAJO, ALTO_TRABAJO), interpolation=cv2.INTER_NEAREST
    )
    preview_bgr = cv2.cvtColor(preview_x4, cv2.COLOR_GRAY2BGR)

    return bytes(xbm), preview_bgr


def formatear_array_c(nombre_var: str, datos: bytes) -> str:
    lineas = [f"static const uint8_t {nombre_var}[{len(datos)}] = {{"]
    for i in range(0, len(datos), 16):
        trozo = ", ".join(f"0x{b:02X}" for b in datos[i : i + 16])
        coma = "," if i + 16 < len(datos) else ""
        lineas.append(f"  {trozo}{coma}")
    lineas.append("};")
    return "\n".join(lineas)


def main() -> None:
    raiz = Path(__file__).resolve().parent.parent
    dir_fotos = raiz / "herramientas" / "fotos"
    dir_preview = raiz / "herramientas" / "preview"
    salida_h = raiz / "firmware" / "fotos.h"

    dir_fotos.mkdir(parents=True, exist_ok=True)
    dir_preview.mkdir(parents=True, exist_ok=True)
    salida_h.parent.mkdir(parents=True, exist_ok=True)

    carpetas = sorted([d for d in dir_fotos.iterdir() if d.is_dir()], key=lambda p: p.name.lower())

    bloques_c: list[str] = [
        "// Generado automáticamente por herramientas/foto_a_oled.py — no editar a mano.",
        "#pragma once",
        "#include <stdint.h>",
        "",
    ]
    listas_proyecto: list[str] = []

    for carpeta in carpetas:
        archivos = sorted(
            [f for f in carpeta.iterdir() if f.is_file() and f.suffix.lower() in EXTENSIONES],
            key=lambda p: p.name.lower(),
        )
        if not archivos:
            continue

        slug = identificar_slug(carpeta.name)
        nombres_vars: list[str] = []

        for idx, ruta_img in enumerate(archivos, start=1):
            xbm_bytes, preview_bgr = foto_a_xbm_y_preview(ruta_img)
            var_name = f"FOTO_{slug}_{idx}"
            nombres_vars.append(var_name)
            bloques_c.append(formatear_array_c(var_name, xbm_bytes))
            bloques_c.append("")

            out_prev = dir_preview / f"{slug.lower()}_{idx}_preview.png"
            cv2.imwrite(str(out_prev), preview_bgr)
            print(f"[OK] {ruta_img.relative_to(raiz)} -> {var_name} + {out_prev.relative_to(raiz)}")

        array_ptrs_name = f"FOTOS_{slug}"
        ptrs_str = ", ".join(nombres_vars)
        listas_proyecto.append(
            f"static const uint8_t* const {array_ptrs_name}[] = {{ {ptrs_str} }};"
        )
        listas_proyecto.append(
            f"static const int N_FOTOS_{slug} = {len(nombres_vars)};"
        )

    bloques_c.append("// Listas por proyecto")
    bloques_c.extend(listas_proyecto)
    bloques_c.append("")

    salida_h.write_text("\n".join(bloques_c), encoding="utf-8")
    print(f"\nGenerado {salida_h.relative_to(raiz)} con {len(listas_proyecto) // 2} grupo(s) de fotos.")


if __name__ == "__main__":
    main()