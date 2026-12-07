#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 7 in assets/ (rulati din radacina repository-ului).

  python proiecte/p07_mordor/make_assets.py

Toate modelele sunt proprii, simple, construite din cutii, cilindri, conuri si elipsoizi (tools/model_kit.py):
copacii (foios, brad, copac uscat), casa ingropata in deal cu usa rotunda si turnul intunecat. Relieful nu
e un fisier: se calculeaza din zgomot, in shader si in C++.
"""

import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"

# Regiunile atlaselor (u0, v0, u1, v1); v = 1 este randul de sus al imaginii.
TL, TR, BL, BR = (0, 0.5, 0.5, 1), (0.5, 0.5, 1, 1), (0, 0, 0.5, 0.5), (0.5, 0, 1, 0.5)


def noise_fill(d: ImageDraw.ImageDraw, box, base, spread, count, size, seed):
    random.seed(seed)
    x0, y0, x1, y1 = box
    d.rectangle(box, fill=base)
    for _ in range(count):
        x, y = random.randint(x0, x1), random.randint(y0, y1)
        c = random.randint(-spread, spread)
        r = random.randint(1, size)
        d.ellipse([x - r, y - r, x + r, y + r], fill=tuple(max(0, min(255, v + c)) for v in base))


def trees() -> None:
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    noise_fill(d, (0, 0, 127, 127), (92, 70, 50), 18, 400, 3, 1)       # scoarta (TL)
    for x in range(0, 128, 9):
        d.line([x, 0, x + 3, 127], fill=(70, 52, 38), width=2)
    noise_fill(d, (128, 0, 255, 127), (70, 120, 45), 30, 900, 5, 2)     # frunze (TR)
    noise_fill(d, (0, 128, 127, 255), (70, 66, 62), 14, 400, 3, 3)     # lemn uscat (BL)
    noise_fill(d, (128, 128, 255, 255), (38, 75, 45), 20, 900, 3, 4)   # ace de brad (BR)
    img.filter(ImageFilter.GaussianBlur(0.6)).save(OUT / "copaci.png")

    m = Model()  # foios, ~9 m
    m.cylinder((0, 2.0, 0), 0.35, 4.0, segments=8, radius_end=0.22, region=TL)
    m.ellipsoid((0, 5.6, 0), (2.8, 2.4, 2.8), slices=10, stacks=6, region=TR)
    m.ellipsoid((1.2, 4.6, 0.6), (1.9, 1.6, 1.9), slices=8, stacks=5, region=TR)
    m.ellipsoid((-1.0, 4.8, -0.8), (1.8, 1.5, 1.8), slices=8, stacks=5, region=TR)
    m.save(OUT / "copac.obj", "copac foios")

    m = Model()  # brad, ~12 m
    m.cylinder((0, 1.2, 0), 0.3, 2.4, segments=6, region=TL)
    for i, (r, y) in enumerate([(2.6, 3.2), (2.1, 5.6), (1.5, 7.9), (0.9, 10.0)]):
        m.cone((0, y + 1.4, 0), r, 3.6 - i * 0.4, segments=8, region=BR)
    m.save(OUT / "brad.obj", "brad")

    m = Model()  # copac uscat
    m.cylinder((0, 2.5, 0), 0.3, 5.0, segments=6, radius_end=0.12, region=BL)
    random.seed(9)
    for i in range(6):
        a = i * 60 + random.randint(-15, 15)
        tilt = random.randint(35, 60)
        y = 2.6 + i * 0.4
        m.cylinder((math.cos(math.radians(a)) * 0.75, y + 0.65, math.sin(math.radians(a)) * 0.75), 0.08, 2.0, segments=5,
                   rot=(tilt * math.sin(math.radians(a)), 0, -tilt * math.cos(math.radians(a))), region=BL)
    m.save(OUT / "copac_uscat.obj", "copac uscat")


def hobbit_house() -> None:
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    noise_fill(d, (0, 0, 127, 127), (82, 128, 52), 25, 900, 3, 11)      # iarba (TL)
    noise_fill(d, (128, 0, 255, 127), (48, 98, 52), 10, 100, 2, 12)     # usa verde (TR), cu scanduri
    for x in range(128, 256, 16):
        d.line([x, 0, x, 127], fill=(35, 75, 40), width=2)
    d.ellipse([184, 56, 200, 72], fill=(220, 180, 60))                  # clanta in mijloc
    noise_fill(d, (0, 128, 127, 255), (170, 160, 140), 20, 500, 4, 13)  # piatra (BL)
    d.rectangle([128, 128, 255, 255], fill=(240, 200, 110))             # geam luminat (BR)
    d.line([192, 128, 192, 255], fill=(90, 60, 30), width=6)
    d.line([128, 192, 255, 192], fill=(90, 60, 30), width=6)
    img.save(OUT / "casa_hobbit.png")

    m = Model()
    # Dealul (elipsoid ingropat pe jumatate; partea din fata la z ~ +6), usa rotunda spre +Z.
    m.ellipsoid((0, 0, 0), (7.0, 4.0, 6.0), slices=20, stacks=10, region=TL)
    m.cylinder((0, 1.25, 5.65), 1.45, 0.7, axis="z", segments=20, region=BL)       # rama de piatra
    m.cylinder((0, 1.25, 6.0), 1.15, 0.12, axis="z", segments=20, region=TR)       # usa
    for x in (-3.0, 3.0):
        m.cylinder((x, 1.5, 4.95), 0.75, 0.6, axis="z", segments=14, region=BL)
        m.cylinder((x, 1.5, 5.25), 0.55, 0.1, axis="z", segments=14, region=BR)
    m.box((0, 0.05, 7.6), (1.6, 0.1, 2.6), region=BL)                              # aleea
    m.box((2.2, 4.3, -1.2), (0.7, 1.8, 0.7), region=BL)                            # cosul
    for x in (-4.5, -2.5, 2.5, 4.5):                                               # gardul
        m.box((x, 0.5, 8.4), (0.12, 1.0, 0.12), region=TR)
    for s in (-1, 1):
        m.box((s * 3.5, 0.75, 8.4), (2.2, 0.08, 0.06), region=TR)
    m.save(OUT / "casa_hobbit.obj", "casa ingropata in deal")


def dark_tower() -> None:
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    noise_fill(d, (0, 0, 255, 255), (38, 34, 34), 10, 1500, 3, 21)
    for y in range(0, 256, 12):                                           # asize
        d.line([0, y, 255, y], fill=(28, 25, 25), width=2)
    for i in range(14):                                                    # ferestre cu foc (dreapta jos)
        x, y = 140 + (i % 7) * 16, 150 + (i // 7) * 50
        d.rectangle([x, y, x + 5, y + 18], fill=(255, 120, 30))
    img.save(OUT / "turn.png")
    stone, lit = (0, 0, 1, 1), BR

    m = Model()
    # Turnul (~190 m): o baza larga, trunchiul in trepte, contraforturi ascutite, doua "coarne" sus.
    m.box((0, 8, 0), (90, 16, 90), region=stone)
    m.cylinder((0, 40, 0), 34, 48, segments=8, radius_end=26, region=stone)
    m.cylinder((0, 100, 0), 24, 72, segments=8, radius_end=17, region=lit)
    m.cylinder((0, 152, 0), 16, 32, segments=8, radius_end=12, region=stone)
    for a in range(0, 360, 45):
        x, z = math.cos(math.radians(a)), math.sin(math.radians(a))
        m.cone((x * 36, 58, z * 36), 5, 90, segments=6, region=stone)
        m.cone((x * 26, 112, z * 26), 3, 60, segments=6, region=stone)
    for s in (-1, 1):
        m.cone((s * 7, 186, 0), 4, 48, segments=6, rot=(0, 0, -s * 12), region=stone)
    m.save(OUT / "turn.obj", "turnul intunecat")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    trees()
    hobbit_house()
    dark_tower()
