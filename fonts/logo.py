#!/usr/bin/env python3
"""Genera tfield_logo.c: el logo "T-Field UI" con la i de Field hecha antena (dos ondas por
lado), en dos imágenes A8 del mismo tamaño que se apilan: la tinta (letras y antena) y el
acento (punta y ondas). Se colorean en la pantalla, así sirven para el tema claro y el oscuro.

Uso: python3 fonts/logo.py   (necesita Pillow; usa la Atkinson Hyperlegible Bold de fonts/src)
"""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = os.path.join(HERE, "src", "AtkinsonHyperlegible-Bold.ttf")
SIZE = 42   # tamaño de la letra en la pantalla de arranque
SS = 4      # sobremuestreo: se dibuja grande y se reduce (bordes suaves)


def measure(f, size):
    """Alto de la l (ascendente) y grosor de su trazo."""
    im = Image.new("L", (size * 2, size * 2), 0)
    ImageDraw.Draw(im).text((size // 2, size * 3 // 2), "l", font=f, fill=255, anchor="ls")
    A = size * 3 // 2 - im.getbbox()[1]
    row = [im.getpixel((x, size * 3 // 2 - A // 2)) for x in range(im.width)]
    xs = [x for x, v in enumerate(row) if v > 128]
    return A, xs[-1] - xs[0] + 1


def draw(size):
    f = ImageFont.truetype(FONT, size * SS)
    A, w = measure(f, size * SS)
    pre, post = "T-F", "eld UI"
    xp = f.getlength(pre)
    wi = f.getlength(pre + "i") - xp
    W = int(xp + wi + f.getlength(post)) + SS * 2
    H = int(A * 1.72)
    base = int(A * 1.5)
    ink = Image.new("L", (W, H), 0)
    acc = Image.new("L", (W, H), 0)
    di, da = ImageDraw.Draw(ink), ImageDraw.Draw(acc)
    di.text((SS, base), pre, font=f, fill=255, anchor="ls")
    di.text((SS + xp + wi, base), post, font=f, fill=255, anchor="ls")
    cx = SS + xp + wi / 2
    # conector SMA con dos ranuras
    wb = w * 0.9
    bw, bh = wb * 1.55, A * 0.19
    di.rounded_rectangle([cx - bw / 2, base - bh, cx + bw / 2, base], radius=wb * 0.16, fill=255)
    for k in (-1, 1):
        x = cx + k * bw * 0.2
        di.rectangle([x - w * 0.065, base - bh * 0.75, x + w * 0.065, base - bh * 0.25], fill=0)
    # antena: sube 1,3 veces la ascendente, para que las ondas pasen sobre la F y la e
    top = base - A * 1.3
    t = w * 0.72
    di.line([(cx, base - bh), (cx, top)], fill=255, width=int(round(t)))
    # punta y ondas (acento); la punta tapa el extremo de la antena
    rr = w * 0.55
    da.ellipse([cx - rr, top - rr, cx + rr, top + rr], fill=255)
    di.ellipse([cx - rr, top - rr, cx + rr, top + rr], fill=0)
    for R in (A * 0.27, A * 0.45):
        for a0, a1 in ((-32, 32), (148, 212)):
            da.arc([cx - R, top - R, cx + R, top + R], a0, a1, fill=255, width=int(w * 0.42))
    # se recorta lo vacío y se reduce
    bbox = Image.merge("RGB", (ink, acc, acc)).getbbox()
    ink, acc = ink.crop(bbox), acc.crop(bbox)
    sz = (ink.width // SS, ink.height // SS)
    return ink.resize(sz, Image.LANCZOS), acc.resize(sz, Image.LANCZOS)


def c_image(name, im, comment):
    w, h = im.size
    px = list(im.tobytes())
    out = [f"// {comment} · {w} × {h} px", f"static const uint8_t {name}_map[] = {{"]
    for y in range(h):
        out.append("    " + ", ".join(f"0x{v:02X}" for v in px[y * w:(y + 1) * w]) + ",")
    out += ["};", "", f"const lv_image_dsc_t {name} = {{",
            "    .header.magic = LV_IMAGE_HEADER_MAGIC,",
            "    .header.cf = LV_COLOR_FORMAT_A8,",
            f"    .header.w = {w},", f"    .header.h = {h},", f"    .header.stride = {w},",
            f"    .data_size = sizeof({name}_map),", f"    .data = {name}_map,", "};", ""]
    return out


def main():
    ink, acc = draw(SIZE)
    out = ["// T-Field UI — logo de la pantalla de arranque (generado por fonts/logo.py; no editar)",
           "// Dos capas A8 del mismo tamaño, una sobre otra: tinta y acento.", "",
           "#ifdef LV_LVGL_H_INCLUDE_SIMPLE", '#include "lvgl.h"', "#else", '#include "lvgl.h"', "#endif", ""]
    out += c_image("tfield_logo_ink", ink, "letras y antena")
    out += c_image("tfield_logo_acc", acc, "punta y ondas")
    with open(os.path.join(HERE, "tfield_logo.c"), "w") as fh:
        fh.write("\n".join(out))
    print("tfield_logo.c:", ink.size)


if __name__ == "__main__":
    main()
