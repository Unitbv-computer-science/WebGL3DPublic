#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 1 in assets/ (rulati din radacina repository-ului).

  python proiecte/p01_zbor/make_assets.py

Relieful (assets/relief_brasov.png) vine din SRTM:
  python tools/srtm_crop.py N45E025.hgt --center 45.63 25.55 --size-km 24 --pixels 513 \
      --out proiecte/p01_zbor/assets/relief_brasov.png
"""

import sys
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"

# Atlasul avionului (256 x 256): fiecare piesa foloseste o regiune (u0, v0, u1, v1).
BODY = (0.0, 0.5, 1.0, 1.0)      # fuzelaj: alb cu dunga albastra si geamuri
WING = (0.0, 0.25, 0.5, 0.5)     # aripi: alb cu varfuri rosii
TAIL = (0.5, 0.25, 1.0, 0.5)     # coada: rosu
DARK = (0.0, 0.0, 0.25, 0.25)    # roti, elice
GLASS = (0.25, 0.0, 0.5, 0.25)   # parbriz


def airplane_texture() -> None:
    img = Image.new("RGB", (256, 256), (235, 235, 238))
    d = ImageDraw.Draw(img)
    # PIL are originea sus; v = 1 in OBJ este sus in imagine.
    # Fuzelaj (jumatatea de sus): dunga albastra si sirul de geamuri.
    d.rectangle([0, 0, 255, 127], fill=(240, 240, 244))
    d.rectangle([0, 52, 255, 64], fill=(25, 70, 160))
    d.rectangle([0, 66, 255, 70], fill=(220, 40, 40))
    for x in range(20, 120, 14):
        d.rectangle([x, 34, x + 8, 44], fill=(40, 50, 70))
    # Aripi: alb, varfuri rosii.
    d.rectangle([0, 128, 127, 191], fill=(230, 230, 235))
    d.rectangle([0, 128, 14, 191], fill=(200, 30, 30))
    d.rectangle([113, 128, 127, 191], fill=(200, 30, 30))
    # Coada: rosie cu o dunga alba.
    d.rectangle([128, 128, 255, 191], fill=(200, 35, 35))
    d.rectangle([128, 155, 255, 162], fill=(240, 240, 240))
    # Negru (roti, elice) si geam.
    d.rectangle([0, 192, 63, 255], fill=(25, 25, 28))
    d.rectangle([64, 192, 127, 255], fill=(60, 90, 120))
    img.save(OUT / "avion.png")


def airplane() -> None:
    m = Model()
    # Avion de turism (~8 m lungime, anvergura 11 m). Inainte = -Z, sus = +Y, originea la centrul de greutate.
    m.cylinder((0, 0.0, -0.4), 0.62, 4.6, axis="z", radius_end=0.7, region=BODY)
    m.cylinder((0, 0.05, 3.1), 0.7, 3.4, axis="z", radius_end=0.18, region=BODY)
    m.cone((0, 0.0, -3.15), 0.62, 0.9, axis="z", rot=(0, 180, 0), region=BODY)
    m.box((0, 0.55, -1.2), (1.05, 0.35, 1.1), rot=(-18, 0, 0), region=GLASS)         # parbriz
    m.box((0, 0.72, -0.2), (11.0, 0.14, 1.5), region=WING)                         # aripa
    m.box((0, 0.25, 4.5), (3.6, 0.1, 0.9), region=WING)                            # stabilizator orizontal
    m.box((0, 0.95, 4.55), (0.1, 1.5, 1.0), rot=(-15, 0, 0), region=TAIL)          # deriva
    m.cylinder((0, 0.0, -3.62), 0.1, 0.15, axis="z", region=DARK)                  # butucul elicei
    for side in (-1, 1):
        m.box((side * 0.95, -0.55, -0.1), (0.08, 0.9, 0.12), rot=(0, 0, side * 22), region=DARK)
        m.cylinder((side * 1.2, -1.0, -0.1), 0.25, 0.14, axis="x", region=DARK)
    m.box((0, -0.55, -2.5), (0.08, 0.8, 0.1), region=DARK)
    m.cylinder((0, -0.98, -2.5), 0.2, 0.12, axis="x", region=DARK)
    m.save(OUT / "avion.obj", "avion de turism")

    p = Model()  # elicea, separat, ca sa se poata roti
    p.box((0, 0, 0), (0.12, 2.0, 0.04), region=DARK)
    p.save(OUT / "elice.obj", "elice")


def buildings_texture() -> None:
    img = Image.new("RGB", (256, 256), (200, 200, 205))
    d = ImageDraw.Draw(img)
    # stanga-sus: beton cu ferestre (turn); dreapta-sus: geam cabina; jos: tabla ondulata (hangar)
    d.rectangle([0, 0, 127, 127], fill=(205, 205, 200))
    for y in range(10, 120, 22):
        for x in range(10, 120, 20):
            d.rectangle([x, y, x + 10, y + 12], fill=(70, 85, 100))
    d.rectangle([128, 0, 255, 127], fill=(60, 110, 140))
    for x in range(128, 256, 16):
        d.line([x, 0, x, 127], fill=(30, 40, 50), width=3)
    for x in range(0, 256, 6):
        d.rectangle([x, 128, x + 2, 255], fill=(150, 155, 160))
        d.rectangle([x + 3, 128, x + 5, 255], fill=(185, 190, 195))
    d.rectangle([0, 236, 255, 255], fill=(170, 40, 40))
    img.save(OUT / "cladiri.png")


CONCRETE = (0.0, 0.5, 0.5, 1.0)
CAB = (0.5, 0.5, 1.0, 1.0)
METAL = (0.0, 0.0, 1.0, 0.5)


def tower() -> None:
    m = Model()
    m.cylinder((0, 10, 0), 2.2, 20, segments=16, region=CONCRETE)
    m.cylinder((0, 21.5, 0), 4.2, 3.0, segments=12, radius_end=4.8, region=CAB)
    m.cylinder((0, 23.3, 0), 5.0, 0.6, segments=12, region=CONCRETE)
    m.cylinder((0, 25.5, 0), 0.15, 4.0, segments=6, region=METAL)
    m.box((9, 3, 0), (14, 6, 10), region=CONCRETE)  # cladirea de la baza
    m.save(OUT / "turn.obj", "turn de control")


def hangar() -> None:
    m = Model()
    # Acoperis semicilindric de 30 m deschidere, 40 m lungime, plus peretele din spate.
    m.cylinder((0, 0, 0), 15, 40, axis="z", segments=24, caps=False, arc=180, rot=(0, 0, 180), region=METAL)
    m.box((0, 7, 19.8), (30, 14, 0.4), region=METAL)
    m.save(OUT / "hangar.obj", "hangar")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    airplane_texture()
    airplane()
    buildings_texture()
    tower()
    hangar()
