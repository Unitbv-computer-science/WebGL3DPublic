#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 5 in assets/ (rulati din radacina repository-ului).

  python proiecte/p05_batalie_spatiala/make_assets.py

Navele sunt modele proprii, simple (nu copii ale navelor din filme); asteroidul este o icosfera
deformata cu zgomot.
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

HULL = (0.0, 0.5, 0.5, 1.0)    # placi gri deschis
ACCENT = (0.5, 0.5, 1.0, 1.0)  # dungi colorate
DARK = (0.0, 0.0, 0.5, 0.5)    # motoare, tunuri
GLASS = (0.5, 0.0, 1.0, 0.5)   # cabina


def texture(name: str, accent: tuple[int, int, int]) -> None:
    random.seed(name)
    img = Image.new("RGB", (256, 256), (150, 154, 160))
    d = ImageDraw.Draw(img)
    for _ in range(60):  # panouri
        x, y = random.randint(0, 120), random.randint(0, 120)
        w, h = random.randint(8, 30), random.randint(8, 30)
        c = random.randint(125, 175)
        d.rectangle([x, y, x + w, y + h], fill=(c, c + 3, c + 8), outline=(110, 112, 118))
    d.rectangle([128, 0, 255, 127], fill=(150, 154, 160))
    for y in range(8, 128, 24):
        d.rectangle([128, y, 255, y + 9], fill=accent)
    d.rectangle([0, 128, 127, 255], fill=(45, 47, 52))
    d.rectangle([128, 128, 255, 255], fill=(20, 40, 70))
    d.rectangle([150, 150, 230, 200], fill=(60, 110, 170))
    img.filter(ImageFilter.GaussianBlur(0.5)).save(OUT / f"{name}.png")


def player() -> None:
    m = Model()
    # Inainte = -Z, ~14 m lungime. Fuzelaj ingust, botul ascutit, doua aripi in sageata cu tunuri.
    m.box((0, 0, 0.5), (1.8, 1.2, 9.0), region=HULL)
    m.cone((0, 0, -4.0), 0.9, 4.0, axis="z", rot=(0, 180, 0), segments=8, region=HULL)
    m.box((0, 0.75, -1.5), (1.1, 0.6, 2.6), region=GLASS)
    for s in (-1, 1):
        m.box((s * 3.2, 0, 2.2), (4.8, 0.25, 3.2), rot=(0, s * 18, 0), region=ACCENT)
        m.cylinder((s * 5.4, 0, 0.8), 0.18, 4.5, axis="z", segments=8, region=DARK)    # tunuri
        m.cylinder((s * 1.3, 0, 4.6), 0.55, 2.0, axis="z", segments=12, region=DARK)   # motoare
    m.box((0, 1.2, 4.0), (0.25, 1.8, 2.2), region=ACCENT)                                # deriva
    m.save(OUT / "nava.obj", "nava jucatorului")


def enemy() -> None:
    m = Model()
    # Inamicul: o nava in forma de pana, cu doua nacele laterale.
    m.box((0, 0, 0), (3.0, 1.0, 7.0), region=HULL)
    m.cone((0, 0, -4.5), 1.5, 2.5, axis="z", rot=(0, 180, 0), segments=6, region=HULL)
    m.box((0, 0.6, -0.5), (1.4, 0.5, 2.0), region=GLASS)
    for s in (-1, 1):
        m.box((s * 3.0, -0.2, 1.0), (3.2, 0.2, 4.0), rot=(0, 0, s * -12), region=ACCENT)
        m.cylinder((s * 4.4, -0.5, 0.5), 0.6, 5.0, axis="z", segments=10, region=DARK)
    m.save(OUT / "inamic.obj", "nava inamica")


def asteroid(subdivisions: int, name: str) -> None:
    # Icosfera subdivizata de 2 ori, cu varfurile impinse dupa o suma de sinusoide aleatoare.
    t = (1 + 5 ** 0.5) / 2
    verts = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
             (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    verts = [tuple(c / math.sqrt(sum(x * x for x in v)) for c in v) for v in verts]
    faces = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2),
             (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11),
             (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    for _ in range(subdivisions):
        cache: dict[tuple[int, int], int] = {}

        def mid(a: int, b: int) -> int:
            key = (min(a, b), max(a, b))
            if key not in cache:
                p = [(verts[a][i] + verts[b][i]) / 2 for i in range(3)]
                n = math.sqrt(sum(x * x for x in p))
                verts.append(tuple(x / n for x in p))
                cache[key] = len(verts) - 1
            return cache[key]

        new = []
        for a, b, c in faces:
            ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
            new += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        faces = new
    random.seed(3)
    waves = [(tuple(random.uniform(-1, 1) for _ in range(3)), random.uniform(1.5, 4.0), random.uniform(0, 6.3),
              random.uniform(0.04, 0.12)) for _ in range(10)]
    out = []
    for v in verts:
        r = 1.0
        for d, f, ph, a in waves:
            r += a * math.sin(f * (d[0] * v[0] + d[1] * v[1] + d[2] * v[2]) * 3 + ph)
        out.append((v[0] * r, v[1] * r * 0.85, v[2] * r))
    with (OUT / name).open("w", encoding="utf-8") as f:
        f.write("# asteroid - icosfera deformata (make_assets.py); normalele le calculeaza LoadObj\n")
        for p in out:
            f.write(f"v {p[0]:.4f} {p[1]:.4f} {p[2]:.4f}\n")
        for a, b, c in faces:
            f.write(f"f {a + 1} {b + 1} {c + 1}\n")
    print(f"{OUT / name}: {len(out)} varfuri, {len(faces)} fete")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    texture("nava", (40, 90, 200))
    texture("inamic", (170, 40, 40))
    player()
    enemy()
    asteroid(2, "asteroid.obj")      # de aproape: 320 de triunghiuri
    asteroid(1, "asteroid_lod.obj")  # de departe: 80 de triunghiuri (nivel de detaliu)
