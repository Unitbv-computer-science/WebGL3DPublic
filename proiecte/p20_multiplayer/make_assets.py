#!/usr/bin/env python3
"""Genereaza modelele, texturile si harta arenei pentru proiectul 20 in assets/ (rulati din radacina repository-ului).

  python proiecte/p20_multiplayer/make_assets.py

  arena.txt    harta (citita si de client, si de server): obstacolele ca cutii (centru, dimensiuni, inaltime, tip)
               si punctele de aparitie; arena are 44 x 44 m, cu ziduri de 3 m pe margine
  arena.obj    toate obstacolele si zidurile (un singur mesh), cu atlasul arena.png
  podea.obj    podeaua (UV repetat la 2 m), textura podea.png
  robot.obj    robotul jucatorului (plutitor, ~1.6 m; fata spre -Z, originea la sol); atlasul robot.png: carcasa
               alba (colorata cu culoarea jucatorului), articulatii inchise, vizorul luminos, metal
  tun.obj      tunul de pe umar (se inclina dupa privire; originea in articulatie)
  pad.obj      platforma de aparitie (inel luminos)
Sunetele se genereaza cu: python tools/sound_kit.py p20_multiplayer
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
HALF = 22.0
WALL_H = 3.0


def cell(i, j, n=2):
    e = 0.01
    return (i / n + e, j / n + e, (i + 1) / n - e, (j + 1) / n - e)


# atlasul arenei
CONCRETE, STRIPE, CRATE, METAL = cell(0, 1), cell(1, 1), cell(0, 0), cell(1, 0)
# atlasul robotului
SHELL, JOINT, VISOR, STEEL = cell(0, 1), cell(1, 1), cell(0, 0), cell(1, 0)

# Obstacolele: (x, z, latime pe X, adancime pe Z, inaltime, tip). Arena e simetrica fata de centru.
BOXES = [
    (0, 0, 6, 6, 2.6, "bloc"),
    (-11, -11, 6, 1.2, 2.2, "zid"), (-11, -8.6, 1.2, 3.6, 2.2, "zid"),
    (11, 11, 6, 1.2, 2.2, "zid"), (11, 8.6, 1.2, 3.6, 2.2, "zid"),
    (11, -11, 1.2, 6, 2.2, "zid"), (8.6, -11, 3.6, 1.2, 2.2, "zid"),
    (-11, 11, 1.2, 6, 2.2, "zid"), (-8.6, 11, 3.6, 1.2, 2.2, "zid"),
    (0, -15, 1.4, 1.4, 4.0, "coloana"), (0, 15, 1.4, 1.4, 4.0, "coloana"),
    (-15, 0, 1.4, 1.4, 4.0, "coloana"), (15, 0, 1.4, 1.4, 4.0, "coloana"),
    (-5, -6, 1.2, 1.2, 1.2, "lada"), (5, 6, 1.2, 1.2, 1.2, "lada"), (6, -5, 1.2, 1.2, 1.2, "lada"),
    (-6, 5, 1.2, 1.2, 1.2, "lada"), (-17, -5, 1.2, 1.2, 1.2, "lada"), (17, 5, 1.2, 1.2, 1.2, "lada"),
    (5, -17, 1.2, 1.2, 1.2, "lada"), (-5, 17, 1.2, 1.2, 1.2, "lada"), (-16, 16, 2.4, 1.2, 1.2, "lada"),
    (16, -16, 2.4, 1.2, 1.2, "lada"),
]
SPAWNS = [(-18, -18), (18, 18), (18, -18), (-18, 18), (0, -9), (0, 9), (-9, 0), (9, 0)]


def noise_fill(d, box, base, amount, rng, step=2):
    x0, y0, x1, y1 = box
    for y in range(y0, y1, step):
        for x in range(x0, x1, step):
            c = rng.randint(-amount, amount)
            d.rectangle([x, y, x + step - 1, y + step - 1], fill=tuple(max(0, min(255, v + c)) for v in base))


def textures():
    rng = random.Random(20)
    # podeaua: placi cu rosturi si marcaje
    img = Image.new("RGB", (512, 512))
    d = ImageDraw.Draw(img)
    noise_fill(d, (0, 0, 512, 512), (88, 92, 98), 6, rng, 4)
    for k in range(0, 512, 128):
        d.line([k, 0, k, 511], fill=(60, 62, 66), width=3)
        d.line([0, k, 511, k], fill=(60, 62, 66), width=3)
    d.rectangle([0, 0, 511, 511], outline=(60, 62, 66), width=3)
    for k in range(4):
        x = 32 + k * 128
        d.ellipse([x + 20, 20, x + 44, 44], outline=(120, 124, 130), width=2)
    img.filter(ImageFilter.SMOOTH).save(OUT / "podea.png")

    img = Image.new("RGB", (512, 512))
    d = ImageDraw.Draw(img)

    def box(i, j):
        return (i * 256, (1 - j) * 256, i * 256 + 256, (1 - j) * 256 + 256)

    noise_fill(d, box(0, 1), (150, 150, 146), 10, rng, 3)          # beton
    for y in range(0, 256, 64):
        d.line([0, y, 255, y], fill=(120, 120, 116), width=2)
    x0, y0, x1, y1 = box(1, 1)                                     # dungi de avertizare
    d.rectangle([x0, y0, x1, y1], fill=(30, 30, 32))
    for k in range(-8, 16):
        x = x0 + k * 32
        d.polygon([(x, y1), (x + 16, y1), (x + 16 + 256, y0), (x + 256, y0)], fill=(230, 180, 30))
    x0, y0, x1, y1 = box(0, 0)                                     # lada (lemn cu chenar)
    noise_fill(d, (x0, y0, x1, y1), (150, 105, 60), 12, rng, 2)
    for y in range(y0, y1, 32):
        d.line([x0, y, x1, y], fill=(110, 75, 40), width=2)
    d.rectangle([x0 + 4, y0 + 4, x1 - 5, y1 - 5], outline=(90, 60, 32), width=14)
    d.line([x0 + 10, y0 + 10, x1 - 10, y1 - 10], fill=(90, 60, 32), width=14)
    noise_fill(d, box(1, 0), (110, 116, 124), 8, rng, 2)           # metal
    x0, y0, x1, y1 = box(1, 0)
    for k in range(5):
        d.line([x0, y0 + 25 + k * 50, x1, y0 + 25 + k * 50], fill=(80, 84, 90), width=3)
    img.save(OUT / "arena.png")

    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 127, 127], fill=(240, 240, 240))          # carcasa (colorata)
    d.rectangle([0, 56, 127, 70], fill=(200, 200, 200))
    noise_fill(d, (128, 0, 256, 128), (40, 42, 46), 4, rng)        # articulatii
    d.rectangle([0, 128, 127, 255], fill=(255, 255, 255))          # vizorul (luminos)
    noise_fill(d, (128, 128, 256, 256), (150, 155, 162), 8, rng)   # metal
    img.save(OUT / "robot.png")


def arena():
    m = Model()
    for x, z, sx, sz, h, kind in BOXES:
        region = {"bloc": STRIPE, "zid": CONCRETE, "coloana": METAL, "lada": CRATE}[kind]
        m.box((x, h / 2, z), (sx, h, sz), region=region)
        if kind == "bloc":  # o banda luminoasa si o platforma pe bloc
            m.box((x, h + 0.05, z), (sx - 0.6, 0.1, sz - 0.6), region=METAL)
    # zidurile de pe margine (cu o banda de avertizare jos)
    t = 0.6
    for (cx, cz, sx, sz) in ((0, -HALF - t / 2, 2 * HALF + 2 * t, t), (0, HALF + t / 2, 2 * HALF + 2 * t, t),
                             (-HALF - t / 2, 0, t, 2 * HALF), (HALF + t / 2, 0, t, 2 * HALF)):
        m.box((cx, WALL_H / 2 + 0.4, cz), (sx, WALL_H - 0.8, sz), region=CONCRETE)
        m.box((cx, 0.2, cz), (sx, 0.4, sz), region=STRIPE)
        m.box((cx, WALL_H - 0.2, cz), (sx, 0.4, sz), region=METAL)
    # stalpi cu reflectoare in colturi
    for sx in (-1, 1):
        for sz in (-1, 1):
            m.cylinder((sx * (HALF - 0.5), 4.0, sz * (HALF - 0.5)), 0.18, 8.0, "y", 12, region=METAL)
            m.box((sx * (HALF - 0.9), 8.0, sz * (HALF - 0.9)), (0.9, 0.5, 0.9), region=METAL)
    m.save(OUT / "arena.obj", "arena: obstacolele si zidurile")

    f = Model()
    v = [((-HALF, 0, -HALF), (0, 1, 0), (0, 0)), ((HALF, 0, -HALF), (0, 1, 0), (1, 0)),
         ((HALF, 0, HALF), (0, 1, 0), (1, 1)), ((-HALF, 0, HALF), (0, 1, 0), (0, 1))]
    reps = 2 * HALF / 4.0  # o textura (4 placi) la 4 m
    f._add(v, [[3, 2, 1, 0]], (0, 0, 0), (0, 0, 0), (0, 0, reps, reps))
    f.save(OUT / "podea.obj", "podeaua arenei (UV repetat, 1 placa = 1 m)")

    with open(OUT / "arena.txt", "w", encoding="utf-8") as out:
        out.write("# Harta arenei (citita de client si de server). Coordonate in metri, Y in sus.\n")
        out.write(f"marime {HALF:g}\n")
        out.write("# box x z latime adancime inaltime tip\n")
        for x, z, sx, sz, h, kind in BOXES:
            out.write(f"box {x:g} {z:g} {sx:g} {sz:g} {h:g} {kind}\n")
        out.write("# spawn x z\n")
        for x, z in SPAWNS:
            out.write(f"spawn {x:g} {z:g}\n")


def robot():
    m = Model()
    m.cone((0, 0.32, 0), 0.32, 0.36, "y", 16, rot=(180, 0, 0), region=JOINT)    # duza de plutire
    m.cylinder((0, 0.5, 0), 0.44, 0.08, "y", 24, region=VISOR)                   # inelul luminos
    m.ellipsoid((0, 0.88, 0), (0.48, 0.42, 0.46), 20, 12, region=SHELL)           # corpul
    m.box((0, 0.88, 0.0), (0.98, 0.10, 0.36), region=JOINT)                       # centura
    m.ellipsoid((0, 1.34, -0.02), (0.30, 0.22, 0.28), 16, 10, region=SHELL)      # capul
    m.box((0, 1.36, -0.22), (0.36, 0.09, 0.12), region=VISOR)                    # vizorul
    m.cylinder((0, 1.6, 0.05), 0.012, 0.3, "y", 6, region=STEEL)                  # antena
    m.ellipsoid((0, 1.76, 0.05), (0.035, 0.035, 0.035), 8, 6, region=VISOR)
    for s in (-1, 1):
        m.ellipsoid((s * 0.52, 0.86, 0), (0.12, 0.12, 0.12), 10, 8, region=JOINT)  # umerii
        m.box((s * 0.58, 0.62, -0.05), (0.12, 0.36, 0.14), region=SHELL)           # bratele
    m.save(OUT / "robot.obj", "robotul (fata spre -Z), colorat cu culoarea jucatorului")

    g = Model()
    g.box((0, 0, -0.12), (0.18, 0.18, 0.34), region=STEEL)
    g.cylinder((0, 0, -0.45), 0.05, 0.4, "z", 12, region=JOINT)
    g.cylinder((0, 0, -0.66), 0.065, 0.04, "z", 12, region=VISOR)
    g.save(OUT / "tun.obj", "tunul: originea in articulatie, teava spre -Z")

    p = Model()
    p.cylinder((0, 0.03, 0), 1.0, 0.06, "y", 32, region=JOINT)
    p.cylinder((0, 0.065, 0), 0.8, 0.012, "y", 32, caps=False, region=VISOR)
    p.cylinder((0, 0.065, 0), 1.0, 0.012, "y", 32, caps=False, region=VISOR)
    p.save(OUT / "pad.obj", "platforma de aparitie")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    arena()
    robot()
    print("gata:", OUT)


if __name__ == "__main__":
    main()
