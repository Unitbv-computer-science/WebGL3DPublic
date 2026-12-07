#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 3 in assets/ (rulati din radacina repository-ului).

  python proiecte/p03_submarin/make_assets.py
"""

import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"

HULL = (0.0, 0.5, 1.0, 1.0)   # corpul: gri inchis sus, rosu sub linia de plutire
SAIL = (0.0, 0.0, 0.5, 0.5)   # turela: gri cu numarul
DARK = (0.5, 0.0, 1.0, 0.5)   # carme, elice


def submarine_texture() -> None:
    img = Image.new("RGB", (256, 256), (55, 60, 66))
    d = ImageDraw.Draw(img)
    # Corpul (jumatatea de sus a imaginii): v in [0.5, 1]; u = unghiul in jurul axei.
    # u = 0 este pe partea dreapta, u = 0.25 dedesubt: jumatatea de jos (u in 0..0.5) e rosie.
    d.rectangle([0, 0, 127, 127], fill=(130, 35, 30))
    for x0 in (0, 120, 248):
        d.rectangle([x0, 0, x0 + 8, 127], fill=(30, 30, 32))
    for x in range(136, 248, 16):
        d.line([x, 0, x, 127], fill=(48, 52, 58), width=1)
    # Turela: numarul de identificare.
    d.rectangle([0, 128, 127, 255], fill=(60, 64, 70))
    d.text((40, 175), "S-571", fill=(235, 235, 235))
    d.rectangle([128, 128, 255, 255], fill=(25, 25, 28))
    img = img.filter(ImageFilter.GaussianBlur(0.6))
    img.save(OUT / "submarin.png")


def submarine() -> None:
    m = Model()
    # ~40 m lungime; inainte = -Z. Corpul: cilindru + doua conuri rotunjite (elipsoizi).
    m.cylinder((0, 0, 0), 3.0, 26, axis="z", segments=28, caps=False, region=HULL)
    m.ellipsoid((0, 0, -13), (3.0, 3.0, 6.0), region=HULL)
    m.cylinder((0, 0, 17.5), 3.0, 9, axis="z", segments=28, radius_end=0.6, caps=True, region=HULL)
    m.box((0, 4.2, -4), (1.6, 3.6, 7.0), region=SAIL)                 # turela
    m.box((0, 4.6, -5.5), (5.2, 0.25, 1.4), region=SAIL)              # carmele de pe turela
    m.cylinder((0, 7.2, -3.5), 0.15, 2.0, region=DARK)                # periscop
    m.box((0, 0, 19.5), (7.5, 0.25, 2.0), region=DARK)                # stabilizatoare
    m.box((0, 0, 19.5), (0.25, 7.0, 2.0), region=DARK)
    m.save(OUT / "submarin.obj", "submarin")

    p = Model()
    for angle in range(0, 360, 72):
        p.box((0, 0.9, 0), (0.5, 1.8, 0.12), rot=(0, 0, angle), region=DARK)
    p.cylinder((0, 0, 0), 0.35, 0.6, axis="z", region=DARK)
    p.save(OUT / "elice.obj", "elice")


def wreck_texture() -> None:
    random.seed(4)
    img = Image.new("RGB", (256, 256), (92, 58, 38))
    d = ImageDraw.Draw(img)
    for _ in range(900):
        x, y, r = random.randint(0, 255), random.randint(0, 255), random.randint(2, 9)
        c = random.choice([(120, 70, 40), (70, 45, 32), (60, 80, 60), (140, 95, 55)])
        d.ellipse([x - r, y - r, x + r, y + r], fill=c)
    for y in range(0, 256, 32):
        d.line([0, y, 255, y], fill=(50, 35, 25), width=2)
    img.filter(ImageFilter.GaussianBlur(1.2)).save(OUT / "epava.png")


def wreck() -> None:
    m = Model()
    # O nava scufundata, aplecata pe o parte: corp, punte, cabina, cos de fum rupt.
    m.box((0, 3, 0), (10, 6, 48), region=(0, 0, 1, 1))
    m.box((0, 6.2, -4), (9, 0.4, 36), region=(0, 0, 1, 1))
    m.box((0, 8.5, 6), (7, 4, 9), region=(0, 0, 1, 1))
    m.cylinder((0, 12, 4), 1.3, 5, segments=12, region=(0, 0, 1, 1))
    m.cone((0, 4, -27), 5, 6, axis="z", rot=(0, 180, 0), segments=4, region=(0, 0, 1, 1))
    m.save(OUT / "epava.obj", "epava")


def rock() -> None:
    random.seed(9)
    m = Model()
    for _ in range(5):
        m.ellipsoid((random.uniform(-1, 1), random.uniform(0, 0.6), random.uniform(-1, 1)),
                    (random.uniform(1.0, 2.0), random.uniform(0.7, 1.3), random.uniform(1.0, 1.8)),
                    slices=10, stacks=6, rot=(random.uniform(0, 40), random.uniform(0, 360), 0))
    m.save(OUT / "stanca.obj", "stanca")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    submarine_texture()
    submarine()
    wreck_texture()
    wreck()
    rock()
