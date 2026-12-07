#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 27 in assets/ (rulati din radacina repository-ului).

  python proiecte/p27_drone/make_assets.py

Modele proprii, simple:
  drona.obj      - corpul quadcopterului (0.9 m intre motoare, fata spre -Z); bratele in X, motoarele la
                   (+-0.45, 0.08, +-0.45); camera sub bot, la (0, -0.1, -0.22). Culoarea carcasei vine din
                   culoarea instantei (regiunea "carcasa" a atlasului e alba)
  elice.obj      - o elice (doua pale, 0.5 m), centrata in origine, in planul XZ; se roteste in jurul lui Y
  pasare.obj     - corpul pasarii (0.5 m, ciocul spre -Z)
  aripa.obj      - o aripa (de la origine spre +X, 0.55 m); cealalta e oglindita (scale x = -1)
  copac.obj, brad.obj - copacii (originea la baza)
  drone.png      - atlasul (2 x 2): carcasa, negru (brate, motoare), lentila / LED-uri, penele pasarii
  iarba.png (8 m), fatada.png (3 x 3 m: perete si fereastra), platforma.png (platforma de decolare, 24 m)
"""

import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"
SHELL, DARK, LENS, FEATHER = (0.01, 0.51, 0.49, 0.99), (0.51, 0.51, 0.99, 0.99), (0.01, 0.01, 0.49, 0.49), (0.51, 0.01, 0.99, 0.49)


def noise(img, box, amount, seed):
    random.seed(seed)
    px = img.load()
    x0, y0, x1, y1 = box
    for y in range(y0, y1):
        for x in range(x0, x1):
            c = random.randint(-amount, amount)
            px[x, y] = tuple(max(0, min(255, v + c)) for v in px[x, y][:3])


def textures() -> None:
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 127, 127], fill=(245, 245, 245))
    d.rectangle([0, 58, 127, 70], fill=(220, 220, 222))
    d.rectangle([128, 0, 255, 127], fill=(34, 36, 40))
    d.rectangle([0, 128, 127, 255], fill=(20, 30, 45))
    d.ellipse([30, 158, 98, 226], fill=(60, 90, 140))
    d.ellipse([50, 178, 70, 198], fill=(200, 220, 255))
    d.rectangle([128, 128, 255, 255], fill=(120, 96, 70))
    for k in range(136, 256, 8):
        d.line([k, 128, k - 6, 255], fill=(90, 70, 52), width=3)
    img.save(OUT / "drone.png")

    img = Image.new("RGB", (256, 256), (92, 128, 64))
    noise(img, (0, 0, 256, 256), 16, 4)
    img.filter(ImageFilter.GaussianBlur(0.8)).save(OUT / "iarba.png")

    img = Image.new("RGB", (128, 128), (226, 222, 214))
    noise(img, (0, 0, 128, 128), 6, 5)
    d = ImageDraw.Draw(img)
    d.rectangle([28, 28, 100, 100], fill=(245, 245, 245))
    d.rectangle([34, 34, 94, 94], fill=(64, 80, 98))
    d.line([64, 34, 64, 94], fill=(245, 245, 245), width=4)
    d.line([34, 64, 94, 64], fill=(245, 245, 245), width=3)
    img.save(OUT / "fatada.png")

    n = 256  # platforma: beton, cerc galben si litera H
    img = Image.new("RGB", (n, n), (150, 150, 146))
    noise(img, (0, 0, n, n), 8, 6)
    d = ImageDraw.Draw(img)
    d.ellipse([28, 28, n - 28, n - 28], outline=(235, 200, 40), width=10)
    d.rectangle([88, 72, 104, 184], fill=(240, 240, 235))
    d.rectangle([152, 72, 168, 184], fill=(240, 240, 235))
    d.rectangle([104, 120, 152, 136], fill=(240, 240, 235))
    img.save(OUT / "platforma.png")


def models() -> None:
    m = Model()
    m.box((0, 0.0, 0), (0.28, 0.1, 0.4), region=SHELL)
    m.ellipsoid((0, 0.05, -0.02), (0.16, 0.08, 0.22), slices=12, stacks=6, region=SHELL)
    for rot in (45, -45):
        m.box((0, 0.0, 0), (1.27, 0.035, 0.05), rot=(0, rot, 0), region=DARK)
    for x in (-0.45, 0.45):
        for z in (-0.45, 0.45):
            m.cylinder((x, 0.03, z), 0.045, 0.09, segments=10, region=DARK)
            m.cylinder((x, -0.08, z), 0.012, 0.16, segments=6, region=DARK)   # picioarele
    m.ellipsoid((0, -0.1, -0.22), (0.05, 0.05, 0.05), slices=8, stacks=4, region=LENS)
    m.box((0, 0.06, 0.2), (0.06, 0.02, 0.02), region=LENS)
    m.save(OUT / "drona.obj", "drona")

    m = Model()
    m.box((0, 0, 0), (0.5, 0.008, 0.045), rot=(0, 0, 0), region=DARK)
    m.cylinder((0, 0, 0), 0.02, 0.03, segments=8, region=DARK)
    m.save(OUT / "elice.obj", "elice")

    m = Model()
    m.ellipsoid((0, 0, 0), (0.09, 0.08, 0.24), slices=10, stacks=6, region=FEATHER)
    m.ellipsoid((0, 0.04, -0.2), (0.06, 0.06, 0.07), slices=8, stacks=5, region=FEATHER)
    m.cone((0, 0.03, -0.29), 0.02, 0.07, axis="z", segments=6, rot=(0, 180, 0), region=DARK)
    m.box((0, 0.0, 0.26), (0.14, 0.015, 0.12), region=FEATHER)
    m.save(OUT / "pasare.obj", "pasare")

    m = Model()
    m.box((0.28, 0, 0), (0.55, 0.012, 0.16), region=FEATHER)
    m.box((0.5, 0, 0.03), (0.14, 0.01, 0.12), rot=(0, 12, 0), region=FEATHER)
    m.save(OUT / "aripa.obj", "aripa")

    m = Model()
    m.cylinder((0, 1.8, 0), 0.3, 3.6, segments=8, radius_end=0.22, region=DARK)
    m.ellipsoid((0, 5.6, 0), (2.8, 2.6, 2.8), slices=12, stacks=8, region=SHELL)
    m.ellipsoid((1.1, 6.6, 0.5), (1.7, 1.5, 1.7), slices=10, stacks=6, region=SHELL)
    m.save(OUT / "copac.obj", "copac")

    m = Model()
    m.cylinder((0, 1.2, 0), 0.25, 2.4, segments=8, radius_end=0.18, region=DARK)
    for k, (y, r, h) in enumerate([(3.0, 2.4, 3.6), (5.0, 1.8, 3.0), (6.9, 1.2, 2.6), (8.5, 0.7, 2.0)]):
        m.cone((0, y, 0), r, h, segments=10, rot=(0, 15 * k, 0), region=SHELL)
    m.save(OUT / "brad.obj", "brad")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    models()
