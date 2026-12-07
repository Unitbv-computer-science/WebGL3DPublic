#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 31 in assets/ (rulati din radacina repository-ului).

  python proiecte/p31_meteo/make_assets.py

Modele proprii, low-poly (originea la baza):
  casa.obj + casa_acoperis.obj  - casa (6 x 5 m) si acoperisul separat (ca sa se poata albi sub zapada)
  moara.obj + moara_palete.obj  - moara de vant (turnul) si paletele (se rotesc dupa vant; axul in origine, pe Z)
  copac.obj (foios, 6 m), brad.obj (8 m), tufa.obj (iarba: un smoc de 0.5 m), gard.obj (3 m), felinar.obj (3 m),
  banca.obj, stanca.obj
Texturi: meteo.png (atlasul 4 x 4), iarba.png (detaliul gri al terenului), balta.png (luciul baltii, normale "zgomotoase").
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


def cell(i: int, j: int):
    e = 0.01
    return (i / 4 + e, j / 4 + e, (i + 1) / 4 - e, (j + 1) / 4 - e)


WHITE, PLASTER, ROOF, WOOD = cell(0, 3), cell(1, 3), cell(2, 3), cell(3, 3)
STONE, LEAF, BARK, PINE = cell(0, 2), cell(1, 2), cell(2, 2), cell(3, 2)
METAL, GLASS, GRASS, CLOTH = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
DOOR, LAMP, DARK, SAIL = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)


def noise_fill(d, box, base, amount, rng, step=2):
    x0, y0, x1, y1 = box
    for y in range(y0, y1, step):
        for x in range(x0, x1, step):
            c = rng.randint(-amount, amount)
            d.rectangle([x, y, x + step - 1, y + step - 1], fill=tuple(max(0, min(255, v + c)) for v in base))


def textures() -> None:
    rng = random.Random(31)
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    def box(i, j):
        return (i * 64, (3 - j) * 64, i * 64 + 64, (3 - j) * 64 + 64)
    d.rectangle(box(0, 3), fill=(240, 240, 240))
    noise_fill(d, box(1, 3), (230, 222, 200), 10, rng, 4)
    x0, y0, x1, y1 = box(2, 3)
    for y in range(y0, y1, 8):
        d.rectangle([x0, y, x1, y + 7], fill=(150, 66, 46))
        d.line([x0, y + 7, x1, y + 7], fill=(100, 42, 30))
        for x in range(x0 + (y // 8 % 2) * 6, x1, 12):
            d.line([x, y, x, y + 7], fill=(115, 50, 34))
    x0, y0, x1, y1 = box(3, 3)
    for y in range(y0, y1, 8):
        noise_fill(d, (x0, y, x1, y + 8), (128, 92, 58), 8, rng)
        d.line([x0, y, x1, y], fill=(88, 60, 36))
    noise_fill(d, box(0, 2), (130, 128, 122), 16, rng, 4)
    noise_fill(d, box(1, 2), (92, 136, 62), 14, rng, 4)
    noise_fill(d, box(2, 2), (96, 70, 46), 10, rng)
    noise_fill(d, box(3, 2), (44, 90, 52), 12, rng, 4)
    noise_fill(d, box(0, 1), (150, 154, 160), 6, rng)
    noise_fill(d, box(1, 1), (70, 96, 120), 6, rng)
    noise_fill(d, box(2, 1), (100, 140, 64), 12, rng)
    noise_fill(d, box(3, 1), (180, 60, 50), 6, rng)
    x0, y0, x1, y1 = box(0, 0)
    noise_fill(d, box(0, 0), (104, 70, 42), 8, rng)
    for x in range(x0, x1, 10):
        d.line([x, y0, x, y1], fill=(76, 50, 30))
    d.rectangle(box(1, 0), fill=(255, 226, 150))
    d.rectangle(box(2, 0), fill=(40, 40, 44))
    noise_fill(d, box(3, 0), (226, 216, 190), 6, rng)
    img.save(OUT / "meteo.png")

    img = Image.new("RGB", (256, 256))
    noise_fill(ImageDraw.Draw(img), (0, 0, 256, 256), (205, 205, 205), 26, rng, 1)  # detaliu gri: culoarea (iarba/zapada) vine din varfuri
    img.filter(ImageFilter.GaussianBlur(0.8)).save(OUT / "iarba.png")
    img = Image.new("RGB", (256, 256))
    noise_fill(ImageDraw.Draw(img), (0, 0, 256, 256), (70, 80, 90), 10, rng, 2)
    img.filter(ImageFilter.GaussianBlur(1.5)).save(OUT / "balta.png")


def models() -> None:
    m, r = Model(), Model()
    m.box((0, 1.4, 0), (6, 2.8, 5), region=PLASTER)
    m.box((0, 0.15, 0), (6.2, 0.3, 5.2), region=STONE)
    for k in range(6):  # frontoanele (trepte)
        w = 5.0 * (1 - (k + 0.5) / 6)
        for s in (-1, 1):
            m.box((s * 2.95, 2.8 + 0.28 * k + 0.14, 0), (0.1, 0.28, w), region=PLASTER)
    for s in (-1, 1):
        r.box((0, 3.65, s * 1.42), (6.6, 0.12, 3.4), rot=(s * 33, 0, 0), region=ROOF)
    m.box((0, 1.0, -2.52), (1.0, 2.0, 0.06), region=DOOR)
    for x in (-2.0, 2.0):
        m.box((x, 1.6, -2.52), (0.9, 0.9, 0.06), region=GLASS)
    m.box((1.8, 4.2, 1.0), (0.5, 1.4, 0.5), region=STONE)
    m.save(OUT / "casa.obj", "casa")
    r.save(OUT / "casa_acoperis.obj", "acoperis")

    m = Model()  # moara: turn conic de 9 m, capul cu axul la (0, 8.5, -1.6)
    m.cylinder((0, 4.0, 0), 2.2, 8.0, segments=16, radius_end=1.5, region=PLASTER)
    m.cone((0, 9.0, 0), 1.9, 2.2, segments=16, region=ROOF)
    m.box((0, 1.1, -2.0), (1.0, 2.2, 0.3), region=DOOR)
    m.cylinder((0, 8.5, -1.6), 0.25, 1.2, axis="z", segments=10, region=WOOD)
    m.save(OUT / "moara.obj", "moara")
    m = Model()  # paletele, in planul XY, axul pe Z prin origine
    m.cylinder((0, 0, 0), 0.35, 0.4, axis="z", segments=10, region=WOOD)
    for k in range(4):
        a = k * 90
        m.box((0, 3.6, 0), (0.18, 7.0, 0.12), rot=(0, 0, a), region=WOOD)
        rad = math.radians(a)
        cx, cy = -math.sin(rad) * 4.2, math.cos(rad) * 4.2
        ox, oy = math.cos(rad) * 0.65, math.sin(rad) * 0.65
        m.box((cx + ox, cy + oy, 0.02), (1.2, 5.0, 0.04), rot=(0, 0, a), region=SAIL)
    m.save(OUT / "moara_palete.obj", "palete")

    m = Model()
    m.cylinder((0, 1.5, 0), 0.25, 3.0, segments=8, radius_end=0.16, region=BARK)
    m.ellipsoid((0, 4.2, 0), (2.1, 2.0, 2.1), slices=12, stacks=8, region=LEAF)
    m.ellipsoid((0.7, 5.2, 0.3), (1.3, 1.2, 1.3), slices=10, stacks=6, region=LEAF)
    m.save(OUT / "copac.obj", "copac")
    m = Model()
    m.cylinder((0, 1.0, 0), 0.22, 2.0, segments=8, region=BARK)
    for k, (y, rad) in enumerate(((2.2, 2.2), (3.8, 1.8), (5.2, 1.4), (6.5, 0.95))):
        m.cone((0, y + 0.9, 0), rad, 2.2, segments=10, region=PINE)
    m.save(OUT / "brad.obj", "brad")
    m = Model()  # smoc de iarba: lame subtiri inclinate
    rng = random.Random(5)
    for k in range(7):
        a = k / 7 * 360 + rng.random() * 30
        tilt = 12 + rng.random() * 14
        h = 0.35 + rng.random() * 0.25
        m.box((0, h / 2, 0), (0.05, h, 0.012), rot=(tilt, a, 0), region=GRASS)
    m.save(OUT / "tufa.obj", "tufa")
    m = Model()
    for x in (-1.5, 0.0, 1.5):
        m.box((x, 0.6, 0), (0.12, 1.2, 0.12), region=WOOD)
    for y in (0.4, 0.9):
        m.box((0, y, 0), (3.0, 0.1, 0.05), region=WOOD)
    m.save(OUT / "gard.obj", "gard")
    m = Model()
    m.cylinder((0, 1.5, 0), 0.07, 3.0, segments=8, region=METAL)
    m.box((0, 3.05, 0), (0.36, 0.42, 0.36), region=LAMP)
    m.cone((0, 3.38, 0), 0.3, 0.25, segments=4, rot=(0, 45, 0), region=DARK)
    m.save(OUT / "felinar.obj", "felinar")
    m = Model()
    m.box((0, 0.45, 0), (1.8, 0.08, 0.45), region=WOOD)
    for x in (-0.75, 0.75):
        m.box((x, 0.22, 0), (0.1, 0.44, 0.4), region=WOOD)
    m.save(OUT / "banca.obj", "banca")
    m = Model()
    m.ellipsoid((0, 0.6, 0), (1.8, 1.2, 1.5), slices=10, stacks=6, region=STONE)
    m.ellipsoid((1.2, 0.4, 0.6), (0.9, 0.7, 0.8), slices=8, stacks=5, region=STONE)
    m.save(OUT / "stanca.obj", "stanca")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    models()
