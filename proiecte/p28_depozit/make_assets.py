#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 28 in assets/ (rulati din radacina repository-ului).

  python proiecte/p28_depozit/make_assets.py

Modele proprii, simple (o celula a depozitului are 1.5 m; originea fiecarui model e jos, in centru):
  robot.obj   - robotul (AGV 1.0 x 1.0 m, fata spre -Z) cu catargul in spate; carcasa ia culoarea instantei
  furca.obj   - platforma liftului (urca pe catarg, de la y = 0.4 la 2.6); cutia sta pe ea la y = 0.08
  raft.obj    - un raft de 1.4 x 1.4 m cu 3 niveluri (polite la y = 0.1, 1.15, 2.2) si 4 stalpi de 3.3 m
  cutie.obj   - o cutie de 0.8 m (produsul); culoarea etichetei vine din culoarea instantei
  banda.obj   - banda transportoare a unei statii (3 m pe X, inalta de 0.8 m)
  incarcator.obj - statia de incarcare (pe perete, fata spre +X)
  depozit.png - atlasul (2 x 2): carcasa (alba), metal inchis, carton, albastrul rafturilor
  beton.png (4 m), perete.png (tabla cutata, 3 m)
"""

import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"
SHELL, DARK, CARD, BLUE = (0.01, 0.51, 0.49, 0.99), (0.51, 0.51, 0.99, 0.99), (0.01, 0.01, 0.49, 0.49), (0.51, 0.01, 0.99, 0.49)


def noise(img, amount, seed):
    random.seed(seed)
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            c = random.randint(-amount, amount)
            px[x, y] = tuple(max(0, min(255, v + c)) for v in px[x, y][:3])


def textures() -> None:
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 127, 127], fill=(245, 245, 245))
    d.rectangle([0, 100, 127, 108], fill=(40, 40, 40))            # banda neagra pe carcasa
    d.rectangle([128, 0, 255, 127], fill=(60, 62, 66))
    d.rectangle([0, 128, 127, 255], fill=(196, 152, 98))          # carton
    d.rectangle([0, 186, 127, 196], fill=(170, 128, 80))          # banda adeziva
    d.rectangle([30, 140, 98, 176], fill=(250, 250, 245))         # eticheta
    for k in range(36, 94, 6):
        d.line([k, 146, k, 170], fill=(20, 20, 20), width=2 if k % 12 else 1)  # cod de bare
    d.rectangle([128, 128, 255, 255], fill=(40, 90, 170))
    img.save(OUT / "depozit.png")

    img = Image.new("RGB", (256, 256), (150, 150, 146))
    noise(img, 10, 3)
    img = img.filter(ImageFilter.GaussianBlur(0.7))
    d = ImageDraw.Draw(img)
    d.line([0, 0, 255, 0], fill=(120, 120, 118), width=2)           # rosturile placilor (4 m)
    d.line([0, 0, 0, 255], fill=(120, 120, 118), width=2)
    img.save(OUT / "beton.png")

    img = Image.new("RGB", (128, 128), (200, 204, 208))
    d = ImageDraw.Draw(img)
    for x in range(0, 128, 16):                                     # tabla cutata
        d.rectangle([x, 0, x + 5, 127], fill=(176, 180, 186))
        d.line([x + 6, 0, x + 6, 127], fill=(225, 228, 232))
    img.save(OUT / "perete.png")


def models() -> None:
    m = Model()
    m.box((0, 0.25, 0), (1.0, 0.3, 1.0), region=SHELL)
    m.box((0, 0.42, 0), (0.9, 0.04, 0.9), region=DARK)
    for x in (-0.42, 0.42):
        for z in (-0.32, 0.32):
            m.cylinder((x, 0.1, z), 0.1, 0.08, axis="x", segments=10, region=DARK)
    for x in (-0.38, 0.38):
        m.box((x, 1.7, 0.44), (0.08, 2.8, 0.08), region=DARK)      # catargul
    m.box((0, 3.08, 0.44), (0.84, 0.06, 0.08), region=DARK)
    m.box((0, 0.3, -0.505), (0.5, 0.06, 0.01), region=DARK)         # senzorul din fata
    m.save(OUT / "robot.obj", "robot")

    m = Model()
    m.box((0, 0.03, 0), (0.86, 0.06, 0.82), region=SHELL)
    m.box((0, 0.2, 0.39), (0.86, 0.34, 0.04), region=SHELL)
    m.save(OUT / "furca.obj", "furca")

    m = Model()
    for x in (-0.68, 0.68):
        for z in (-0.68, 0.68):
            m.box((x, 1.65, z), (0.07, 3.3, 0.07), region=BLUE)
    for y in (0.1, 1.15, 2.2):
        m.box((0, y, 0), (1.42, 0.05, 1.42), region=DARK)
        for z in (-0.68, 0.68):
            m.box((0, y + 0.05, z), (1.42, 0.08, 0.05), region=BLUE)
    m.box((0, 3.28, 0), (1.42, 0.05, 0.08), region=BLUE)
    m.save(OUT / "raft.obj", "raft")

    m = Model()
    m.box((0, 0.4, 0), (0.8, 0.8, 0.8), region=CARD)
    m.save(OUT / "cutie.obj", "cutie")

    m = Model()
    m.box((0, 0.74, 0), (3.0, 0.06, 0.9), region=DARK)
    for x in (-1.4, 1.4):
        for z in (-0.4, 0.4):
            m.box((x, 0.36, z), (0.08, 0.72, 0.08), region=DARK)
    for k in range(10):
        m.cylinder((-1.35 + k * 0.3, 0.72, 0), 0.04, 0.86, axis="z", segments=8, region=SHELL)
    m.box((0, 0.8, 0.47), (3.0, 0.12, 0.04), region=BLUE)
    m.box((0, 0.8, -0.47), (3.0, 0.12, 0.04), region=BLUE)
    m.save(OUT / "banda.obj", "banda")

    m = Model()
    m.box((-0.15, 0.8, 0), (0.3, 1.6, 0.9), region=SHELL)
    m.box((0.02, 1.2, 0), (0.04, 0.4, 0.5), region=DARK)
    m.box((0.1, 0.12, 0), (0.5, 0.06, 0.6), region=DARK)
    m.save(OUT / "incarcator.obj", "incarcator")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    models()
