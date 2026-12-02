"""Arte de Mirezepam Lite para el README (mismo estilo que Mirezepam para 3DS).

    python herramientas/generar_arte.py escritorio          -> docs/img/escritorio_ds.png (demo para capturas)
    python herramientas/generar_arte.py todo <capturas>     -> logo, banner y lamina de capturas

<capturas> = carpeta con las capturas de melonDS (ventana a 1x): menu.png, clave.png, sesion.png,
teclado.png, mando.png
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFont

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SALIDA = os.path.join(RAIZ, "docs", "img")
PIXEL = os.path.join(RAIZ, "herramientas", "fuentes", "PixelifySans.ttf")

BLANCO, AZUL, AZUL_OSC, MARINO = (255, 255, 255), (0x1E, 0x5A, 0xA8), (0x12, 0x3D, 0x78), (0x0B, 0x2A, 0x57)
AZUL_CLARO, CIELO, CELESTE, CELESTE2 = (0x3D, 0x8B, 0xD9), (0x8E, 0xC1, 0xF2), (0xCF, 0xE3, 0xF8), (0xEE, 0xF3, 0xF9)
TINTA, GRIS, GRIS_CLARO = (0x14, 0x36, 0x5F), (0x5E, 0x7A, 0x9C), (0xB4, 0xC3, 0xD6)
ROJO, VERDE, AMBAR = (0xC8, 0x42, 0x4F), (0x2F, 0x9E, 0x62), (0xF2, 0xB6, 0x32)
PLATA, PLATA_OSC = (0xE4, 0xE8, 0xEE), (0xB9, 0xC1, 0xCC)

PASTILLA = ["..OOOOOOOOOOOOOO..", ".OAAAAAAAAWWWWWWO.", "OAWWWAAAAWWWWWWWWO", "OAWAAAAAAWWWWWWWWO",
            "OAAAAAAAAWWWWWWWWO", "OAAAAAAAAWWWWWWWWO", "OAAAAAAAAWWWWWWWWO", "OAAAAAAAAWWWWWWWWO",
            ".OAAAAAAAAWWWWWWO.", "..OOOOOOOOOOOOOO.."]


def pixel(tam):
    return ImageFont.truetype(PIXEL, tam)


def pastilla(d, x, y, e):
    col = {"O": MARINO, "A": CIELO, "W": BLANCO}
    for j, f in enumerate(PASTILLA):
        for i, ch in enumerate(f):
            if ch != ".":
                d.rectangle((x + i * e, y + j * e, x + (i + 1) * e - 1, y + (j + 1) * e - 1), fill=col[ch])


def texto_c(d, caja, t, f, fill):
    x0, y0, x1, y1 = caja
    b = d.textbbox((0, 0), t, font=f)
    d.text(((x0 + x1 - (b[2] - b[0])) / 2 - b[0], (y0 + y1 - (b[3] - b[1])) / 2 - b[1]), t, font=f, fill=fill)


def capsula_lite(d, x, y, f, alto):
    """Pastilla "Lite" (mitad cielo, mitad blanca) como en la app."""
    b = d.textbbox((0, 0), "Lite", font=f)
    w = b[2] - b[0] + alto
    d.rounded_rectangle((x, y, x + w, y + alto), alto // 2, fill=AZUL_OSC)
    g = max(2, alto // 10)
    d.rounded_rectangle((x + g, y + g, x + w - g, y + alto - g), (alto - 2 * g) // 2, fill=BLANCO)
    d.rounded_rectangle((x + g, y + g, x + w // 2, y + alto - g), (alto - 2 * g) // 2, fill=CIELO)
    d.rectangle((x + w // 2 - alto // 2, y + g, x + w // 2, y + alto - g), fill=CIELO)
    texto_c(d, (x, y, x + w, y + alto), "Lite", f, AZUL_OSC)
    return w


# ------------------------------------------------------------ escritorio ----
def escritorio():
    """Escritorio inventado para las capturas (letra grande: en la DS se ve a 256x192)."""
    W, H = 2560, 1440
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    for y in range(H):
        t = y / H
        d.line((0, y, W, y), fill=(int(0x2A + 0x10 * t), int(0x6C - 0x30 * t), int(0xC4 - 0x50 * t)))
    for cx, cy, r in ((2150, 330, 480), (300, 1200, 380)):
        d.ellipse((cx - r, cy - r, cx + r, cy + r), outline=CIELO, width=14)
    for i, (nombre, c) in enumerate((("Games", None), ("Notes", VERDE), ("Music", AMBAR))):
        y = 90 + i * 300
        d.rounded_rectangle((70, y, 290, y + 210), 40, fill=CELESTE2)
        if c is None:
            pastilla(d, 99, y + 60, 9)
        else:
            d.rectangle((125, y + 50, 235, y + 160), fill=c)
        texto_c(d, (20, y + 214, 340, y + 284), nombre, pixel(60), BLANCO)
    x0, y0, x1, y1 = 470, 150, 2330, 1220
    d.rounded_rectangle((x0 + 24, y0 + 30, x1 + 24, y1 + 30), 44, fill=(0x0B, 0x20, 0x44))
    d.rounded_rectangle((x0, y0, x1, y1), 44, fill=BLANCO)
    d.rounded_rectangle((x0, y0, x1, y0 + 150), 44, fill=MARINO)
    d.rectangle((x0, y0 + 100, x1, y0 + 150), fill=MARINO)
    d.text((x0 + 60, y0 + 28), "notes.txt — on my DS Lite", font=pixel(92), fill=BLANCO)
    for i, c in enumerate((ROJO, AMBAR, VERDE)):
        d.ellipse((x1 - 300 + i * 90, y0 + 45, x1 - 235 + i * 90, y0 + 110), fill=c)
    lineas = ["Hello from my DS Lite!", "This PC is streaming", "to a console from 2006.", "",
              "· tap = click", "· L / R = zoom"]
    for i, l in enumerate(lineas):
        d.text((x0 + 90, y0 + 200 + i * 140), l, font=pixel(124), fill=TINTA if i < 3 else AZUL)
    d.rectangle((0, H - 130, W, H), fill=(0x0E, 0x1A, 0x2E))
    for i in range(7):
        d.rounded_rectangle((880 + i * 140, H - 110, 980 + i * 140, H - 22), 20,
                            fill=(AZUL, AZUL_CLARO, CIELO, VERDE, AMBAR, ROJO, BLANCO)[i])
    d.text((W - 300, H - 112), "12:34", font=pixel(80), fill=BLANCO)
    os.makedirs(SALIDA, exist_ok=True)
    img.save(os.path.join(SALIDA, "escritorio_ds.png"))


# ------------------------------------------------------------- capturas ----
def pantallas_de(ruta):
    """Recorta las dos pantallas (256x192) de una captura de la ventana de melonDS a 1x."""
    img = Image.open(ruta).convert("RGB")
    w, h = img.size
    # la imagen de la DS esta centrada en horizontal y pegada abajo: 256 x 384
    x = (w - 256) // 2
    y = h - 8 - 384 if h - 8 - 384 >= 0 else 0
    # buscar el borde de arriba de verdad (debajo del menu de la ventana)
    for yy in range(h - 384, 0, -1):
        if img.getpixel((x + 128, yy - 1)) in ((240, 240, 240), (243, 243, 243), (255, 255, 255)) and \
                img.getpixel((x + 128, yy)) not in ((240, 240, 240), (243, 243, 243)):
            y = yy
            break
    return img.crop((x, y, x + 256, y + 192)), img.crop((x, y + 192, x + 256, y + 384))


def consola_ds(arriba, abajo, e=2):
    """Una DS Lite dibujada con las dos pantallas dentro (las pantallas a escala 'e', pixeles nitidos)."""
    sw, sh = 256 * e, 192 * e
    m = 26 * e // 2
    W = sw + 2 * m + 40 * e
    alto_tapa = sh + 2 * m + 16 * e
    alto_base = sh + 2 * m + 16 * e
    img = Image.new("RGBA", (W, alto_tapa + alto_base + 10 * e), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    r = 22 * e
    # tapa
    d.rounded_rectangle((0, 0, W - 1, alto_tapa), r, fill=PLATA, outline=PLATA_OSC, width=2 * e)
    tx, ty = (W - sw) // 2, m
    d.rounded_rectangle((tx - 6 * e, ty - 6 * e, tx + sw + 6 * e, ty + sh + 6 * e), 6 * e, fill=(0x1B, 0x1F, 0x26))
    img.paste(arriba.resize((sw, sh), Image.NEAREST), (tx, ty))
    # bisagra
    d.rounded_rectangle((8 * e, alto_tapa - 2 * e, W - 8 * e, alto_tapa + 12 * e), 6 * e, fill=PLATA_OSC)
    # base
    yb = alto_tapa + 10 * e
    d.rounded_rectangle((0, yb, W - 1, yb + alto_base - 1), r, fill=PLATA, outline=PLATA_OSC, width=2 * e)
    bx, by = (W - sw) // 2, yb + m
    d.rounded_rectangle((bx - 6 * e, by - 6 * e, bx + sw + 6 * e, by + sh + 6 * e), 6 * e, fill=(0x1B, 0x1F, 0x26))
    img.paste(abajo.resize((sw, sh), Image.NEAREST), (bx, by))
    # cruceta y botones (adorno)
    cy = by + sh // 3
    cx = bx // 2
    for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0), (0, 0)):
        d.rectangle((cx + dx * 5 * e - 2 * e, cy + dy * 5 * e - 2 * e, cx + dx * 5 * e + 3 * e, cy + dy * 5 * e + 3 * e), fill=(0x55, 0x5E, 0x6B))
    cx2 = bx + sw + (W - bx - sw) // 2
    for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0)):
        d.ellipse((cx2 + dx * 6 * e - 3 * e, cy + dy * 6 * e - 3 * e, cx2 + dx * 6 * e + 3 * e, cy + dy * 6 * e + 3 * e), fill=(0x55, 0x5E, 0x6B))
    return img


def logo():
    img = Image.new("RGBA", (900, 260), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    pastilla(d, 20, 75, 9)
    f = pixel(110)
    d.text((215, 50), "Mirezepam", font=f, fill=AZUL_OSC)
    b = d.textbbox((215, 50), "Mirezepam", font=f)
    capsula_lite(d, 225, b[3] + 18, pixel(46), 60)
    img = img.crop(img.getbbox())
    img.save(os.path.join(SALIDA, "logo.png"))


def banner(capturas):
    W, H = 1600, 760
    img = Image.new("RGB", (W, H), CELESTE2)
    d = ImageDraw.Draw(img)
    for x in range(0, W, 32):                            # franja de cuadros arriba (como la app)
        d.rectangle((x, 0, x + 15, 15), fill=AZUL)
        d.rectangle((x + 16, 0, x + 31, 15), fill=AZUL_CLARO)
    pastilla(d, 70, 120, 9)
    d.text((70, 230), "Mirezepam", font=pixel(118), fill=AZUL_OSC)
    capsula_lite(d, 78, 380, pixel(48), 64)
    lineas = ["Stream your PC to your", "Nintendo DS · DS Lite · DSi XL"]
    for i, l in enumerate(lineas):
        d.text((74, 480 + i * 62), l, font=pixel(52), fill=TINTA)
    d.text((76, 630), "Local Wi-Fi · touch trackpad · keyboard · Xbox pad", font=pixel(34), fill=GRIS)
    arriba, abajo = pantallas_de(os.path.join(capturas, "sesion.png"))
    ds = consola_ds(arriba, abajo, 2)
    esc = (H - 60) / ds.height
    ds = ds.resize((int(ds.width * esc), int(ds.height * esc)), Image.LANCZOS)
    img.paste(ds, (W - ds.width - 70, 40), ds)
    img.save(os.path.join(SALIDA, "banner.png"))


def lamina(capturas):
    piezas = [("menu.png", "Start"), ("clave.png", "Type the PC key once"), ("sesion.png", "Mouse mode"),
              ("teclado.png", "Keyboard"), ("mando.png", "Xbox pad mode")]
    e = 2
    tarjetas = []
    for archivo, titulo in piezas:
        a, b = pantallas_de(os.path.join(capturas, archivo))
        tarjetas.append((titulo, a.resize((256 * e, 192 * e), Image.NEAREST), b.resize((256 * e, 192 * e), Image.NEAREST)))
    sep = 36
    W = len(tarjetas) * 256 * e + (len(tarjetas) + 1) * sep
    H = 192 * e * 2 + 12 + 150
    img = Image.new("RGB", (W, H), CELESTE2)
    d = ImageDraw.Draw(img)
    for i, (titulo, a, b) in enumerate(tarjetas):
        x = sep + i * (256 * e + sep)
        texto_c(d, (x, 20, x + 256 * e, 90), titulo, pixel(40), AZUL_OSC)
        d.rounded_rectangle((x - 10, 100, x + 256 * e + 10, 100 + 192 * e * 2 + 32), 18, fill=(0x1B, 0x1F, 0x26))
        img.paste(a, (x, 110))
        img.paste(b, (x, 110 + 192 * e + 12))
    img.save(os.path.join(SALIDA, "capturas.png"))


if __name__ == "__main__":
    que = sys.argv[1] if len(sys.argv) > 1 else "escritorio"
    if que == "escritorio":
        escritorio()
    else:
        os.makedirs(SALIDA, exist_ok=True)
        logo()
        banner(sys.argv[2])
        lamina(sys.argv[2])
    print("listo ->", SALIDA)
