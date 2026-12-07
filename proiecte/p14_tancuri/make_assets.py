#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 14 in assets/ (rulati din radacina repository-ului).

  python proiecte/p14_tancuri/make_assets.py

Modele proprii, simplificate (un tanc si un elicopter generice, fara insemne reale). Piesele care se misca
sunt fisiere separate, fiecare cu originea in articulatia ei:
  tanc_corp.obj   - sasiul; originea pe sol, in centru; fata spre -Z
  tanc_turela.obj - originea pe axa de rotatie a turelei (se aseaza la (0, 2.05, 0.3) pe corp)
  tanc_teava.obj  - originea in tunul turelei (se aseaza la (0, 0.45, -1.6) pe turela); teava spre -Z
  senila.obj      - o senila (bucla in jurul axei X), cu senila.png: v = metri / 1.36 de-a lungul ei
                    (8 zale pe textura); se "deruleaza" deplasand coordonata v cu distanta parcursa
  roata_rulare.obj- roata de rulare (axa X), raza 0.42
  elicopter.obj   - fuzelajul; rotor.obj (pe ax, la (0, 2.9, 0.2)); rotor_coada.obj (axa X, la (0.35, 2.3, 8.6))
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
TL, TR, BL, BR = (0, 0.5, 0.5, 1), (0.5, 0.5, 1, 1), (0, 0, 0.5, 0.5), (0.5, 0, 1, 0.5)


def speckle(img, box, base, spread, count, seed, size=0):
    random.seed(seed)
    d = ImageDraw.Draw(img)
    d.rectangle(box, fill=base)
    x0, y0, x1, y1 = box
    for _ in range(count):
        x, y = random.randint(x0, x1), random.randint(y0, y1)
        c = random.randint(-spread, spread)
        col = tuple(max(0, min(255, v + c)) for v in base)
        if size:
            d.ellipse([x, y, x + size, y + size], fill=col)
        else:
            d.point((x, y), fill=col)


def camo(img, box, seed):
    """Camuflaj in trei tonuri de verde-maroniu (pete rotunjite)."""
    random.seed(seed)
    d = ImageDraw.Draw(img)
    x0, y0, x1, y1 = box
    d.rectangle(box, fill=(86, 92, 58))
    for col in ((62, 66, 40), (110, 96, 64)):
        for _ in range(26):
            x, y = random.randint(x0, x1), random.randint(y0, y1)
            w, h = random.randint(14, 40), random.randint(8, 22)
            d.ellipse([x, y, x + w, y + h], fill=col)
    speckle_noise(img, box, seed)


def speckle_noise(img, box, seed):
    random.seed(seed + 100)
    px = img.load()
    x0, y0, x1, y1 = box
    for _ in range((x1 - x0) * (y1 - y0) // 6):
        x, y = random.randint(x0, x1), random.randint(y0, y1)
        r, g, b = px[x, y]
        c = random.randint(-8, 8)
        px[x, y] = (max(0, min(255, r + c)), max(0, min(255, g + c)), max(0, min(255, b + c)))


def tank() -> None:
    # Atlas: TL camuflaj, TR metal inchis (roti, teava), BL senila (zale), BR detalii (trape, faruri).
    img = Image.new("RGB", (512, 512))
    camo(img, (0, 0, 255, 255), 1)
    speckle(img, (256, 0, 511, 255), (58, 60, 52), 8, 2000, 2)
    d = ImageDraw.Draw(img)
    speckle(img, (0, 256, 255, 511), (44, 42, 38), 6, 1500, 3)
    for y in range(256, 512, 16):  # zalele: 16 pe textura, de-a lungul lui v
        d.rectangle([0, y, 255, y + 4], fill=(78, 74, 66))
        for x in range(10, 250, 40):
            d.rectangle([x, y + 6, x + 18, y + 12], fill=(60, 58, 52))
    speckle(img, (256, 256, 511, 511), (80, 84, 60), 8, 1000, 4)
    d.ellipse([300, 300, 360, 360], fill=(52, 54, 44))
    d.rectangle([400, 300, 470, 330], fill=(240, 236, 210))
    img.save(OUT / "tanc.png")
    body, metal, track, detail = TL, TR, BL, BR

    m = Model()  # sasiul: 7 m x 3.4 m, partea de sus la 1.9 m
    m.box((0, 1.35, 0), (2.4, 1.1, 6.8), region=body)
    m.box((0, 1.55, -3.55), (2.4, 0.7, 0.6), rot=(-35, 0, 0), region=body)     # botul inclinat
    for s in (-1, 1):
        m.box((s * 1.45, 1.75, 0), (0.95, 0.12, 6.9), region=body)            # aripile peste senile
        m.box((s * 1.45, 1.4, 0), (0.08, 0.6, 6.6), region=body)              # aparatoarele laterale
    m.box((0, 1.98, 2.6), (2.2, 0.16, 1.6), region=detail)                    # grila motorului
    for s in (-0.7, 0.7):
        m.box((s, 1.72, -3.62), (0.25, 0.14, 0.1), region=detail)             # farurile
    m.save(OUT / "tanc_corp.obj", "sasiul tancului")

    m = Model()  # turela, originea pe axa de rotatie
    m.box((0, 0.42, 0.2), (2.6, 0.84, 3.4), region=body)
    m.box((0, 0.42, -1.55), (1.9, 0.7, 0.5), region=body)                      # mantaua tunului
    m.box((0, 0.42, 2.1), (2.2, 0.7, 0.6), region=body)                       # cutia din spate
    m.cylinder((0.6, 0.95, 0.4), 0.42, 0.18, segments=12, region=detail)      # trapa comandantului
    m.cylinder((0.6, 1.08, 0.4), 0.3, 0.12, segments=12, region=detail)
    m.box((-0.8, 1.0, 1.4), (0.04, 1.2, 0.04), region=metal)                  # antena
    m.save(OUT / "tanc_turela.obj", "turela")

    m = Model()  # teava, originea in tun, spre -Z
    m.cylinder((0, 0, -2.4), 0.09, 4.8, axis="z", segments=10, region=metal)
    m.cylinder((0, 0, -1.8), 0.16, 0.5, axis="z", segments=10, region=metal)  # evacuatorul de gaze
    m.cylinder((0, 0, -4.7), 0.13, 0.35, axis="z", segments=10, region=metal) # frana de gura
    m.save(OUT / "tanc_teava.obj", "teava")

    # Senila: o bucla in planul YZ (stadion: doua semicercuri + doua drepte), latimea 0.6 m pe X.
    r, half, y0 = 0.45, 2.9, 0.45
    pts = []
    for i in range(12):
        a = -math.pi / 2 + math.pi * i / 11
        pts.append((y0 + r * math.sin(a), half + r * math.cos(a)))  # capatul din spate (+Z)
    for i in range(12):
        a = math.pi / 2 + math.pi * i / 11
        pts.append((y0 + r * math.sin(a), -half + r * math.cos(a)))  # capatul din fata (-Z)
    pts.append(pts[0])
    lengths = [0.0]
    for a, b in zip(pts, pts[1:]):
        lengths.append(lengths[-1] + math.dist(a, b))
    total = lengths[-1]
    lines = [f"# senila - generata de make_assets.py; lungimea buclei {total:.2f} m; v = metri / 1.36 (senila.png: 8 zale)"]
    for (y, z), s in zip(pts, lengths):
        for x in (-0.3, 0.3):
            lines.append(f"v {x:.4f} {y:.4f} {z:.4f}")
    for (y, z), s in zip(pts, lengths):
        for u in (0.0, 1.0):
            lines.append(f"vt {u:.4f} {s / 1.36:.4f}")
    for k in range(len(pts) - 1):
        a, b = pts[k], pts[k + 1]
        ny, nz = -(b[1] - a[1]), (b[0] - a[0])  # normala spre exterior (bucla parcursa in sens trigonometric)
        ln = math.hypot(ny, nz) or 1
        lines.append(f"vn 0 {ny / ln:.4f} {nz / ln:.4f}")
    for k in range(len(pts) - 1):
        i0, i1 = 2 * k + 1, 2 * k + 3
        lines.append(f"f {i0}/{i0}/{k + 1} {i0 + 1}/{i0 + 1}/{k + 1} {i1 + 1}/{i1 + 1}/{k + 1} {i1}/{i1}/{k + 1}")
    (OUT / "senila.obj").write_text("\n".join(lines) + "\n", encoding="utf-8")

    img = Image.new("RGB", (64, 128))
    speckle(img, (0, 0, 63, 127), (44, 42, 38), 6, 600, 14)
    d = ImageDraw.Draw(img)
    for y in range(0, 128, 16):
        d.rectangle([0, y, 63, y + 4], fill=(82, 78, 70))
        d.rectangle([6, y + 7, 22, y + 12], fill=(60, 58, 52))
        d.rectangle([40, y + 7, 56, y + 12], fill=(60, 58, 52))
    img.save(OUT / "senila.png")

    m = Model()
    m.cylinder((0, 0, 0), 0.42, 0.5, axis="x", segments=14, region=metal)
    m.cylinder((0, 0, 0), 0.18, 0.56, axis="x", segments=10, region=detail)
    m.save(OUT / "roata_rulare.obj", "roata de rulare")


def helicopter() -> None:
    # Atlas: TL vopseaua (gri-verzui), TR geamurile, BL rotorul, BR detalii.
    img = Image.new("RGB", (256, 256))
    speckle(img, (0, 0, 127, 127), (88, 96, 90), 8, 800, 5)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 100, 127, 127], fill=(60, 66, 62))
    d.rectangle([128, 0, 255, 127], fill=(30, 40, 52))
    speckle(img, (0, 128, 127, 255), (40, 40, 40), 6, 600, 6)
    speckle(img, (128, 128, 255, 255), (70, 74, 70), 8, 600, 7)
    img.save(OUT / "elicopter.png")
    paint, glass, blade, detail = TL, TR, BL, BR
    m = Model()  # fata spre -Z, originea pe sol (patinele)
    m.ellipsoid((0, 1.6, -0.5), (1.1, 1.0, 2.6), region=paint)
    m.ellipsoid((0, 1.75, -2.4), (0.95, 0.75, 1.1), region=glass)            # cabina
    m.cylinder((0, 1.9, 4.6), 0.35, 7.0, axis="z", segments=10, radius_end=0.18, region=paint)  # grinda cozii
    m.box((0, 2.6, 8.3), (0.1, 1.4, 0.9), rot=(-20, 0, 0), region=paint)     # deriva
    m.box((0, 1.9, 7.8), (2.0, 0.08, 0.5), region=paint)                     # stabilizatorul
    m.box((0, 2.6, 0.2), (0.8, 0.4, 1.4), region=detail)                     # motorul
    m.cylinder((0, 2.8, 0.2), 0.12, 0.3, segments=8, region=detail)          # axul
    for s in (-1, 1):
        m.box((s * 0.9, 0.06, -0.4), (0.1, 0.08, 3.6), region=detail)       # patinele
        for z in (-1.4, 0.6):
            m.box((s * 0.75, 0.45, z), (0.08, 0.8, 0.08), rot=(0, 0, s * 20), region=detail)
    m.save(OUT / "elicopter.obj", "elicopter")
    m = Model()
    for a in (0, 90):
        m.box((0, 0, 0), (0.32, 0.05, 11.0), rot=(0, a, 0), region=blade)
    m.cylinder((0, 0, 0), 0.25, 0.2, segments=10, region=detail)
    m.save(OUT / "rotor.obj", "rotor principal")
    m = Model()
    for a in (0, 90):
        m.box((0, 0, 0), (0.05, 1.6, 0.18), rot=(a, 0, 0), region=blade)
    m.save(OUT / "rotor_coada.obj", "rotorul de coada")


def range_props() -> None:
    # Atlas obstacole: TL beton, TR otel ruginit, BL caramida (zid), BR butoaie (vopsea + dungi).
    img = Image.new("RGB", (256, 256))
    speckle(img, (0, 0, 127, 127), (150, 148, 140), 18, 2500, 8)
    speckle(img, (128, 0, 255, 127), (96, 62, 44), 16, 2000, 9)
    speckle(img, (0, 128, 127, 255), (140, 74, 54), 14, 1500, 10)
    d = ImageDraw.Draw(img)
    for y in range(128, 256, 10):
        d.line([0, y, 127, y], fill=(190, 180, 168), width=2)
        off = 0 if (y // 10) % 2 else 10
        for x in range(off, 128, 20):
            d.line([x, y, x, y + 10], fill=(190, 180, 168), width=2)
    speckle(img, (128, 128, 255, 255), (40, 70, 110), 8, 800, 11)
    for y in (160, 220):
        d.rectangle([128, y, 255, y + 8], fill=(200, 200, 196))
    img.save(OUT / "obstacole.png")
    concrete, steel, brick, barrel = TL, TR, BL, BR
    m = Model()
    m.box((0, 0.6, 0), (1.2, 1.2, 3.0), region=concrete)
    m.save(OUT / "bloc.obj", "bloc de beton")
    m = Model()  # ariciul antitanc: trei grinzi incrucisate
    for rot in ((0, 0, 55), (0, 0, -55), (90, 0, 0)):
        m.box((0, 0.75, 0), (0.18, 2.2, 0.18), rot=rot, region=steel)
    m.save(OUT / "arici.obj", "arici antitanc")
    m = Model()
    m.cylinder((0, 0.45, 0), 0.3, 0.9, segments=12, region=barrel)
    m.save(OUT / "butoi.obj", "butoi")
    m = Model()  # zid in ruina, 8 m
    m.box((0, 1.5, 0), (8.0, 3.0, 0.5), region=brick)
    m.box((-2.5, 3.4, 0), (3.0, 0.8, 0.5), region=brick)
    m.box((3.2, 3.2, 0), (1.6, 0.4, 0.5), region=brick)
    m.save(OUT / "zid.obj", "zid in ruina")
    # Tinta: panou de 3 x 2 m pe doua picioare, fata spre +Z.
    img = Image.new("RGB", (256, 256), (230, 226, 210))
    d = ImageDraw.Draw(img)
    for r, col in ((110, (30, 30, 30)), (85, (230, 226, 210)), (60, (30, 30, 30)), (35, (230, 226, 210)), (12, (200, 30, 30))):
        d.ellipse([128 - r, 128 - r, 128 + r, 128 + r], fill=col)
    img.save(OUT / "tinta.png")
    m = Model()
    m.box((0, 2.0, 0), (3.0, 2.0, 0.08), region=(0, 0, 1, 1))
    for s in (-1, 1):
        m.box((s * 1.2, 0.6, -0.1), (0.12, 1.2, 0.12), region=(0.02, 0.02, 0.04, 0.04))
    m.save(OUT / "tinta.obj", "tinta")


def ground() -> None:
    # Terenul poligonului: iarba uscata, cu pete de pamant (repetata la 16 m).
    img = Image.new("RGB", (256, 256))
    speckle(img, (0, 0, 255, 255), (104, 110, 62), 22, 14000, 12)
    d = ImageDraw.Draw(img)
    random.seed(13)
    for _ in range(14):
        x, y, r = random.randint(0, 255), random.randint(0, 255), random.randint(10, 30)
        d.ellipse([x - r, y - r, x + r, y + r], fill=(118, 100, 70))
    img.filter(ImageFilter.GaussianBlur(1.2)).save(OUT / "iarba.png")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    tank()
    helicopter()
    range_props()
    ground()
