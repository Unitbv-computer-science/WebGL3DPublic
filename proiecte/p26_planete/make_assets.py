#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 26 in assets/ (rulati din radacina repository-ului).

  python proiecte/p26_planete/make_assets.py

Planeta insasi se genereaza in program (din seed). Aici sunt doar:
  brad.obj, foios.obj, palmier.obj, cactus.obj, tufis.obj, piatra.obj
                    - vegetatia si pietrele (originea la baza, pe sol; inaltimi 2-12 m); culoarea frunzelor
                      vine din culoarea instantei (regiunea "frunze" a atlasului e aproape alba)
  vegetatie.png     - atlasul lor (2 x 2): frunze, scoarta, piatra, cactus
  detaliu.png       - zgomot gri care se repeta (detaliul terenului, proiectat pe trei axe)
  roca.png          - roca stratificata (pantele abrupte)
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
LEAF, BARK, ROCK, CACTUS = (0.01, 0.51, 0.49, 0.99), (0.51, 0.51, 0.99, 0.99), (0.01, 0.01, 0.49, 0.49), (0.51, 0.01, 0.99, 0.49)


def tile_noise(size, scales, seed):
    """Zgomot care se repeta (suma de octave de zgomot de valoare pe grile periodice)."""
    rnd = random.Random(seed)
    acc = [[0.0] * size for _ in range(size)]
    total = 0.0
    for cells, weight in scales:
        grid = [[rnd.random() for _ in range(cells)] for _ in range(cells)]
        for y in range(size):
            fy = y / size * cells
            y0 = int(fy) % cells
            y1 = (y0 + 1) % cells
            ty = fy - int(fy)
            ty = ty * ty * (3 - 2 * ty)
            for x in range(size):
                fx = x / size * cells
                x0 = int(fx) % cells
                x1 = (x0 + 1) % cells
                tx = fx - int(fx)
                tx = tx * tx * (3 - 2 * tx)
                a = grid[y0][x0] * (1 - tx) + grid[y0][x1] * tx
                b = grid[y1][x0] * (1 - tx) + grid[y1][x1] * tx
                acc[y][x] += weight * (a * (1 - ty) + b * ty)
        total += weight
    return [[v / total for v in row] for row in acc]


def textures() -> None:
    n = tile_noise(256, [(4, 1.0), (8, 0.6), (16, 0.4), (32, 0.25), (64, 0.15)], 7)
    img = Image.new("L", (256, 256))
    img.putdata([int(max(0, min(255, 128 + (v - 0.5) * 300))) for row in n for v in row])
    img.convert("RGB").save(OUT / "detaliu.png")

    # roca: straturi orizontale deformate de zgomot
    n = tile_noise(256, [(4, 1.0), (16, 0.4), (64, 0.2)], 8)
    img = Image.new("RGB", (256, 256))
    px = img.load()
    for y in range(256):
        for x in range(256):
            v = n[y][x]
            band = 0.5 + 0.5 * math.sin((y / 256.0 * 6 + v * 2.5) * 2 * math.pi)
            g = 95 + 60 * band + 50 * (v - 0.5)
            px[x, y] = (int(g * 1.02), int(g * 0.97), int(g * 0.9))
    img.save(OUT / "roca.png")

    # atlasul vegetatiei
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    rnd = random.Random(3)
    d.rectangle([0, 0, 127, 127], fill=(225, 235, 220))         # frunze (se coloreaza pe instanta)
    for _ in range(500):
        x, y = rnd.randrange(128), rnd.randrange(128)
        c = rnd.randrange(170, 250)
        d.ellipse([x - 3, y - 2, x + 3, y + 2], fill=(c, c + 5 if c < 250 else 255, c - 10))
    d.rectangle([128, 0, 255, 127], fill=(96, 70, 50))           # scoarta
    for x in range(128, 256, 6):
        d.line([x + rnd.randrange(3), 0, x + rnd.randrange(3), 127], fill=(70, 50, 36), width=2)
    d.rectangle([0, 128, 127, 255], fill=(128, 124, 118))        # piatra
    for _ in range(300):
        x, y = rnd.randrange(128), 128 + rnd.randrange(128)
        c = rnd.randrange(90, 170)
        d.point((x, y), fill=(c, c, c - 4))
    d.rectangle([128, 128, 255, 255], fill=(70, 135, 70))        # cactus
    for x in range(132, 256, 10):
        d.line([x, 128, x, 255], fill=(50, 105, 50), width=3)
    img.filter(ImageFilter.GaussianBlur(0.6)).save(OUT / "vegetatie.png")


def models() -> None:
    m = Model()  # bradul: 9 m
    m.cylinder((0, 1.2, 0), 0.22, 2.4, segments=8, radius_end=0.16, region=BARK)
    for k, (y, r, h) in enumerate([(2.6, 2.2, 3.2), (4.4, 1.7, 2.8), (6.1, 1.2, 2.4), (7.6, 0.7, 1.9)]):
        m.cone((0, y, 0), r, h, segments=10, rot=(0, 17 * k, 0), region=LEAF)
    m.save(OUT / "brad.obj", "brad")

    m = Model()  # foiosul: 8 m
    m.cylinder((0, 1.6, 0), 0.25, 3.2, segments=8, radius_end=0.18, region=BARK)
    m.ellipsoid((0, 4.8, 0), (2.4, 2.2, 2.4), slices=12, stacks=8, region=LEAF)
    m.ellipsoid((1.0, 5.8, 0.4), (1.5, 1.4, 1.5), slices=10, stacks=6, region=LEAF)
    m.ellipsoid((-0.9, 5.4, -0.6), (1.4, 1.3, 1.4), slices=10, stacks=6, region=LEAF)
    m.save(OUT / "foios.obj", "foios")

    m = Model()  # palmierul: trunchi curbat din segmente, frunze lungi
    x = 0.0
    for k in range(6):
        y = 0.9 + k * 1.6
        m.cylinder((x, y, 0), 0.26 - k * 0.02, 1.7, segments=8, rot=(0, 0, -4 - k * 2), region=BARK)
        x += 0.12 + k * 0.05
    top = (x, 0.9 + 6 * 1.6 - 0.4, 0)
    for k in range(7):
        a = k * 360 / 7
        m.box((top[0] + 1.6 * math.cos(math.radians(a)), top[1] - 0.3, 1.6 * math.sin(math.radians(a))),
              (3.4, 0.08, 0.9), rot=(0, -a, -18), region=LEAF)
    m.save(OUT / "palmier.obj", "palmier")

    m = Model()  # cactusul: 3.5 m
    m.cylinder((0, 1.75, 0), 0.32, 3.5, segments=10, region=CACTUS)
    m.ellipsoid((0, 3.5, 0), (0.32, 0.25, 0.32), slices=10, stacks=4, region=CACTUS)
    for side, h in ((1, 1.6), (-1, 2.2)):
        m.cylinder((side * 0.6, h, 0), 0.2, 0.7, axis="x", segments=8, region=CACTUS)
        m.cylinder((side * 0.9, h + 0.6, 0), 0.2, 1.2, segments=8, region=CACTUS)
        m.ellipsoid((side * 0.9, h + 1.2, 0), (0.2, 0.15, 0.2), slices=8, stacks=4, region=CACTUS)
    m.save(OUT / "cactus.obj", "cactus")

    m = Model()  # tufisul: 1.3 m
    for (x, z, r) in ((0, 0, 0.9), (0.6, 0.3, 0.6), (-0.5, 0.4, 0.55), (0.1, -0.6, 0.6)):
        m.ellipsoid((x, r * 0.8, z), (r, r * 0.85, r), slices=8, stacks=5, region=LEAF)
    m.save(OUT / "tufis.obj", "tufis")

    m = Model()  # piatra: bolovan turtit
    m.ellipsoid((0, 0.35, 0), (1.1, 0.7, 0.9), slices=7, stacks=4, rot=(8, 25, 5), region=ROCK)
    m.ellipsoid((0.7, 0.2, 0.5), (0.5, 0.35, 0.45), slices=6, stacks=3, region=ROCK)
    m.save(OUT / "piatra.obj", "piatra")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    models()
