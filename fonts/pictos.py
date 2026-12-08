#!/usr/bin/env python3
"""Genera fonts/tfield_pictos.c: pictogramas del inicio como imágenes A8 (solo alfa).

LVGL dibuja una imagen A8 con el color de `image_recolor`, así que un mismo pictograma
sirve en modo claro y oscuro. Cada uno pesa ancho × alto bytes (14 px: 196 B; 28 px: 784 B).

Origen: Tabler Icons (MIT, https://tabler.io/icons), versión outline.
Uso:  npm pack @tabler/icons@3 && tar xzf tabler-icons-*.tgz
      python3 fonts/pictos.py package/icons/outline > fonts/tfield_pictos.c
Necesita rsvg-convert (librsvg) y Pillow.
"""
import io
import re
import subprocess
import sys

from PIL import Image

# nombre en C, icono de Tabler, tamaño en px, grosor del trazo (sobre 24 unidades)
PICTOS = [
    ("tfield_picto_mail", "mail", 14, 2.4),
    ("tfield_picto_users", "users", 14, 2.4),
    ("tfield_picto_map", "map-2", 28, 2.0),
    ("tfield_picto_settings", "settings", 16, 2.3),
    ("tfield_picto_pencil", "pencil", 14, 2.4),
    ("tfield_picto_layers", "stack-2", 17, 2.2),
    ("tfield_picto_ruler", "ruler-2", 18, 2.2),
    ("tfield_picto_eye", "eye", 14, 2.3),
    ("tfield_picto_tag", "tag", 14, 2.3),
    # Equipo: rumbo (se gira) y botones de la ficha
    ("tfield_picto_arrow", "arrow-up", 20, 2.6),
    ("tfield_picto_arrow_big", "arrow-up", 30, 2.4),
    ("tfield_picto_mail16", "mail", 16, 2.2),
    ("tfield_picto_map16", "map-2", 16, 2.2),
    ("tfield_picto_locate", "current-location", 16, 2.2),
    ("tfield_picto_route", "route", 16, 2.2),
    ("tfield_picto_user_plus", "user-plus", 16, 2.2),
    ("tfield_picto_user_minus", "user-minus", 16, 2.2),
    # Ajustes: secciones y modos
    ("tfield_picto_sun", "sun", 14, 2.3),
    ("tfield_picto_locate14", "current-location", 14, 2.3),
    ("tfield_picto_map14", "map-2", 14, 2.3),
    ("tfield_picto_lock", "lock", 14, 2.3),
    ("tfield_picto_sos", "alert-triangle", 14, 2.3),
    ("tfield_picto_badge", "id-badge-2", 14, 2.3),
    ("tfield_picto_antenna", "antenna", 14, 2.3),
    ("tfield_picto_walk", "walk", 18, 2.3),
    ("tfield_picto_battery", "battery-2", 18, 2.3),
    ("tfield_picto_moon", "moon", 18, 2.3),
    ("tfield_picto_tent", "tent", 18, 2.3),
    # pantallas vacías: un ícono grande sobre las curvas de nivel
    ("tfield_picto_users32", "users", 32, 1.7),
    ("tfield_picto_waves32", "access-point", 32, 1.7),
    ("tfield_picto_mail32", "mail", 32, 1.7),
    ("tfield_picto_tag32", "tag", 32, 1.7),
    ("tfield_picto_route32", "route", 32, 1.7),
    # Ajustes › GPS y posición: el recuadro de los satélites
    ("tfield_picto_sat24", "satellite", 24, 1.8),
]

# Marcas de entrega de los mensajes propios, dibujadas aquí (no son de Tabler): a 11–15 px un
# trazo de 1,7 px con bordes suaves se lee mejor que un ícono reducido. ✓ salió de la radio;
# ✓✓ el destinatario confirmó (la segunda recorta a la primera, con un margen, para no empastarse).
# nombre en C, ancho, alto, trazos (cada uno, una lista de puntos en px)
CHECK = [(1.2, 4.6), (3.9, 7.2), (9.4, 1.4)]
CHECK2 = [(5.4, 4.6), (8.1, 7.2), (13.6, 1.4)]
DRAWN = [
    ("tfield_picto_check", 11, 9, [CHECK], None),
    ("tfield_picto_checks", 15, 9, [CHECK2], [CHECK]),
]

# Batería cargando, dibujada aquí: la pila llena con un rayo calado, como en los teléfonos. A 10 px
# de alto un rayo calado se lee mejor que uno sobre el contorno de la pila.
# nombre en C, ancho, alto
CHARGING = [
    ("tfield_picto_charging", 19, 10),    # inicio, Mensajes y fichas de Equipo
    ("tfield_picto_charging_big", 30, 15),  # ficha de un nodo
]
# Bloqueo y conexión (Tabler, como PICTOS; van al final del archivo). El candado chico del
# inicio es tfield_picto_lock, de arriba.
LATER = [
    ("tfield_picto_lock_big", "lock", 22, 2.2),     # pantalla de bloqueo
    ("tfield_picto_bluetooth", "bluetooth", 40, 2.0),  # pantalla de conexión con la app
]
# el rayo, en una caja de 1 × 1
BOLT = [(0.66, 0.00), (0.08, 0.60), (0.44, 0.60), (0.30, 1.00), (0.92, 0.38), (0.56, 0.38), (0.74, 0.00)]


def draw_strokes(w, h, strokes, width=1.7, s=8):
    from PIL import ImageDraw
    im = Image.new("L", (w * s, h * s), 0)
    d = ImageDraw.Draw(im)
    for pts in strokes:
        p = [(x * s, y * s) for x, y in pts]
        d.line(p, fill=255, width=int(width * s), joint="curve")
        r = width * s / 2
        for x, y in (p[0], p[-1]):
            d.ellipse([x - r, y - r, x + r, y + r], fill=255)
    return im


def draw_mark(w, h, front, behind):
    from PIL import ImageChops
    im = draw_strokes(w, h, front)
    if behind: # la de atrás, sin lo que queda a 1,1 px de la de adelante
        halo = draw_strokes(w, h, front, width=1.7 + 2.2)
        im = ImageChops.lighter(im, ImageChops.multiply(draw_strokes(w, h, behind), ImageChops.invert(halo)))
    return im.resize((w, h), Image.LANCZOS).tobytes()


def draw_charging(w, h, s=16):
    from PIL import ImageDraw
    nub_w = max(1.5, w * 0.08)
    gap = 0.6 if w < 24 else 0.9
    body_r = w - nub_w - gap
    im = Image.new("L", (w * s, h * s), 0)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([0, 0, body_r * s, h * s], radius=h * 0.22 * s, fill=255)
    d.rounded_rectangle([(body_r + gap) * s, h * 0.3 * s, w * s, h * 0.7 * s], radius=0.6 * s, fill=255)
    bh = h - (2.0 if h < 12 else 3.0)
    bw = bh * 0.8
    cx, cy = body_r / 2, h / 2
    d.polygon([((cx - bw / 2 + x * bw) * s, (cy - bh / 2 + y * bh) * s) for x, y in BOLT], fill=0)
    return im.resize((w, h), Image.LANCZOS).tobytes()


def render(svg_path, size, stroke):
    svg = open(svg_path, encoding="utf-8").read()
    svg = re.sub(r'stroke-width="[^"]*"', f'stroke-width="{stroke}"', svg)
    svg = svg.replace("currentColor", "#000")
    png = subprocess.run(["rsvg-convert", "-w", str(size), "-h", str(size)], input=svg.encode(),
                         capture_output=True, check=True).stdout
    img = Image.open(io.BytesIO(png)).convert("RGBA")
    return img.getchannel("A").tobytes()


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else "package/icons/outline"
    out = [
        "// T-Field UI — pictogramas del inicio (A8: solo alfa; el color lo pone image_recolor).",
        "// Generado con fonts/pictos.py a partir de Tabler Icons (MIT, https://tabler.io/icons).",
        "#ifdef LV_LVGL_H_INCLUDE_SIMPLE",
        '#include "lvgl.h"',
        "#else",
        '#include "lvgl.h"',
        "#endif",
        "",
    ]
    items = [(c, f"{i} · {n} px", n, n, lambda i=i, n=n, k=k: render(f"{src}/{i}.svg", n, k)) for c, i, n, k in PICTOS]
    items += [(c, f"marca de entrega · {w}x{h} px", w, h, lambda w=w, h=h, f=f, b=b: draw_mark(w, h, f, b))
              for c, w, h, f, b in DRAWN]
    items += [(c, f"pila cargando · {w}x{h} px", w, h, lambda w=w, h=h: draw_charging(w, h)) for c, w, h in CHARGING]
    items += [(c, f"{i} · {n} px", n, n, lambda i=i, n=n, k=k: render(f"{src}/{i}.svg", n, k)) for c, i, n, k in LATER]
    for cname, note, size, height, make in items:
        out += c_image(cname, note, size, height, make())
    print("\n".join(out))


def c_image(cname, note, size, height, data):
    """Una imagen A8 en C (solo campos que existen igual en LVGL 9.3, device-ui, y 9.6, simulador)."""
    out = [f"// {note}", f"static const uint8_t {cname}_map[] = {{"]
    for i in range(0, len(data), size):
        out.append("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + size]) + ",")
    out += [
        "};",
        f"const lv_image_dsc_t {cname} = {{",
        "    .header.magic = LV_IMAGE_HEADER_MAGIC,",
        "    .header.cf = LV_COLOR_FORMAT_A8,",
        f"    .header.w = {size},",
        f"    .header.h = {height},",
        f"    .header.stride = {size},",
        f"    .data_size = sizeof({cname}_map),",
        f"    .data = {cname}_map,",
        "};",
        "",
    ]
    return out

if __name__ == "__main__":
    main()
