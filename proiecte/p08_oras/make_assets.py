#!/usr/bin/env python3
"""Genereaza datele si modelele proiectului 8 in assets/ (rulati din radacina repository-ului).

  python proiecte/p08_oras/make_assets.py

Datele: cladirile si strazile centrului vechi al Brasovului, din OpenStreetMap, extrase prin Overture
Maps (date/*.geojson, licenta ODbL: "(c) OpenStreetMap contributors, via Overture Maps"):
  python tools/overture_extract.py cladiri 25.581 45.637 25.597 45.648 proiecte/p08_oras/date/brasov_cladiri.geojson
  python tools/overture_extract.py strazi  25.581 45.637 25.597 45.648 proiecte/p08_oras/date/brasov_strazi.geojson
Relieful (1.6 x 1.6 km, centrul in Piata Sfatului):
  python tools/srtm_crop.py N45E025.hgt --center 45.6425 25.589 --size-km 1.6 --pixels 129 --out proiecte/p08_oras/assets/relief.png

Programul C++ nu citeste GeoJSON (ar trebui o biblioteca JSON): scriptul transforma coordonatele in metri
(x spre est, z spre sud, fata de centru) si scrie fisiere text simple:
  cladiri.txt  - o cladire pe linie: nume;inaltime;etaje;clasa;acoperis;x1 z1 x2 z2 ...
  strazi.txt   - o strada pe linie:  clasa;nume;x1 z1 x2 z2 ...
"""

import json
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

HERE = Path(__file__).resolve().parent
OUT = HERE / "assets"
CENTER_LAT, CENTER_LON = 45.6425, 25.589
M_LAT = 111320.0
M_LON = 111320.0 * math.cos(math.radians(CENTER_LAT))


def local(lon: float, lat: float) -> tuple[float, float]:
    return (lon - CENTER_LON) * M_LON, -(lat - CENTER_LAT) * M_LAT


def clean(text) -> str:
    return (text or "").replace(";", ",").replace("\n", " ")


def buildings() -> None:
    data = json.loads((HERE / "date" / "brasov_cladiri.geojson").read_text(encoding="utf-8"))
    lines = []
    for f in data["features"]:
        ring = f["geometry"]["coordinates"][0]  # doar conturul exterior (curtile interioare se ignora)
        pts = [local(lon, lat) for lon, lat in ring[:-1]]
        if len(pts) < 3:
            continue
        p = f["properties"]
        coords = " ".join(f"{x:.2f} {z:.2f}" for x, z in pts)
        h = p.get("height") or 0
        lv = p.get("levels") or 0
        lines.append(f"{clean(p.get('name'))};{h:.1f};{lv};{clean(p.get('class'))};{clean(p.get('roof'))};{coords}")
    (OUT / "cladiri.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"cladiri.txt: {len(lines)} cladiri")


def streets() -> None:
    data = json.loads((HERE / "date" / "brasov_strazi.geojson").read_text(encoding="utf-8"))
    lines = []
    for f in data["features"]:
        if f["geometry"]["type"] != "LineString":
            continue
        p = f["properties"]
        coords = " ".join(f"{x:.2f} {z:.2f}" for x, z in (local(lon, lat) for lon, lat in f["geometry"]["coordinates"]))
        lines.append(f"{clean(p.get('class'))};{clean(p.get('name'))};{coords}")
    (OUT / "strazi.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"strazi.txt: {len(lines)} strazi")


# ---------------------------------------------------------------------------------------------
# Texturi: fatada (o travee de 4 m x un etaj de 3.2 m, se repeta), acoperisul de tigla, pavajul.

def textures() -> None:
    img = Image.new("RGB", (128, 128), (235, 232, 225))  # alb-crem: se coloreaza cu culoarea cladirii
    d = ImageDraw.Draw(img)
    d.rectangle([0, 118, 127, 127], fill=(205, 200, 192))           # brau intre etaje
    d.rectangle([34, 26, 94, 100], fill=(205, 198, 188))            # ancadramentul ferestrei
    d.rectangle([40, 32, 88, 96], fill=(55, 65, 80))                # geamul
    d.line([64, 32, 64, 96], fill=(225, 222, 215), width=3)         # montantul
    d.line([40, 58, 88, 58], fill=(225, 222, 215), width=3)
    img.filter(ImageFilter.GaussianBlur(0.4)).save(OUT / "fatada.png")

    random.seed(2)
    roof = Image.new("RGB", (128, 128), (150, 60, 40))
    d = ImageDraw.Draw(roof)
    for y in range(0, 128, 8):
        for x in range(-8 if (y // 8) % 2 else 0, 128, 16):
            c = random.randint(-18, 18)
            d.rounded_rectangle([x, y, x + 15, y + 9], radius=4, fill=(160 + c, 66 + c // 2, 44 + c // 3), outline=(110, 45, 30))
    roof.save(OUT / "tigla.png")

    pav = Image.new("RGB", (128, 128), (120, 116, 110))
    d = ImageDraw.Draw(pav)
    for y in range(0, 128, 16):
        for x in range(0, 128, 16):
            c = random.randint(-12, 12)
            d.rectangle([x + 1, y + 1, x + 14, y + 14], fill=(128 + c, 124 + c, 118 + c))
    pav.save(OUT / "pavaj.png")


# ---------------------------------------------------------------------------------------------
# Modele: felinar, masina, Biserica Neagra (simplificata, proportiile reale aproximative).

def lamp() -> None:
    m = Model()
    m.cylinder((0, 2.2, 0), 0.08, 4.4, segments=8)
    m.box((0, 4.5, 0.35), (0.08, 0.08, 0.8))
    m.box((0, 4.3, 0.7), (0.35, 0.4, 0.35))  # capul felinarului (lumina sta la y = 4.2, z = 0.7)
    m.save(OUT / "felinar.obj", "felinar")


def car() -> None:
    m = Model()
    # inainte = -Z, 4.2 m lungime; regiunea (0,0,1,1) intreaga, culoarea vine din instanta
    m.box((0, 0.65, 0), (1.75, 0.7, 4.2))
    m.box((0, 1.25, 0.3), (1.6, 0.55, 2.2))
    for x in (-0.8, 0.8):
        for z in (-1.35, 1.35):
            m.cylinder((x, 0.32, z), 0.32, 0.22, axis="x", segments=10)
    m.save(OUT / "masina.obj", "masina")


def black_church() -> None:
    # Atlasul: stanga = zid de piatra cu ferestre gotice, dreapta = tigla (vezi regiunile de mai jos).
    img = Image.new("RGB", (512, 256), (150, 140, 125))
    d = ImageDraw.Draw(img)
    random.seed(5)
    for y in range(0, 256, 8):                                         # asizele de piatra
        for x in range((y // 8) % 2 * 10, 256, 20):
            c = random.randint(-14, 14)
            d.rectangle([x, y, x + 18, y + 6], fill=(146 + c, 136 + c, 120 + c))
    for i in range(6):                                                 # ferestrele gotice
        x = 14 + i * 41
        d.rectangle([x, 70, x + 20, 200], fill=(40, 45, 60))
        d.ellipse([x, 58, x + 20, 86], fill=(40, 45, 60))
        d.line([x + 10, 62, x + 10, 200], fill=(120, 112, 100), width=2)
    for y in range(0, 256, 10):                                        # tigla
        for x in range(256 - (y // 10) % 2 * 8, 512, 16):
            c = random.randint(-15, 15)
            d.rounded_rectangle([x, y, x + 15, y + 11], radius=4, fill=(150 + c, 62 + c // 2, 42), outline=(100, 40, 28))
    img.save(OUT / "biserica_neagra.png")
    wall, roof = (0, 0, 0.5, 1), (0.5, 0, 1, 1)

    m = Model()
    # Sistemul local: nava de-a lungul axei +X (spre est, altarul), turnul la capatul de vest.
    # Dimensiunile urmeaza amprenta din OSM (~82 x 28 m): x in [-41, 41], z in [-14, 14].
    m.box((-3, 10.5, 0), (52, 21, 25), region=wall)                    # nava (hala cu trei nave)
    m.box((28, 9.5, 0), (14, 19, 17), region=wall)                     # corul
    m.cylinder((35, 9.5, 0), 7.5, 19, segments=8, region=wall)         # absida poligonala
    for s in (-1, 1):                                                  # acoperisul in doua ape, ~50 de grade
        m.box((-3, 28.4, s * 6.4), (54, 0.8, 20.4), rot=(s * 50, 0, 0), region=roof)
        m.box((30, 25.5, s * 4.6), (22, 0.8, 14.6), rot=(s * 50, 0, 0), region=roof)
    for i in range(14):                                                # frontonul de vest, in trepte
        w = 25 * (1 - (i + 0.5) / 14)
        m.box((-28.9, 21 + i * 1.1 + 0.55, 0), (0.6, 1.1, w), region=wall)
    m.box((-35, 28, 0), (11, 56, 11), region=wall)                     # turnul de vest
    m.box((-35, 47, 0), (12.6, 1.5, 12.6), region=wall)                # galeria
    m.cone((-35, 56 + 3.5, 0), 4.5, 7, segments=8, region=roof)        # coiful
    m.cylinder((-35, 64, 0), 0.15, 3, region=wall)                     # crucea
    for x in range(-24, 24, 7):                                        # contraforturile
        for s in (-1, 1):
            m.box((x, 7, s * 13.3), (1.6, 14, 1.6), region=wall)
    m.save(OUT / "biserica_neagra.obj", "Biserica Neagra (simplificata)")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    buildings()
    streets()
    textures()
    lamp()
    car()
    black_church()
