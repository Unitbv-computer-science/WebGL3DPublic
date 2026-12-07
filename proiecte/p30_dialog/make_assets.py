#!/usr/bin/env python3
"""Genereaza modelele, texturile, grafica interfetei si fisierul de dialog al proiectului 30 in assets/.

  python proiecte/p30_dialog/make_assets.py

Modele proprii, low-poly (fata spre -Z, originea la picioare):
  om_haine.obj / om_rest.obj  - personajul: hainele (culoarea vine din material) si restul (pielea,
                                pantalonii, cizmele); par.obj (parul, colorat); bratele separat, ca sa gesticuleze:
  brat_haine.obj / brat_rest.obj - bratul drept, cu pivotul in umar (originea), atarnand pe -Y
  barba.obj, coif.obj, basma.obj, sort.obj - accesoriile personajelor
  casa.obj, fantana.obj, copac.obj, gard.obj, poarta.obj (o aripa, balamaua in origine), banca.obj,
  nicovala.obj, taraba.obj, stanca.obj, minereu.obj, inel.obj, semn_exclamare.obj, semn_intrebare.obj
Texturi: sat.png (atlasul 4 x 4), iarba.png, drum.png.
Interfata (desenata aici, cu PIL): cutie_dialog.png (pergamentul cutiei de dialog), nume.png (placuta cu
numele), buton.png (fundalul unei alegeri), portret_*.png (portretele personajelor).
Dialogul: dialoguri.dlg - fisierul binar cu personajele, obiectele, sarcinile si dialogurile (formatul e
descris in README si in WriteDialogs / LoadDialogs din main.cpp).
"""

import math
import random
import struct
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"


def cell(i: int, j: int):
    """Regiunea (i, j) din atlasul 4 x 4 (i = coloana, j = randul de jos in sus), cu o margine mica."""
    e = 0.01
    return (i / 4 + e, j / 4 + e, (i + 1) / 4 - e, (j + 1) / 4 - e)


WHITE, SKIN, HAIR, CLOTH = cell(0, 3), cell(1, 3), cell(2, 3), cell(3, 3)
PLASTER, ROOF, WOOD, STONE = cell(0, 2), cell(1, 2), cell(2, 2), cell(3, 2)
METAL, GOLD, LEAF, BARK = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
ORE, GLOW, WINDOW, DOOR = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)


def noise_fill(d, box, base, amount, rng, step=2):
    x0, y0, x1, y1 = box
    for y in range(y0, y1, step):
        for x in range(x0, x1, step):
            c = rng.randint(-amount, amount)
            d.rectangle([x, y, x + step - 1, y + step - 1], fill=tuple(max(0, min(255, v + c)) for v in base))


def textures() -> None:
    rng = random.Random(30)
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    def box(i, j):  # (i, j) ca in cell(): j de jos in sus -> in imagine randul 3 - j
        return (i * 64, (3 - j) * 64, i * 64 + 64, (3 - j) * 64 + 64)
    d.rectangle(box(0, 3), fill=(240, 240, 240))
    noise_fill(d, box(1, 3), (226, 182, 146), 6, rng)
    noise_fill(d, box(2, 3), (70, 48, 32), 10, rng)
    noise_fill(d, box(3, 3), (60, 58, 66), 8, rng)
    noise_fill(d, box(0, 2), (232, 224, 204), 10, rng, 4)                 # tencuiala
    x0, y0, x1, y1 = box(1, 2)
    for y in range(y0, y1, 8):                                            # tigle
        d.rectangle([x0, y, x1, y + 7], fill=(160, 70, 48))
        d.line([x0, y + 7, x1, y + 7], fill=(110, 46, 32))
        for x in range(x0 + (y // 8 % 2) * 6, x1, 12):
            d.line([x, y, x, y + 7], fill=(120, 52, 36))
    x0, y0, x1, y1 = box(2, 2)
    for y in range(y0, y1, 8):                                            # scanduri
        noise_fill(d, (x0, y, x1, y + 8), (132, 94, 58), 8, rng)
        d.line([x0, y, x1, y], fill=(90, 62, 38))
    noise_fill(d, box(3, 2), (128, 126, 120), 16, rng, 4)                 # piatra
    noise_fill(d, box(0, 1), (150, 154, 160), 6, rng)
    noise_fill(d, box(1, 1), (230, 190, 60), 8, rng)
    noise_fill(d, box(2, 1), (88, 132, 60), 14, rng, 4)                   # frunze
    noise_fill(d, box(3, 1), (96, 70, 46), 10, rng, 2)
    x0, y0, x1, y1 = box(0, 0)
    noise_fill(d, box(0, 0), (110, 104, 98), 14, rng, 4)                  # minereu (cu pete ruginii)
    for _ in range(40):
        x, y = rng.randint(x0, x1 - 4), rng.randint(y0, y1 - 4)
        d.ellipse([x, y, x + 4, y + 3], fill=(176, 92, 40))
    d.rectangle(box(1, 0), fill=(255, 220, 60))
    x0, y0, x1, y1 = box(2, 0)                                            # fereastra
    d.rectangle([x0, y0, x1, y1], fill=(90, 62, 38))
    d.rectangle([x0 + 6, y0 + 6, x1 - 7, y1 - 7], fill=(60, 80, 100))
    d.line([(x0 + x1) // 2, y0 + 6, (x0 + x1) // 2, y1 - 7], fill=(90, 62, 38), width=4)
    d.line([x0 + 6, (y0 + y1) // 2, x1 - 7, (y0 + y1) // 2], fill=(90, 62, 38), width=4)
    x0, y0, x1, y1 = box(3, 0)                                            # usa
    noise_fill(d, box(3, 0), (110, 74, 44), 8, rng)
    for x in range(x0, x1, 10):
        d.line([x, y0, x, y1], fill=(80, 52, 30))
    d.ellipse([x1 - 16, (y0 + y1) // 2, x1 - 10, (y0 + y1) // 2 + 6], fill=(200, 180, 80))
    img.save(OUT / "sat.png")

    img = Image.new("RGB", (256, 256))
    noise_fill(ImageDraw.Draw(img), (0, 0, 256, 256), (98, 128, 64), 14, rng, 1)
    img.filter(ImageFilter.GaussianBlur(0.8)).save(OUT / "iarba.png")
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    noise_fill(d, (0, 0, 256, 256), (156, 132, 98), 12, rng, 1)
    for _ in range(160):
        x, y, r = rng.randint(0, 255), rng.randint(0, 255), rng.randint(2, 5)
        g = rng.randint(120, 170)
        d.ellipse([x - r, y - r, x + r, y + r], fill=(g, g - 6, g - 16))
    img.filter(ImageFilter.GaussianBlur(0.7)).save(OUT / "drum.png")


# ---------------------------------------------------------------------------------------------
# Interfata: cutia de dialog, placuta cu numele, butonul, portretele

def parchment(w, h, rng, border=True):
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    base = Image.new("RGBA", (w, h))
    px = base.load()
    for y in range(h):
        for x in range(w):
            n = rng.randint(-8, 8)
            edge = min(x, y, w - 1 - x, h - 1 - y)
            dark = max(0, 24 - edge) * 2
            px[x, y] = (236 + n - dark, 218 + n - dark, 178 + n - int(dark * 1.2), 245)
    base = base.filter(ImageFilter.GaussianBlur(1.0))
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, w - 1, h - 1], radius=18, fill=255)
    img.paste(base, (0, 0), mask)
    if border:
        d = ImageDraw.Draw(img)
        d.rounded_rectangle([6, 6, w - 7, h - 7], radius=14, outline=(110, 70, 34, 255), width=4)
        d.rounded_rectangle([14, 14, w - 15, h - 15], radius=10, outline=(170, 120, 60, 255), width=2)
        for cx, cy in ((22, 22), (w - 23, 22), (22, h - 23), (w - 23, h - 23)):  # ornamentele din colturi
            d.ellipse([cx - 9, cy - 9, cx + 9, cy + 9], fill=(150, 96, 40, 255), outline=(90, 56, 24, 255), width=2)
            d.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=(230, 190, 90, 255))
    return img


def ui() -> None:
    rng = random.Random(300)
    parchment(1024, 256, rng).save(OUT / "cutie_dialog.png")
    plate = Image.new("RGBA", (320, 56), (0, 0, 0, 0))
    d = ImageDraw.Draw(plate)
    d.rounded_rectangle([0, 0, 319, 55], radius=12, fill=(92, 56, 28, 255), outline=(220, 180, 100, 255), width=3)
    d.rounded_rectangle([7, 7, 312, 48], radius=8, outline=(160, 110, 50, 255), width=1)
    plate.save(OUT / "nume.png")
    btn = Image.new("RGBA", (512, 48), (0, 0, 0, 0))
    d = ImageDraw.Draw(btn)
    d.rounded_rectangle([0, 0, 511, 47], radius=10, fill=(120, 80, 40, 210), outline=(70, 44, 20, 255), width=2)
    d.polygon([(14, 16), (26, 24), (14, 32)], fill=(240, 210, 130, 255))
    btn.save(OUT / "buton.png")

    # portretele: (fisierul, haina, parul, pielea, accesoriul)
    people = [("tu", (60, 90, 140), (90, 60, 34), (226, 186, 150), None),
              ("toma", (110, 96, 70), (220, 220, 214), (214, 170, 136), "barba"),
              ("ilie", (80, 70, 60), (40, 30, 24), (200, 150, 110), "sort"),
              ("ana", (170, 50, 60), (120, 70, 30), (236, 196, 166), "basma"),
              ("radu", (60, 100, 70), (60, 40, 26), (220, 176, 140), "coif")]
    for name, coat, hair, skin, extra in people:
        img = Image.new("RGBA", (256, 256))
        d = ImageDraw.Draw(img)
        for y in range(256):  # fundalul: cer -> pamant
            t = y / 255
            d.line([0, y, 255, y], fill=(int(150 + 60 * t), int(170 + 40 * t), int(190 - 40 * t), 255))
        d.ellipse([28, 170, 228, 340], fill=coat + (255,))                      # umerii
        if extra == "sort":
            d.rectangle([84, 196, 172, 256], fill=(70, 50, 34, 255))
        d.rectangle([108, 150, 148, 190], fill=skin + (255,))                   # gatul
        d.ellipse([72, 50, 184, 180], fill=skin + (255,))                       # capul
        if extra == "basma":
            d.chord([62, 36, 194, 150], 180, 360, fill=coat + (255,))
            d.polygon([(66, 100), (52, 170), (86, 130)], fill=coat + (255,))
            d.polygon([(190, 100), (204, 170), (170, 130)], fill=coat + (255,))
        elif extra == "coif":
            d.chord([66, 34, 190, 140], 180, 360, fill=(160, 164, 170, 255))
            d.rectangle([124, 80, 132, 128], fill=(150, 154, 160, 255))
        else:
            d.chord([68, 42, 188, 130], 180, 360, fill=hair + (255,))
            d.rectangle([68, 84, 80, 120], fill=hair + (255,))
            d.rectangle([176, 84, 188, 120], fill=hair + (255,))
        for ex in (104, 152):                                                   # ochii
            d.ellipse([ex - 9, 110, ex + 9, 124], fill=(250, 250, 250, 255))
            d.ellipse([ex - 4, 112, ex + 4, 122], fill=(50, 40, 30, 255))
            d.line([ex - 12, 102, ex + 12, 100 if ex < 128 else 102], fill=hair + (255,), width=4)
        d.polygon([(128, 118), (120, 144), (134, 144)], fill=tuple(int(c * 0.9) for c in skin) + (255,))
        if extra == "barba":
            d.chord([80, 120, 176, 220], 0, 180, fill=hair + (255,))
            d.ellipse([112, 150, 144, 162], fill=(120, 60, 50, 255))
        else:
            d.arc([108, 146, 148, 166], 20, 160, fill=(130, 60, 50, 255), width=4)
        mask = Image.new("L", (256, 256), 0)
        ImageDraw.Draw(mask).rounded_rectangle([0, 0, 255, 255], radius=28, fill=255)
        out = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
        out.paste(img, (0, 0), mask)
        ImageDraw.Draw(out).rounded_rectangle([2, 2, 253, 253], radius=26, outline=(110, 70, 34, 255), width=6)
        out.save(OUT / f"portret_{name}.png")


# ---------------------------------------------------------------------------------------------
# Modelele

def models() -> None:
    a, b = Model(), Model()  # personajul (1.75 m): hainele / restul
    for x in (-0.1, 0.1):
        b.box((x, 0.42, 0), (0.15, 0.84, 0.17), region=CLOTH)
        b.box((x, 0.06, -0.03), (0.16, 0.12, 0.24), region=HAIR)          # cizmele
    a.box((0, 1.12, 0), (0.44, 0.62, 0.24), region=WHITE)                 # camasa / haina
    a.box((0, 0.86, 0), (0.46, 0.1, 0.26), region=WHITE)
    b.box((0, 0.8, 0), (0.45, 0.06, 0.25), region=HAIR)                   # cureaua
    b.ellipsoid((0, 1.58, 0), (0.12, 0.15, 0.13), slices=12, stacks=8, region=SKIN)
    for x in (-0.045, 0.045):
        b.box((x, 1.6, -0.12), (0.025, 0.025, 0.01), region=CLOTH)        # ochii
    a.save(OUT / "om_haine.obj", "om")
    b.save(OUT / "om_rest.obj", "om")
    m = Model()  # parul (culoarea vine din material)
    m.ellipsoid((0, 1.64, 0.02), (0.125, 0.1, 0.13), slices=12, stacks=6, region=WHITE)
    m.save(OUT / "par.obj", "par")

    a, b = Model(), Model()  # bratul drept: pivotul in umar
    a.box((0, -0.27, 0), (0.12, 0.56, 0.14), region=WHITE)
    b.ellipsoid((0, -0.6, 0), (0.06, 0.07, 0.06), slices=8, stacks=5, region=SKIN)
    a.save(OUT / "brat_haine.obj", "brat")
    b.save(OUT / "brat_rest.obj", "brat")

    m = Model()
    m.ellipsoid((0, 1.47, -0.08), (0.11, 0.14, 0.07), slices=10, stacks=6, region=WHITE)
    m.save(OUT / "barba.obj", "barba")
    m = Model()
    m.ellipsoid((0, 1.66, 0), (0.15, 0.13, 0.15), slices=12, stacks=6, region=METAL)
    m.box((0, 1.58, -0.14), (0.03, 0.12, 0.02), region=METAL)
    m.cone((0, 1.82, 0), 0.04, 0.1, segments=6, region=METAL)
    m.save(OUT / "coif.obj", "coif")
    m = Model()
    m.ellipsoid((0, 1.65, 0.01), (0.14, 0.12, 0.145), slices=12, stacks=6, region=WHITE)
    m.cone((0, 1.48, 0.12), 0.1, 0.24, segments=6, rot=(20, 0, 0), region=WHITE)
    m.save(OUT / "basma.obj", "basma")
    m = Model()
    m.box((0, 0.95, -0.13), (0.4, 0.7, 0.02), region=HAIR)
    m.save(OUT / "sort.obj", "sort")

    m = Model()  # casa: 6 x 5 m, acoperis in doua ape
    m.box((0, 1.4, 0), (6, 2.8, 5), region=PLASTER)
    m.box((0, 0.15, 0), (6.2, 0.3, 5.2), region=STONE)
    for s in (-1, 1):
        m.box((0, 3.65, s * 1.42), (6.6, 0.12, 3.4), rot=(s * 33, 0, 0), region=ROOF)
    for s in (-1, 1):  # frontoanele
        for k in range(6):
            h = 1.7 * (1 - k / 6)
            m.box((s * 2.95, 2.8 + 0.14 * k * 2 + 0.14, 0), (0.1, 0.28, 2.5 * 2 * (1 - k / 6) - 0.1 + 0.001 * h), region=PLASTER)
    m.box((0, 1.0, -2.52), (1.0, 2.0, 0.06), region=DOOR)
    for x in (-2.0, 2.0):
        m.box((x, 1.6, -2.52), (0.9, 0.9, 0.06), region=WINDOW)
    for z in (-1.2, 1.2):
        m.box((3.02, 1.6, z), (0.06, 0.9, 0.9), region=WINDOW)
    m.box((1.8, 4.2, 1.0), (0.5, 1.4, 0.5), region=STONE)                 # cosul
    m.save(OUT / "casa.obj", "casa")

    m = Model()  # fantana cu cumpana mica
    m.cylinder((0, 0.45, 0), 0.9, 0.9, segments=16, region=STONE)
    m.cylinder((0, 0.86, 0), 0.75, 0.04, segments=16, region=CLOTH)        # apa (intunecata)
    for x in (-0.8, 0.8):
        m.box((x, 1.4, 0), (0.12, 1.9, 0.12), region=WOOD)
    m.box((0, 2.35, 0), (1.9, 0.12, 0.12), region=WOOD)
    for s in (-1, 1):
        m.box((0, 2.55, s * 0.45), (2.1, 0.08, 1.05), rot=(s * 25, 0, 0), region=ROOF)
    m.cylinder((0, 1.6, 0), 0.14, 0.18, segments=8, region=WOOD)            # galeata
    m.save(OUT / "fantana.obj", "fantana")

    m = Model()
    m.cylinder((0, 1.4, 0), 0.22, 2.8, segments=8, radius_end=0.15, region=BARK)
    m.ellipsoid((0, 3.8, 0), (1.9, 1.8, 1.9), slices=12, stacks=8, region=LEAF)
    m.ellipsoid((0.6, 4.7, 0.3), (1.2, 1.1, 1.2), slices=10, stacks=6, region=LEAF)
    m.save(OUT / "copac.obj", "copac")

    m = Model()  # gardul: 3 m
    for x in (-1.5, 0.0, 1.5):
        m.box((x, 0.6, 0), (0.12, 1.2, 0.12), region=WOOD)
    for y in (0.4, 0.9):
        m.box((0, y, 0), (3.0, 0.1, 0.05), region=WOOD)
    m.save(OUT / "gard.obj", "gard")

    m = Model()  # o aripa de poarta, 2 m, balamaua in origine, se intinde pe +X
    for x in (0.1, 1.9):
        m.box((x, 1.1, 0), (0.14, 2.2, 0.1), region=WOOD)
    for y in (0.4, 1.1, 1.8):
        m.box((1.0, y, 0), (1.9, 0.16, 0.08), region=WOOD)
    m.box((1.0, 1.1, 0.02), (2.3, 0.12, 0.06), rot=(0, 0, 33), region=WOOD)
    m.save(OUT / "poarta.obj", "poarta")

    m = Model()
    m.box((0, 0.45, 0), (1.8, 0.08, 0.45), region=WOOD)
    for x in (-0.75, 0.75):
        m.box((x, 0.22, 0), (0.1, 0.44, 0.4), region=WOOD)
    m.save(OUT / "banca.obj", "banca")

    m = Model()
    m.box((0, 0.35, 0), (0.35, 0.7, 0.35), region=WOOD)
    m.box((0, 0.78, 0), (0.7, 0.16, 0.28), region=METAL)
    m.cone((0.48, 0.8, 0), 0.08, 0.3, axis="x", segments=8, rot=(0, 0, 180), region=METAL)
    m.save(OUT / "nicovala.obj", "nicovala")

    m = Model()  # taraba negustoresei
    m.box((0, 0.5, 0), (2.4, 1.0, 0.9), region=WOOD)
    for x in (-1.15, 1.15):
        for z in (-0.4, 0.4):
            m.box((x, 1.3, z), (0.08, 2.6, 0.08), region=WOOD)
    m.box((0, 2.6, 0), (2.7, 0.08, 1.4), rot=(12, 0, 0), region=WHITE)
    for i in range(5):
        m.ellipsoid((-0.9 + i * 0.45, 1.08, 0), (0.14, 0.09, 0.14), slices=8, stacks=4, region=GOLD if i % 2 else BARK)
    m.save(OUT / "taraba.obj", "taraba")

    m = Model()
    m.ellipsoid((0, 0.8, 0), (2.4, 1.6, 2.0), slices=10, stacks=6, region=STONE)
    m.ellipsoid((1.6, 0.5, 0.8), (1.2, 0.9, 1.1), slices=8, stacks=5, region=STONE)
    m.save(OUT / "stanca.obj", "stanca")
    m = Model()
    rng = random.Random(7)
    for i in range(5):
        a_ = i / 5 * 6.28
        m.ellipsoid((0.25 * math.cos(a_), 0.12, 0.25 * math.sin(a_)), (0.18 + 0.05 * rng.random(), 0.14, 0.16), slices=6, stacks=4, region=ORE)
    m.ellipsoid((0, 0.28, 0), (0.2, 0.16, 0.2), slices=6, stacks=4, region=ORE)
    m.save(OUT / "minereu.obj", "minereu")
    m = Model()
    for i in range(12):
        a_ = i / 12 * 6.28
        m.box((0.1 * math.cos(a_), 0.1 * math.sin(a_) + 0.15, 0), (0.06, 0.06, 0.03), rot=(0, 0, math.degrees(a_)), region=GOLD)
    m.ellipsoid((0, 0.27, 0), (0.035, 0.035, 0.035), slices=6, stacks=4, region=GLOW)
    m.save(OUT / "inel.obj", "inel")

    m = Model()  # semnele de deasupra personajelor (0.6 m)
    m.box((0, 0.38, 0), (0.12, 0.42, 0.12), region=GLOW)
    m.box((0, 0.06, 0), (0.12, 0.12, 0.12), region=GLOW)
    m.save(OUT / "semn_exclamare.obj", "semn_exclamare")
    m = Model()
    m.box((0, 0.56, 0), (0.3, 0.1, 0.1), region=GLOW)
    m.box((0.14, 0.46, 0), (0.1, 0.24, 0.1), region=GLOW)
    m.box((0.05, 0.33, 0), (0.22, 0.1, 0.1), region=GLOW)
    m.box((0, 0.24, 0), (0.1, 0.12, 0.1), region=GLOW)
    m.box((0, 0.06, 0), (0.12, 0.12, 0.12), region=GLOW)
    m.box((-0.12, 0.5, 0), (0.1, 0.1, 0.1), region=GLOW)
    m.save(OUT / "semn_intrebare.obj", "semn_intrebare")


# ---------------------------------------------------------------------------------------------
# Fisierul de dialog (binar, little-endian):
#   "DLG1", u32 versiune (1)
#   u32 n, n x personaj  { str nume, str portret }                 (personajul 0 = jucatorul)
#   u32 n, n x obiect    { str id, str nume, i32 pret }
#   u32 n, n x sarcina   { str id, str titlu, str descriere }
#   u32 n, n x dialog    { str id, str titlu, i32 personaj, u32 n, n x intrare { u32 nc, nc x conditie, i32 nod },
#                          u32 n, n x nod { i32 vorbitor (-1 = naratiune), str text, i32 urmator (-1 = final),
#                                           f32 x, f32 y (pozitia in editor), u32 ne, ne x eveniment,
#                                           u32 na, na x alegere { str text, i32 urmator, u32 nc, nc x conditie,
#                                                                  u32 ne, ne x eveniment } } }
#   conditie  { u8 tip, str cheie, i32 valoare, u8 negata }
#   eveniment { u8 tip, str cheie, i32 valoare }
#   str = u16 lungime + octetii UTF-8

C_TYPES = ["mereu", "are_obiect", "sarcina_activa", "sarcina_terminata", "a_ales", "semnal", "nivel", "bani", "a_vorbit"]
E_TYPES = ["incepe_sarcina", "termina_sarcina", "primeste", "da", "magazin", "experienta", "bani", "semnal"]


def C(kind, key="", value=0, negate=False):
    return (C_TYPES.index(kind), key, value, negate)


def E(kind, key="", value=0):
    return (E_TYPES.index(kind), key, value)


def node(speaker, text, nxt=-1, x=0, y=0, events=(), choices=()):
    return {"speaker": speaker, "text": text, "next": nxt, "x": x, "y": y, "events": list(events), "choices": list(choices)}


def ch(text, nxt, conds=(), events=()):
    return {"text": text, "next": nxt, "conds": list(conds), "events": list(events)}


def dialogs():
    TU, TOMA, ILIE, ANA, RADU = 0, 1, 2, 3, 4
    toma = {"id": "toma", "title": "Batranul satului", "npc": TOMA,
            "entries": [([C("sarcina_terminata", "drumul")], 9), ([C("a_vorbit", "toma")], 6), ([], 0)],
            "nodes": [
                node(-1, "Batranul Toma sta pe banca de langa fantana si iti face semn sa te apropii.", 1, 0, 0),
                node(TOMA, "Bine ai venit in Valea Mare, drumetule. Ce te aduce prin satul nostru?", -1, 1, 0, choices=[
                    ch("Caut drumul spre padurea de dincolo de poarta.", 2),
                    ch("Am auzit ca aveti nevoie de ajutor.", 3),
                    ch("Nu-i treaba ta, mosule.", 4)]),
                node(TOMA, "Poarta o pazeste Radu. Nu lasa pe nimeni sa treaca fara sabie sau fara binecuvantarea mea.", 3, 2, -1),
                node(TOMA, "Ana, negustoreasa, si-a pierdut inelul langa fantana. Iar Ilie fierarul cauta minereu de fier. Ajuta-i, si satul te va ajuta.", -1, 3, 0, choices=[
                    ch("Ma voi intoarce cu vesti bune.", 5, events=[E("experienta", "", 10)]),
                    ch("Am alte treburi.", -1)]),
                node(TOMA, "Hm. Limba ascutita, inima grabita. Poarta ramane inchisa pentru cei ca tine.", 10, 2, 1.2, events=[E("semnal", "nepoliticos")]),
                node(TOMA, "Asa sa fie. Daca o ajuti pe Ana, vino sa-mi spui si iti dau binecuvantarea mea.", -1, 4, -0.6),
                node(TOMA, "Te-ai intors. Cum merg treburile?", -1, 0, 2.4, choices=[
                    ch("Am gasit inelul Anei.", 7, conds=[C("sarcina_terminata", "inel"), C("semnal", "binecuvantare", 0, True)]),
                    ch("Iarta-ma pentru vorbele de mai devreme.", 8, conds=[C("semnal", "nepoliticos"), C("semnal", "iertat", 0, True)]),
                    ch("Mai spune-mi o data ce e de facut.", 3),
                    ch("Ma intorc mai tarziu.", -1)]),
                node(TOMA, "Esti om de cuvant. Ai binecuvantarea mea; spune-i lui Radu ca te trimit eu.", -1, 1, 3.4, events=[E("semnal", "binecuvantare"), E("experienta", "", 20)]),
                node(TOMA, "Vorba buna nu costa nimic. Bine, te iert.", 3, 1, 4.4, events=[E("semnal", "iertat")]),
                node(TOMA, "Drum bun prin padure, drumetule! Valea Mare nu te va uita.", -1, 0, 4.8),
                node(-1, "Batranul se intoarce cu spatele. Poate ca o vorba buna ar fi deschis alte usi.", -1, 3, 1.2),
            ]}
    ana = {"id": "ana", "title": "Negustoreasa", "npc": ANA,
           "entries": [([C("sarcina_terminata", "inel")], 8), ([C("sarcina_activa", "inel")], 5), ([], 0)],
           "nodes": [
               node(ANA, "Buna ziua! Paine calda, felinare, leacuri... dar, vai, azi n-am chef de vanzare.", -1, 0, 0, choices=[
                   ch("Ce s-a intamplat?", 1), ch("Vreau sa cumpar ceva.", 4), ch("La revedere.", -1)]),
               node(ANA, "Mi-am pierdut inelul de la bunica, cand am scos apa din fantana. Il cauti tu?", -1, 1, -0.5, choices=[
                   ch("Sigur, il caut.", 2, events=[E("incepe_sarcina", "inel")]), ch("N-am timp acum.", 3)]),
               node(ANA, "Multumesc! Uita-te prin iarba din jurul fantanii.", -1, 2, -1),
               node(ANA, "Pacat... poate te razgandesti.", -1, 2, 0),
               node(ANA, "Uite marfa mea. Alege ce-ti trebuie.", -1, 1, 1, events=[E("magazin", "ana")]),
               node(ANA, "Ai gasit inelul?", -1, 0, 2.2, choices=[
                   ch("Da, poftim.", 6, conds=[C("are_obiect", "inel", 1)],
                      events=[E("da", "inel", 1), E("termina_sarcina", "inel"), E("bani", "", 20), E("experienta", "", 50)]),
                   ch("Inca nu.", 7), ch("Vreau sa cumpar ceva.", 4)]),
               node(ANA, "Inelul bunicii! Iti multumesc din suflet. Ia banii astia si spune-i lui Toma ce ai facut.", -1, 1, 2.6),
               node(ANA, "Cauta langa fantana, te rog. Straluceste in iarba.", -1, 1, 3.4),
               node(ANA, "Prietenul meu! Pentru tine, cel mai bun pret. Vrei sa cumperi ceva?", -1, 0, 4.2, choices=[
                   ch("Da.", 4), ch("Alta data.", -1)]),
           ]}
    ilie = {"id": "ilie", "title": "Fierarul", "npc": ILIE,
            "entries": [([C("sarcina_terminata", "sabia")], 6), ([C("sarcina_activa", "sabia")], 4), ([], 0)],
            "nodes": [
                node(-1, "Ciocanul fierarului bate ritmic pe nicovala. Ilie ridica privirea.", 1, 0, 0),
                node(ILIE, "Ce-i? Daca vrei o sabie, am nevoie de minereu de fier. Mi s-a terminat.", -1, 1, 0, choices=[
                    ch("Ti-l aduc eu.", 2, events=[E("incepe_sarcina", "sabia")]),
                    ch("Am deja minereu.", 5, conds=[C("are_obiect", "minereu", 1)], events=[E("incepe_sarcina", "sabia")]),
                    ch("Doar ma uitam.", 3)]),
                node(ILIE, "Gasesti bolovani cu fier la stanca din marginea satului. Sau cumpara de la Ana.", -1, 2, -0.6),
                node(ILIE, "Atunci nu-mi sta in lumina.", -1, 2, 0.6),
                node(ILIE, "Ai adus minereul?", -1, 0, 1.8, choices=[
                    ch("Iata-l.", 5, conds=[C("are_obiect", "minereu", 1)]), ch("Nu inca.", 2)]),
                node(ILIE, "Bun fier! Tine sabia asta: usoara, ascutita si cinstita, ca tine.", -1, 3, 1.2,
                     events=[E("da", "minereu", 1), E("primeste", "sabie", 1), E("termina_sarcina", "sabia"), E("experienta", "", 50)]),
                node(ILIE, "Cum se poarta sabia? Ingrijeste-o si ea te va ingriji.", -1, 0, 3),
            ]}
    radu = {"id": "radu", "title": "Paznicul portii", "npc": RADU,
            "entries": [([C("sarcina_terminata", "drumul")], 6), ([], 0)],
            "nodes": [
                node(RADU, "Stai! Poarta spre padure e inchisa. Lupii au iesit din nou.", -1, 0, 0, events=[E("incepe_sarcina", "drumul")], choices=[
                    ch("Am o sabie de la Ilie. Ma descurc.", 1, conds=[C("are_obiect", "sabie", 1)]),
                    ch("Ma trimite Mos Toma.", 2, conds=[C("semnal", "binecuvantare")]),
                    ch("Ma trimite Mos Toma.", 3, conds=[C("semnal", "binecuvantare", 0, True), C("a_ales", "toma:3:0")]),
                    ch("Lasa-ma sa trec, sau...", 4, conds=[C("semnal", "nepoliticos"), C("semnal", "iertat", 0, True)]),
                    ch("Bine, ma intorc.", -1)]),
                node(RADU, "Hm, o sabie de-a lui Ilie. Bine, dar ai grija.", 5, 1, -1,
                     events=[E("semnal", "poarta"), E("termina_sarcina", "drumul"), E("experienta", "", 100)]),
                node(RADU, "Daca Toma zice, asa sa fie. Deschid poarta.", 5, 1, 0,
                     events=[E("semnal", "poarta"), E("termina_sarcina", "drumul"), E("experienta", "", 100)]),
                node(RADU, "Toma a zis sa-i ajuti pe Ana. Ai facut-o? Intoarce-te cand ai treaba facuta.", -1, 1, 1),
                node(RADU, "Sau ce? Pleaca pana nu chem tot satul!", -1, 1, 2),
                node(-1, "Radu ridica drugul si poarta grea se deschide scartaind.", -1, 2, -0.5),
                node(RADU, "Drum bun! Si ai grija de lupi.", -1, 0, 2.8),
            ]}
    return [toma, ana, ilie, radu]


def write_dialogs(path: Path) -> None:
    speakers = [("Tu", "portret_tu.png"), ("Mos Toma", "portret_toma.png"), ("Ilie fierarul", "portret_ilie.png"),
                ("Ana negustoreasa", "portret_ana.png"), ("Radu paznicul", "portret_radu.png")]
    items = [("inel", "Inelul Anei", 0), ("minereu", "Minereu de fier", 15), ("sabie", "Sabie", 60),
             ("paine", "Paine", 2), ("felinar", "Felinar", 8), ("leacuri", "Leacuri", 12)]
    quests = [("inel", "Inelul pierdut", "Gaseste inelul Anei langa fantana si du-i-l inapoi."),
              ("sabia", "O sabie pentru drum", "Adu-i lui Ilie minereu de fier (de la stanca sau de la Ana)."),
              ("drumul", "Drumul spre padure", "Convinge-l pe Radu sa deschida poarta: o sabie sau binecuvantarea lui Toma.")]
    buf = bytearray(b"DLG1") + struct.pack("<I", 1)
    def s(text):
        raw = text.encode("utf-8")
        buf.extend(struct.pack("<H", len(raw)) + raw)
    def u32(v): buf.extend(struct.pack("<I", v))
    def i32(v): buf.extend(struct.pack("<i", v))
    def f32(v): buf.extend(struct.pack("<f", v))
    def cond(c):
        buf.extend(struct.pack("<B", c[0])); s(c[1]); i32(c[2]); buf.extend(struct.pack("<B", 1 if c[3] else 0))
    def event(e):
        buf.extend(struct.pack("<B", e[0])); s(e[1]); i32(e[2])
    u32(len(speakers))
    for n, p in speakers:
        s(n); s(p)
    u32(len(items))
    for i, n, p in items:
        s(i); s(n); i32(p)
    u32(len(quests))
    for i, t, dsc in quests:
        s(i); s(t); s(dsc)
    ds = dialogs()
    u32(len(ds))
    for d in ds:
        s(d["id"]); s(d["title"]); i32(d["npc"])
        u32(len(d["entries"]))
        for conds, n in d["entries"]:
            u32(len(conds))
            for c in conds:
                cond(c)
            i32(n)
        u32(len(d["nodes"]))
        for nd in d["nodes"]:
            i32(nd["speaker"]); s(nd["text"]); i32(nd["next"]); f32(nd["x"] * 230.0); f32(nd["y"] * 110.0)
            u32(len(nd["events"]))
            for e in nd["events"]:
                event(e)
            u32(len(nd["choices"]))
            for c in nd["choices"]:
                s(c["text"]); i32(c["next"])
                u32(len(c["conds"]))
                for cc in c["conds"]:
                    cond(cc)
                u32(len(c["events"]))
                for e in c["events"]:
                    event(e)
    path.write_bytes(bytes(buf))
    print(f"{path.name}: {len(buf)} octeti, {len(ds)} dialoguri, {sum(len(d['nodes']) for d in ds)} noduri")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    ui()
    models()
    write_dialogs(OUT / "dialoguri.dlg")
