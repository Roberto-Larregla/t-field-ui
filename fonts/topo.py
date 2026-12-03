#!/usr/bin/env python3
"""Genera tfield_topo.c: curvas de nivel de un relieve inventado pero creíble, para la pantalla
de arranque y las pantallas vacías (una imagen A8 de 320 × 240 que se tiñe con el tema).

El relieve es un valle que baja en diagonal, con laderas de distinta pendiente (más empinadas
arriba, como un frente de cerro) y quebradas que bajan a él: las curvas hacen V hacia arriba en
cada quebrada y se redondean en los lomos de entre medio. El fondo del valle, al centro, queda
casi sin curvas, para el texto. Cada cinco curvas, una maestra más marcada.

Uso: python3 fonts/topo.py   (necesita numpy, contourpy y Pillow)
"""
import math
import os

import contourpy
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 320, 240
SS = 4  # supermuestreo del trazo
STEP = 8.0  # equidistancia
NORMAL, MAESTRA = 140, 255  # opacidad de cada curva (el tema pone el color)


def hsh(ix, iy, seed):
    h = (ix * 374761393 + iy * 668265263 + seed * 144665) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    return h ^ (h >> 16)


def perlin(x, y, seed):
    x0, y0 = np.floor(x).astype(np.int64), np.floor(y).astype(np.int64)
    fx, fy = x - x0, y - y0

    def grad(ix, iy, dx, dy):
        a = hsh(ix, iy, seed).astype(np.float64) * (2 * math.pi / 4294967296.0)
        return np.cos(a) * dx + np.sin(a) * dy

    u = fx ** 3 * (fx * (fx * 6 - 15) + 10)
    v = fy ** 3 * (fy * (fy * 6 - 15) + 10)
    n00, n10 = grad(x0, y0, fx, fy), grad(x0 + 1, y0, fx - 1, fy)
    n01, n11 = grad(x0, y0 + 1, fx, fy - 1), grad(x0 + 1, y0 + 1, fx - 1, fy - 1)
    return (n00 + u * (n10 - n00)) * (1 - v) + (n01 + u * (n11 - n01)) * v


def fbm(x, y, seed, octaves=3):
    s, a, f = 0.0, 1.0, 1.0
    for o in range(octaves):
        s = s + a * perlin(x * f, y * f, seed + o * 17)
        a, f = a * 0.5, f * 2.03
    return s


# quebradas: (posición a lo largo del valle, ladera -1 arriba-der. / +1 abajo-izq., hondura, ancho, largo)
GULLIES = [(-170, -1, 30, 22, 110), (-110, -1, 55, 30, 160), (-55, -1, 25, 18, 80), (-5, -1, 60, 30, 170),
           (60, -1, 40, 26, 120), (120, -1, 58, 30, 150), (175, -1, 30, 20, 90),
           (-140, 1, 35, 26, 100), (-70, 1, 55, 30, 140), (-10, 1, 25, 18, 70), (60, 1, 50, 30, 130),
           (130, 1, 32, 22, 90)]


def height(x, y):
    # el dominio se tuerce un poco: nada queda recto
    x = x + 9 * fbm(x / 70 + 0.3, y / 70, 101)
    y = y + 9 * fbm(x / 70, y / 70 + 5.1, 202)
    ax, ay = 1.0, 0.62
    n = math.hypot(ax, ay)
    ax, ay = ax / n, ay / n
    t = (x - 150) * ax + (y - 125) * ay  # a lo largo del valle
    w = (x - 150) * -ay + (y - 125) * ax  # de través: + hacia la ladera de abajo a la izquierda
    w = w - 10 * perlin(t / 90 + 0.5, 0.5, 5)  # el valle serpentea
    floor = 38
    side = np.where(w > 0, 0.5, 0.6)
    d = np.maximum(np.abs(w) - floor, 0)
    relief = side * d ** 1.12
    z = -0.05 * t + relief
    wa = np.abs(w)
    for k, (t0, sgn, depth, width, length) in enumerate(GULLIES):
        centre = t0 + 10 * perlin(wa / 40, k * 3.7 + 0.2, 9 + k)
        reach = np.clip((length - (wa - floor)) / length, 0, 1)  # más honda abajo
        reach = reach * np.clip((wa - floor) / 12, 0, 1)  # y se pierde en el fondo
        inc = np.minimum(depth * reach, 0.55 * relief)  # nunca más honda que el cerro
        wid = width * (0.5 + 0.8 * reach)
        z = z - (np.sign(w) == sgn) * inc * np.maximum(0, 1 - np.abs(t - centre) / wid) ** 1.2
    z = z - 6 * np.maximum(0, 1 - wa / floor)  # el cauce
    return z + 2 * fbm(x / 45, y / 45, 77)


def render():
    gy, gx = np.mgrid[0:H + 1, 0:W + 1].astype(np.float64)
    z = height(gx, gy)
    gen = contourpy.contour_generator(gx, gy, z)
    lo, hi = math.ceil(z.min() / STEP), math.floor(z.max() / STEP)
    im = Image.new("L", (W * SS, H * SS), 0)
    d = ImageDraw.Draw(im)
    for k in range(lo, hi + 1):
        maestra = k % 5 == 0
        for line in gen.lines(k * STEP):
            pts = [(float(px) * SS, float(py) * SS) for px, py in line]
            if len(pts) > 1:
                d.line(pts, fill=MAESTRA if maestra else NORMAL, width=round((1.5 if maestra else 1.0) * SS), joint="curve")
    return im.resize((W, H), Image.BOX)


def main():
    im = render()
    px = list(im.tobytes())
    out = ["// T-Field UI — curvas de nivel de la pantalla de arranque y las pantallas vacías",
           "// (generado por fonts/topo.py; no editar)", "", "#ifdef LV_LVGL_H_INCLUDE_SIMPLE", '#include "lvgl.h"',
           "#else", '#include "lvgl.h"', "#endif", "",
           f"// {W} × {H} px, A8: la opacidad de cada curva; el color lo pone el tema",
           "static const uint8_t tfield_topo_map[] = {"]
    for y in range(H):
        out.append("    " + ", ".join(f"0x{v:02X}" for v in px[y * W:(y + 1) * W]) + ",")
    out += ["};", "", "const lv_image_dsc_t tfield_topo = {",
            "    .header.magic = LV_IMAGE_HEADER_MAGIC,", "    .header.cf = LV_COLOR_FORMAT_A8,",
            f"    .header.w = {W},", f"    .header.h = {H},", f"    .header.stride = {W},",
            "    .data_size = sizeof(tfield_topo_map),", "    .data = tfield_topo_map,", "};", ""]
    with open(os.path.join(HERE, "tfield_topo.c"), "w") as fh:
        fh.write("\n".join(out))
    im.save("/tmp/tfield_topo.png")
    print("tfield_topo.c:", im.size)


if __name__ == "__main__":
    main()
