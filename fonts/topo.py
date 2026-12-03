#!/usr/bin/env python3
"""Genera tfield_topo.c: curvas de nivel de lugares reales de Chile, para la pantalla de arranque
y las pantallas vacías. Cada una es una imagen A8 (la opacidad del trazo) que se tiñe con el tema.

Relieve: recortes de los Terrain Tiles de Mapzen/Tilezen (formato "terrarium", zoom 12, ~30 m;
en Chile salen sobre todo de SRTM) guardados en fonts/relieve/. Atribución de las fuentes:
https://github.com/tilezen/joerd/blob/master/docs/attribution.md

Curvas: se remuestrea el recorte (bicúbico), se suaviza apenas y se trazan con contourpy; cada
cinco, una maestra más marcada. Los lagos (en los tiles traen batimetría, con decimales) se dejan
planos a la cota de la orilla, con un relleno tenue y su orilla.

Uso: python3 fonts/topo.py   (necesita numpy, scipy, contourpy y Pillow)
"""
import json
import math
import os

import contourpy
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
SS = 4  # supermuestreo del trazo
NORMAL, MAESTRA, AGUA = 140, 255, 55  # opacidad de cada cosa (el tema pone el color)

# nombre en C: (recorte, centro lat, lon, ancho en km, ancho y alto en px, equidistancia en m)
IMAGES = {
    # arranque: el volcán Antuco, la Sierra Velluda al suroeste y la Laguna del Laja al noreste
    "tfield_topo_antuco": ("antuco", -37.404, -71.3583, 20.0, 320, 240, 100),
    # Equipo vacío: el macizo granítico de Tricauco (alto Biobío) y sus lagunas
    "tfield_topo_tricauco": ("tricauco", -37.7612, -71.6336, 12.0, 320, 194, 50),
    # Toda la red vacía: el valle de Santiago y el frente cordillerano de la Falla San Ramón
    "tfield_topo_sanramon": ("sanramon", -33.4778, -70.5013, 32.0, 320, 194, 100),
    # chat sin mensajes: el cañón del río Malleco en el viaducto de Collipulli
    "tfield_topo_malleco": ("malleco", -37.9629, -72.4387, 8.0, 310, 109, 10),
    # Puntos vacío: el fiordo Comau (Hualaihué), con un estero que entra al este
    "tfield_topo_fiordo": ("comau", -42.2687, -72.46, 18.0, 320, 121, 100),
    # Rutas vacío: la Laguna del Laja y las coladas del Antuco que la represaron
    "tfield_topo_laja": ("antuco", -37.3549, -71.3119, 16.0, 320, 121, 100),
}


def load(key):
    r = json.load(open(os.path.join(HERE, "relieve", "recortes.json")))[key]
    a = np.asarray(Image.open(os.path.join(HERE, "relieve", key + ".png")).convert("RGB")).astype(np.float64)
    z = a[..., 0] * 256 + a[..., 1] + a[..., 2] / 256 - 32768
    # agua: la batimetría de lagos y mar viene con decimales (SRTM, en metros enteros), y el mar
    # bajo cero; las franjas raras de la orilla se cierran
    water = ndimage.binary_closing((a[..., 2] > 0) | (z <= 0.5), iterations=3)
    water = ndimage.binary_fill_holes(water)
    lab, n = ndimage.label(water)
    sizes = ndimage.sum(water, lab, range(1, n + 1))
    water = np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s >= 100])
    lab, n = ndimage.label(water)
    for i in range(1, n + 1):  # el agua, plana: el mar a cero; un lago, a la cota de su orilla
        m = lab == i
        if (z[m] <= 0.5).any():
            z[m] = -5.0  # bajo la curva de 0 m: la costa la dibuja la orilla
        else:
            rim = ndimage.binary_dilation(m, iterations=2) & ~m
            z[m] = np.percentile(z[rim], 10) - 0.5
    return r, z, water


def grid(r, z, water, lat, lon, wkm, W, H):
    n = 256 * 2 ** r["z"]
    cx = (lon + 180) / 360 * n - r["x"]
    cy = (0.5 - math.log(math.tan(math.pi / 4 + math.radians(lat) / 2)) / (2 * math.pi)) * n - r["y"]
    mpp = 156543.03392 / 2 ** r["z"] * math.cos(math.radians(lat))  # Mercator: conforme, píxel cuadrado
    step = wkm * 1000 / mpp / W
    ys = cy + (np.arange(H + 1) - H / 2) * step
    xs = cx + (np.arange(W + 1) - W / 2) * step
    gy, gx = np.meshgrid(ys, xs, indexing="ij")
    g = ndimage.map_coordinates(z, [gy, gx], order=3, mode="nearest")
    w = ndimage.map_coordinates(water.astype(float), [gy, gx], order=1, mode="nearest") > 0.5
    return g, w


def draw(g, w, W, H, interval, sigma=0.9):
    gs = ndimage.gaussian_filter(g, sigma)
    yy, xx = np.mgrid[0:gs.shape[0], 0:gs.shape[1]].astype(float)
    im = Image.new("L", (W * SS, H * SS), 0)
    d = ImageDraw.Draw(im)

    def lines(gen, level, fill, width):
        for line in gen.lines(level):
            pts = [(float(a) * SS, float(b) * SS) for a, b in line]
            if len(pts) > 1:
                d.line(pts, fill=fill, width=round(width * SS), joint="curve")

    if w.any():
        mask = Image.fromarray((w * 255).astype("uint8")).resize((W * SS, H * SS), Image.BILINEAR)
        im.paste(AGUA, mask=mask.point(lambda v: 255 if v > 127 else 0))
    gen = contourpy.contour_generator(xx, yy, gs)
    for k in range(max(1, math.ceil(gs.min() / interval)), math.floor(gs.max() / interval) + 1):
        lines(gen, k * interval, MAESTRA if k % 5 == 0 else NORMAL, 1.5 if k % 5 == 0 else 1.0)
    if w.any():  # orilla
        lines(contourpy.contour_generator(xx, yy, ndimage.gaussian_filter(w.astype(float), 0.7)), 0.5, NORMAL, 1.0)
    return im.resize((W, H), Image.BOX)


def c_image(name, im, comment):
    w, h = im.size
    px = im.tobytes()
    out = [f"// {comment} · {w} × {h} px", f"static const uint8_t {name}_map[] = {{"]
    for y in range(h):
        out.append("    " + ", ".join(f"0x{v:02X}" for v in px[y * w:(y + 1) * w]) + ",")
    out += ["};", "", f"const lv_image_dsc_t {name} = {{", "    .header.magic = LV_IMAGE_HEADER_MAGIC,",
            "    .header.cf = LV_COLOR_FORMAT_A8,", f"    .header.w = {w},", f"    .header.h = {h},",
            f"    .header.stride = {w},", f"    .data_size = sizeof({name}_map),", f"    .data = {name}_map,", "};", ""]
    return out


def main():
    out = ["// T-Field UI — curvas de nivel de lugares reales de Chile, para el arranque y las pantallas",
           "// vacías (generado por fonts/topo.py; no editar). A8: la opacidad; el color lo pone el tema.",
           "#ifdef LV_LVGL_H_INCLUDE_SIMPLE", '#include "lvgl.h"', "#else", '#include "lvgl.h"', "#endif", ""]
    cache = {}
    for name, (key, lat, lon, wkm, W, H, interval) in IMAGES.items():
        if key not in cache:
            cache[key] = load(key)
        g, w = grid(*cache[key], lat, lon, wkm, W, H)
        im = draw(g, w, W, H, interval)
        im.save(f"/tmp/{name}.png")
        out += c_image(name, im, f"{key}: {lat}, {lon} · {wkm:g} km de ancho · curvas cada {interval} m")
        print(name, im.size)
    with open(os.path.join(HERE, "tfield_topo.c"), "w") as fh:
        fh.write("\n".join(out))


if __name__ == "__main__":
    main()
