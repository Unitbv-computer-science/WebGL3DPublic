#!/usr/bin/env python3
"""Genereaza modelele si textura proiectului 6 in assets/ (rulati din radacina repository-ului).

  python proiecte/p06_titanic/make_assets.py

Pachebotul este un model propriu, simplificat (un transatlantic cu patru cosuri, ~270 m), nu o copie
a vreunui model din filme sau jocuri. Aisbergul: icosfera deformata cu zgomot.
"""

import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"

HULL = (0.0, 0.5, 0.5, 1.0)      # corpul: negru sus, dunga alba, rosu sub linia de plutire
WHITE = (0.5, 0.5, 1.0, 1.0)     # suprastructura alba cu ferestre
FUNNEL = (0.0, 0.0, 0.5, 0.5)    # cosuri: galben-brun cu varful negru
DECK = (0.5, 0.0, 1.0, 0.5)      # puntea de lemn


def texture() -> None:
    img = Image.new("RGB", (512, 512), (20, 20, 22))
    d = ImageDraw.Draw(img)
    # Corpul (stanga sus, v de la 0.5 la 1): textura se intinde pe inaltimea cutiei: jos rosu, sus negru.
    d.rectangle([0, 0, 255, 255], fill=(18, 18, 20))
    d.rectangle([0, 150, 255, 255], fill=(120, 28, 22))      # sub linia de plutire
    d.rectangle([0, 138, 255, 146], fill=(220, 220, 215))    # dunga
    for y in (40, 70, 100):                                  # randuri de hublouri (intunecate ziua)
        for x in range(4, 256, 8):
            d.ellipse([x, y, x + 3, y + 3], fill=(60, 60, 55))
    # Suprastructura (dreapta sus): alb cu ferestre.
    d.rectangle([256, 0, 511, 255], fill=(225, 225, 220))
    for y in range(30, 250, 60):
        for x in range(262, 512, 12):
            d.rectangle([x, y, x + 6, y + 14], fill=(70, 80, 90))
    # Cosurile (stanga jos): buff, varful negru (v mare = sus in model).
    d.rectangle([0, 256, 255, 511], fill=(200, 150, 70))
    d.rectangle([0, 256, 255, 300], fill=(15, 15, 15))
    # Puntea (dreapta jos): scanduri.
    for x in range(256, 512, 6):
        c = random.randint(150, 175)
        d.rectangle([x, 256, x + 5, 511], fill=(c, int(c * 0.78), int(c * 0.5)))
    img.save(OUT / "pachebot.png")


def liner() -> None:
    m = Model()
    # Axa navei: inainte = -Z. Lungime 270 m, latime 28 m; linia de plutire la y = 0 (pescajul 10 m).
    L, W = 230.0, 28.0
    m.box((0, 4, 10), (W, 26, L), region=HULL)                              # corpul (-9 .. 17)
    # Prova: doua placi inclinate care se intalnesc (o pana), pupa rotunjita.
    for s in (-1, 1):
        m.box((s * 7.2, 4, -L / 2 + 10 - 16), (0.8, 26, 34), rot=(0, s * -24, 0), region=HULL)
    m.cylinder((0, 4, L / 2 + 10), W / 2, 26, axis="y", segments=16, caps=True, region=HULL)
    m.box((0, 17.2, 0), (W - 1, 0.5, L + 20), region=DECK)                  # puntea principala
    # Suprastructura: trei niveluri descrescatoare.
    m.box((0, 21, 5), (22, 7, 170), region=WHITE)
    m.box((0, 27, 0), (19, 5, 140), region=WHITE)
    m.box((0, 31, -55), (15, 4, 22), region=WHITE)                          # puntea de comanda
    # Patru cosuri inclinate spre pupa.
    for z in (-42, -6, 30, 66):
        m.cylinder((0, 45, z), 4.2, 22, axis="y", segments=16, rot=(-6, 0, 0), region=FUNNEL)
    # Catargele.
    m.cylinder((0, 45, -105), 0.5, 60, axis="y", segments=6)
    m.cylinder((0, 45, 105), 0.5, 55, axis="y", segments=6)
    m.save(OUT / "pachebot.obj", "transatlantic")


def iceberg() -> None:
    t = (1 + 5 ** 0.5) / 2
    verts = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
             (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    verts = [tuple(c / math.sqrt(sum(x * x for x in v)) for c in v) for v in verts]
    faces = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2),
             (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11),
             (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    for _ in range(3):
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
    random.seed(11)
    waves = [(tuple(random.uniform(-1, 1) for _ in range(3)), random.uniform(1.0, 5.0), random.uniform(0, 6.3),
              random.uniform(0.05, 0.14)) for _ in range(14)]
    out = []
    for v in verts:
        r = 1.0
        for d, f, ph, a in waves:
            r += a * math.sin(f * (d[0] * v[0] + d[1] * v[1] + d[2] * v[2]) * 2 + ph)
        y = v[1] * r
        # Partea de sus: un varf ascutit si un platou; jos se ingusteaza (o mare parte e sub apa).
        y = y * (1.6 if y > 0 else 1.2) + (0.6 * max(0.0, 1 - abs(v[0] - 0.3) * 2) if y > 0.3 else 0)
        out.append((v[0] * r * 1.3, y, v[2] * r))
    with (OUT / "aisberg.obj").open("w", encoding="utf-8") as f:
        f.write("# aisberg - icosfera deformata (make_assets.py); raza ~1, se scaleaza in program\n")
        for p in out:
            f.write(f"v {p[0]:.4f} {p[1]:.4f} {p[2]:.4f}\n")
        for a, b, c in faces:
            f.write(f"f {a + 1} {b + 1} {c + 1}\n")
    print(f"{OUT / 'aisberg.obj'}: {len(out)} varfuri, {len(faces)} fete")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    random.seed(1)
    texture()
    liner()
    iceberg()
