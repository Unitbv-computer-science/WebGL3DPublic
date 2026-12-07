#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 32 in assets/ (rulati din radacina repository-ului).

  python proiecte/p32_harta/make_assets.py

Modele proprii, low-poly (originea la baza, fata spre -Z):
  om.obj (1.8 m; culoarea hainelor vine din material), casa.obj, turn.obj (turnul de veghe, 14 m), moara.obj,
  ruina.obj (ziduri sparte), cufar.obj, lemne.obj (gramada de busteni), steag.obj, fantana.obj, copac.obj, brad.obj,
  stanca.obj, barca.obj, debarcader.obj
Texturi: harta.png (atlasul 4 x 4), teren.png (detaliu gri, culoarea vine din varfuri), apa.png.
Sunetele se genereaza cu: python tools/sound_kit.py p32_harta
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
METAL, SKIN, CLOTH, FLAG = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
DOOR, GLASS, DARK, SAIL = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)


def noise_fill(d, box, base, amount, rng, step=2):
    x0, y0, x1, y1 = box
    for y in range(y0, y1, step):
        for x in range(x0, x1, step):
            c = rng.randint(-amount, amount)
            d.rectangle([x, y, x + step - 1, y + step - 1], fill=tuple(max(0, min(255, v + c)) for v in base))


def textures() -> None:
    rng = random.Random(32)
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)

    def box(i, j):
        return (i * 64, (3 - j) * 64, i * 64 + 64, (3 - j) * 64 + 64)

    d.rectangle(box(0, 3), fill=(240, 240, 240))
    noise_fill(d, box(1, 3), (226, 214, 188), 10, rng, 4)
    x0, y0, x1, y1 = box(2, 3)
    for y in range(y0, y1, 8):  # sindrila
        d.rectangle([x0, y, x1, y + 7], fill=(96, 70, 58))
        d.line([x0, y + 7, x1, y + 7], fill=(60, 42, 34))
        for x in range(x0 + (y // 8 % 2) * 6, x1, 12):
            d.line([x, y, x, y + 7], fill=(72, 52, 42))
    x0, y0, x1, y1 = box(3, 3)
    for y in range(y0, y1, 8):
        noise_fill(d, (x0, y, x1, y + 8), (132, 96, 60), 8, rng)
        d.line([x0, y, x1, y], fill=(90, 62, 38))
    x0, y0, x1, y1 = box(0, 2)  # piatra: blocuri
    noise_fill(d, box(0, 2), (138, 134, 126), 14, rng, 4)
    for y in range(y0, y1, 12):
        d.line([x0, y, x1, y], fill=(96, 92, 86))
        for x in range(x0 + (y // 12 % 2) * 10, x1, 20):
            d.line([x, y, x, y + 12], fill=(96, 92, 86))
    noise_fill(d, box(1, 2), (86, 132, 58), 14, rng, 4)
    noise_fill(d, box(2, 2), (92, 68, 44), 10, rng)
    noise_fill(d, box(3, 2), (40, 86, 50), 12, rng, 4)
    noise_fill(d, box(0, 1), (150, 154, 160), 6, rng)
    d.rectangle(box(1, 1), fill=(222, 182, 150))
    noise_fill(d, box(2, 1), (210, 210, 210), 6, rng)  # haine: albe, colorate de material
    x0, y0, x1, y1 = box(3, 1)
    d.rectangle(box(3, 1), fill=(200, 40, 40))
    d.rectangle([x0, y0 + 22, x1, y0 + 42], fill=(240, 200, 40))
    noise_fill(d, box(0, 0), (104, 70, 42), 8, rng)
    x0, y0, x1, y1 = box(0, 0)
    for x in range(x0, x1, 10):
        d.line([x, y0, x, y1], fill=(76, 50, 30))
    d.rectangle(box(1, 0), fill=(90, 120, 150))
    d.rectangle(box(2, 0), fill=(36, 36, 40))
    noise_fill(d, box(3, 0), (230, 222, 196), 6, rng)
    img.save(OUT / "harta.png")

    img = Image.new("RGB", (256, 256))
    noise_fill(ImageDraw.Draw(img), (0, 0, 256, 256), (200, 200, 200), 24, rng, 1)
    img.filter(ImageFilter.GaussianBlur(0.7)).save(OUT / "teren.png")
    img = Image.new("RGB", (256, 256))
    noise_fill(ImageDraw.Draw(img), (0, 0, 256, 256), (60, 110, 140), 10, rng, 2)
    img.filter(ImageFilter.GaussianBlur(2.0)).save(OUT / "apa.png")


def models() -> None:
    m = Model()  # omul: picioare, trunchi, brate, cap
    for x in (-0.13, 0.13):
        m.box((x, 0.42, 0), (0.18, 0.84, 0.2), region=CLOTH)
    m.box((0, 1.12, 0), (0.48, 0.6, 0.28), region=CLOTH)
    for x in (-0.31, 0.31):
        m.box((x, 1.1, 0), (0.12, 0.62, 0.14), region=CLOTH)
    m.ellipsoid((0, 1.6, 0), (0.15, 0.18, 0.16), slices=10, stacks=6, region=SKIN)
    m.box((0, 1.62, -0.15), (0.12, 0.04, 0.04), region=DARK)  # ochii: arata unde e "inainte"
    m.save(OUT / "om.obj", "om")

    m = Model()
    m.box((0, 1.4, 0), (6, 2.8, 5), region=PLASTER)
    m.box((0, 0.15, 0), (6.2, 0.3, 5.2), region=STONE)
    for k in range(6):
        w = 5.0 * (1 - (k + 0.5) / 6)
        for s in (-1, 1):
            m.box((s * 2.95, 2.8 + 0.28 * k + 0.14, 0), (0.1, 0.28, w), region=PLASTER)
    for s in (-1, 1):
        m.box((0, 3.65, s * 1.42), (6.6, 0.12, 3.4), rot=(s * 33, 0, 0), region=ROOF)
    m.box((0, 1.0, -2.52), (1.0, 2.0, 0.06), region=DOOR)
    for x in (-2.0, 2.0):
        m.box((x, 1.6, -2.52), (0.9, 0.9, 0.06), region=GLASS)
    m.save(OUT / "casa.obj", "casa")

    m = Model()  # turnul de veghe: piatra, platforma, acoperis
    m.cylinder((0, 6.0, 0), 2.6, 12.0, segments=12, radius_end=2.2, region=STONE)
    m.cylinder((0, 12.3, 0), 3.0, 0.6, segments=12, region=STONE)
    for k in range(8):
        a = k / 8 * 2 * math.pi
        m.box((math.cos(a) * 2.7, 13.1, math.sin(a) * 2.7), (0.8, 1.0, 0.5), rot=(0, -math.degrees(a) + 90, 0), region=STONE)
    m.box((0, 1.1, -2.5), (1.1, 2.2, 0.3), region=DOOR)
    m.cylinder((0, 15.0, 0), 0.06, 3.0, segments=6, region=METAL)
    m.box((0.45, 16.0, 0), (0.9, 0.55, 0.03), region=FLAG)
    m.save(OUT / "turn.obj", "turn")

    m = Model()
    m.cylinder((0, 4.0, 0), 2.2, 8.0, segments=16, radius_end=1.5, region=PLASTER)
    m.cone((0, 9.0, 0), 1.9, 2.2, segments=16, region=ROOF)
    m.box((0, 1.1, -2.0), (1.0, 2.2, 0.3), region=DOOR)
    for k in range(4):
        m.box((0, 8.5, -1.8), (0.25, 13.0, 0.12), rot=(0, 0, 45 + k * 90), region=WOOD)
    for k in range(4):
        a = math.radians(45 + k * 90)
        cx, cy = -math.sin(a) * 3.8, 8.5 + math.cos(a) * 3.8
        m.box((cx, cy, -1.9), (1.1, 4.6, 0.04), rot=(0, 0, 45 + k * 90), region=SAIL)
    m.save(OUT / "moara.obj", "moara")

    m = Model()  # ruina: ziduri de inaltimi diferite, coloane cazute
    rng = random.Random(7)
    for k in range(9):
        h = 1.0 + rng.random() * 3.5
        m.box((-6 + k * 1.5, h / 2, -5), (1.5, h, 0.7), region=STONE)
    for k in range(6):
        h = 0.6 + rng.random() * 3.0
        m.box((-6.4, h / 2, -4 + k * 1.6), (0.7, h, 1.6), region=STONE)
    for k in range(4):
        m.cylinder((2 + k * 1.2, 0.35, 1 + rng.random() * 3), 0.35, 2.6, axis="x", segments=10, region=STONE)
    m.cylinder((3, 2.2, -2), 0.4, 4.4, segments=10, region=STONE)
    m.save(OUT / "ruina.obj", "ruina")

    m = Model()
    m.box((0, 0.3, 0), (1.0, 0.6, 0.65), region=WOOD)
    m.cylinder((0, 0.6, 0), 0.32, 1.0, axis="x", segments=12, region=WOOD)
    for x in (-0.45, 0.45):
        m.box((x, 0.45, 0), (0.06, 0.95, 0.7), region=METAL)
    m.box((0, 0.55, -0.34), (0.14, 0.18, 0.04), region=METAL)
    m.save(OUT / "cufar.obj", "cufar")

    m = Model()
    for k, (y, z) in enumerate(((0.3, -0.6), (0.3, 0.0), (0.3, 0.6), (0.82, -0.3), (0.82, 0.3), (1.34, 0.0))):
        m.cylinder((0, y, z), 0.28, 3.0, axis="x", segments=10, region=BARK)
    m.save(OUT / "lemne.obj", "lemne")

    m = Model()
    m.cylinder((0, 2.5, 0), 0.06, 5.0, segments=6, region=WOOD)
    m.box((0.6, 4.4, 0), (1.2, 0.8, 0.03), region=FLAG)
    m.save(OUT / "steag.obj", "steag")

    m = Model()
    m.cylinder((0, 0.45, 0), 0.9, 0.9, segments=14, region=STONE)
    for x in (-0.8, 0.8):
        m.box((x, 1.4, 0), (0.12, 1.9, 0.12), region=WOOD)
    m.box((0, 2.4, 0), (2.0, 0.12, 1.4), rot=(0, 0, 0), region=ROOF)
    m.save(OUT / "fantana.obj", "fantana")

    m = Model()
    m.cylinder((0, 1.5, 0), 0.25, 3.0, segments=8, radius_end=0.16, region=BARK)
    m.ellipsoid((0, 4.2, 0), (2.1, 2.0, 2.1), slices=12, stacks=8, region=LEAF)
    m.ellipsoid((0.7, 5.2, 0.3), (1.3, 1.2, 1.3), slices=10, stacks=6, region=LEAF)
    m.save(OUT / "copac.obj", "copac")
    m = Model()
    m.cylinder((0, 1.0, 0), 0.22, 2.0, segments=8, region=BARK)
    for y, rad in ((2.2, 2.2), (3.8, 1.8), (5.2, 1.4), (6.5, 0.95)):
        m.cone((0, y + 0.9, 0), rad, 2.2, segments=10, region=PINE)
    m.save(OUT / "brad.obj", "brad")
    m = Model()
    m.ellipsoid((0, 0.6, 0), (1.8, 1.2, 1.5), slices=10, stacks=6, region=STONE)
    m.ellipsoid((1.2, 0.4, 0.6), (0.9, 0.7, 0.8), slices=8, stacks=5, region=STONE)
    m.save(OUT / "stanca.obj", "stanca")

    m = Model()
    m.box((0, 0.35, 0), (1.4, 0.5, 4.2), region=WOOD)
    m.cone((0, 0.35, -2.6), 0.7, 1.0, axis="z", segments=4, rot=(0, 0, 45), region=WOOD)
    m.box((0, 0.65, 0), (1.2, 0.08, 0.3), region=DARK)
    m.cylinder((0, 2.6, 0.3), 0.06, 4.2, segments=6, region=WOOD)
    m.box((0, 2.8, 0.6), (0.04, 3.0, 1.6), region=SAIL)
    m.save(OUT / "barca.obj", "barca")
    m = Model()
    m.box((0, 0.0, 0), (3.0, 0.2, 18.0), region=WOOD)
    for z in range(-8, 10, 3):
        for x in (-1.3, 1.3):
            m.cylinder((x, -1.2, z), 0.15, 2.6, segments=6, region=WOOD)
    m.save(OUT / "debarcader.obj", "debarcader")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    models()
