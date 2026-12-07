#!/usr/bin/env python3
"""Genereaza datele, modelele si texturile proiectului 10 in assets/ (rulati din radacina repository-ului).

  python proiecte/p10_tren/make_assets.py

Date reale:
  - date/prahova_cf.geojson: caile ferate din zona (OpenStreetMap, prin Overture Maps), extrase cu
      python tools/overture_extract.py cale_ferata 25.50 45.33 25.62 45.52 proiecte/p10_tren/date/prahova_cf.geojson
    De aici scriptul ia linia 300 (Bucuresti - Brasov) intre Sinaia si Predeal -> assets/traseu.txt.
  - assets/relief.png (SRTM) si assets/ortofoto.jpg (Sentinel-2, 22 iulie 2022) au fost decupate cu
      python tools/srtm_crop.py --center 45.4275 25.565 --size-km 14.0625 22.5 --pixels 361 577 ...
      python tools/sentinel_crop.py <TCI.tif> --center 45.4275 25.565 --size-km 14.0625 22.5 --pixels 1153 1845 --gain 1.35 ...
Modele proprii, simple (locomotiva electrica si vagonul sunt generice, cu o livrea inventata).
"""

import json
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

HERE = Path(__file__).resolve().parent
OUT = HERE / "assets"
TL, TR, BL, BR = (0, 0.5, 0.5, 1), (0.5, 0.5, 1, 1), (0, 0, 0.5, 0.5), (0.5, 0, 1, 0.5)

# Centrul decupajului (acelasi ca la relief.png si ortofoto.jpg) si dimensiunile lui.
LAT0, LON0 = 45.4275, 25.565
SIZE_X, SIZE_Z = 14062.5, 22500.0
M_LAT = 111320.0
M_LON = M_LAT * math.cos(math.radians(LAT0))

# Garile (pozitii aproximative ale cladirilor; in aplicatie se lipesc de cea mai apropiata sina).
STATIONS = [("Sinaia", 45.3497, 25.5507), ("Busteni", 45.4152, 25.5372), ("Azuga", 45.4458, 25.5526),
            ("Predeal", 45.5046, 25.5751)]


def local(lon: float, lat: float) -> tuple[float, float]:
    """Grade -> metri in scena: x spre est, z spre sud, originea in centrul decupajului."""
    return (lon - LON0) * M_LON, -(lat - LAT0) * M_LAT


def track() -> None:
    feats = json.loads((HERE / "date" / "prahova_cf.geojson").read_text(encoding="utf-8"))["features"]

    def starting_at(lat, lon):
        for f in feats:
            c = f["geometry"]["coordinates"]
            if abs(c[0][1] - lat) < 1e-5 and abs(c[0][0] - lon) < 1e-5:
                return c
        raise SystemExit(f"nu gasesc segmentul care incepe la {lat}, {lon}")

    # Linia 300 e impartita in segmente; doua dintre ele, legate, merg din gara Predeal spre sud.
    north = starting_at(45.4982749, 25.5735555)   # spre nord, pana in gara Predeal
    south = starting_at(45.4979725, 25.5732186)   # spre sud, pana dupa Sinaia
    pts = [local(lon, lat) for lon, lat in list(reversed(north)) + south]
    pts.reverse()                                  # traseul incepe la sud (Sinaia) si urca spre Predeal

    # Reesantionare la 10 m, apoi medie alunecatoare (sinele din OSM au mici zig-zaguri).
    dist = [0.0]
    for a, b in zip(pts, pts[1:]):
        dist.append(dist[-1] + math.dist(a, b))
    res, j = [], 0
    s = 0.0
    while s < dist[-1]:
        while dist[j + 1] < s:
            j += 1
        t = (s - dist[j]) / max(dist[j + 1] - dist[j], 1e-9)
        res.append((pts[j][0] + (pts[j + 1][0] - pts[j][0]) * t, pts[j][1] + (pts[j + 1][1] - pts[j][1]) * t))
        s += 10.0
    k = 4
    smooth = []
    for i in range(len(res)):
        w = res[max(0, i - k):i + k + 1]
        smooth.append((sum(p[0] for p in w) / len(w), sum(p[1] for p in w) / len(w)))
    margin = 300.0
    smooth = [p for p in smooth if abs(p[0]) < SIZE_X / 2 - margin and abs(p[1]) < SIZE_Z / 2 - margin]
    control = smooth[::4]                          # un punct de control la ~40 m
    with (OUT / "traseu.txt").open("w", encoding="utf-8") as f:
        f.write("# Linia CF 300 intre Sinaia (sud) si Predeal (nord), x z in metri (x spre est, z spre sud).\n")
        f.write("# Date (c) OpenStreetMap contributors, via Overture Maps (ODbL). Generat de make_assets.py.\n")
        for x, z in control:
            f.write(f"{x:.1f} {z:.1f}\n")
    with (OUT / "gari.txt").open("w", encoding="utf-8") as f:
        f.write("# nume x z (pozitia aproximativa a garii; se lipeste de cea mai apropiata sina)\n")
        for name, lat, lon in STATIONS:
            x, z = local(lon, lat)
            f.write(f"{name} {x:.1f} {z:.1f}\n")
    print(f"traseu.txt: {len(control)} puncte, ~{len(smooth) * 10 / 1000:.1f} km")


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


def ground_textures() -> None:
    # Calea de rulare: piatra sparta si traverse de beton la 60 cm; 4.2 m latime (u), 3 m lungime (v).
    img = Image.new("RGB", (128, 96))
    speckle(img, (0, 0, 127, 95), (120, 114, 104), 35, 2500, 1, 1)
    d = ImageDraw.Draw(img)
    for i in range(5):
        y = int(i * 96 / 5) + 4
        d.rectangle([16, y, 111, y + 7], fill=(160, 158, 150))
        d.rectangle([16, y + 6, 111, y + 7], fill=(110, 108, 102))
    img.filter(ImageFilter.GaussianBlur(0.4)).save(OUT / "traverse.png")


def train() -> None:
    # Vagonul de calatori (26.4 m): atlas 512 x 512.
    #   TL: peretele lateral (u = lungimea, v = inaltimea), TR: capatul cu usa de intercomunicatie,
    #   BL: acoperisul, BR: boghiurile si podeaua.
    img = Image.new("RGB", (512, 512), (200, 200, 200))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 255, 255], fill=(232, 228, 214))
    d.rectangle([0, 170, 255, 255], fill=(30, 70, 130))                   # partea de jos, albastra
    d.rectangle([0, 160, 255, 166], fill=(210, 160, 40))                  # dunga galbena
    for i in range(10):                                                    # ferestrele
        x = 34 + i * 19
        d.rectangle([x, 70, x + 15, 140], fill=(40, 52, 66))
        d.rectangle([x, 70, x + 15, 74], fill=(90, 100, 110))
    for x in (6, 230):                                                     # usile
        d.rectangle([x, 60, x + 19, 250], fill=(180, 176, 166))
        d.rectangle([x + 4, 70, x + 15, 120], fill=(40, 52, 66))
    d.rectangle([256, 0, 511, 255], fill=(60, 60, 64))
    d.rectangle([340, 40, 427, 250], fill=(30, 30, 32))
    speckle(img, (0, 256, 255, 511), (150, 152, 156), 10, 2000, 3)
    speckle(img, (256, 256, 511, 511), (45, 42, 40), 10, 2000, 4)
    img.save(OUT / "vagon.png")

    m = Model()  # inainte = -Z, y = 0 pe sina
    L = 26.4
    m.box((0, 2.55, 0), (2.85, 2.9, L - 0.4), region=TL)                  # caroseria
    for s in (-1, 1):
        m.box((0, 2.55, s * (L / 2 - 0.15)), (2.8, 2.9, 0.3), region=TR)  # capetele
        m.box((s * 1.18, 4.05, 0), (0.6, 0.14, L - 0.4), rot=(0, 0, -s * 14), region=BL)  # marginile acoperisului
        m.box((0, 1.2, s * 9.5), (2.3, 0.6, 3.2), region=BR)               # boghiurile
        for w in (-1.25, 1.25):
            m.cylinder((0, 0.46, s * 9.5 + w), 0.46, 1.5, axis="x", segments=12, region=BR)
    m.box((0, 4.12, 0), (1.9, 0.22, L - 0.4), region=BL)                  # acoperisul
    m.box((0, 1.05, 0), (2.6, 0.2, L - 1.0), region=BR)                    # sasiul
    m.save(OUT / "vagon.obj", "vagon de calatori")

    # Locomotiva electrica (19.8 m, doua cabine). TL: lateral, TR: fata cu parbrizul, BL: acoperis, BR: boghiuri.
    img = Image.new("RGB", (512, 512), (200, 200, 200))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 255, 255], fill=(170, 30, 36))
    d.rectangle([0, 200, 255, 255], fill=(50, 50, 54))
    d.rectangle([0, 186, 255, 194], fill=(235, 235, 230))
    for x in (8, 224):                                                     # geamurile cabinelor
        d.rectangle([x, 50, x + 22, 110], fill=(40, 52, 66))
    for i in range(8):                                                     # grilele de ventilatie
        x = 60 + i * 18
        for y in range(60, 150, 8):
            d.line([x, y, x + 12, y], fill=(120, 24, 28), width=3)
    d.rectangle([256, 0, 511, 255], fill=(170, 30, 36))
    d.rectangle([272, 30, 495, 120], fill=(40, 52, 66))                   # parbrizul
    d.line([383, 30, 383, 120], fill=(170, 30, 36), width=6)
    d.rectangle([256, 150, 511, 175], fill=(235, 205, 40))                # dunga de avertizare
    for x in (285, 470):                                                   # farurile
        d.ellipse([x - 12, 195, x + 12, 219], fill=(250, 250, 230))
    speckle(img, (0, 256, 255, 511), (120, 122, 126), 10, 2000, 5)
    speckle(img, (256, 256, 511, 511), (40, 38, 36), 10, 2000, 6)
    img.save(OUT / "locomotiva.png")

    m = Model()
    L = 19.8
    m.box((0, 2.6, 0), (3.0, 3.0, L - 0.5), region=TL)
    for s in (-1, 1):
        m.box((0, 2.6, s * (L / 2 - 0.2)), (3.0, 3.0, 0.4), region=TR)
        m.box((0, 1.2, s * 6.2), (2.6, 0.7, 4.2), region=BR)
        for w in (-1.6, 0.0, 1.6):
            m.cylinder((0, 0.6, s * 6.2 + w), 0.6, 1.5, axis="x", segments=12, region=BR)
        # pantograful (romb), coborat pe cel din fata, ridicat pe cel din spate in aplicatie
        m.box((0, 4.3, s * 4.5), (2.0, 0.25, 1.2), region=BR)
    m.box((0, 4.15, 0), (2.7, 0.3, L - 1.0), region=BL)
    m.box((0, 0.9, 0), (2.9, 0.3, L - 0.8), region=BR)
    m.save(OUT / "locomotiva.obj", "locomotiva electrica generica")

    # Pantograful separat (se ridica pana la fir): bratul de jos si cel de sus + patina.
    m = Model()
    m.box((0, 0.55, 0.45), (0.12, 0.12, 1.3), rot=(-45, 0, 0), region=BR)
    m.box((0, 1.45, 0.45), (0.12, 0.12, 1.3), rot=(45, 0, 0), region=BR)
    m.box((0, 1.9, 0.0), (1.9, 0.08, 0.3), region=BR)
    m.save(OUT / "pantograf.obj", "pantograf")


def scenery() -> None:
    # Atlas: TL zidul garii (tencuiala cu ferestre), TR tigla, BL betonul (portal, peron), BR otelul (stalpi).
    img = Image.new("RGB", (512, 512))
    speckle(img, (0, 0, 255, 255), (222, 206, 170), 10, 3000, 7)
    d = ImageDraw.Draw(img)
    for i in range(6):
        x = 14 + i * 41
        d.rectangle([x, 70, x + 22, 150], fill=(70, 56, 44))
        d.rectangle([x + 2, 72, x + 20, 148], fill=(60, 80, 96))
        d.line([x + 11, 72, x + 11, 148], fill=(230, 224, 210), width=2)
        d.rectangle([x - 2, 150, x + 24, 156], fill=(240, 236, 226))
    d.rectangle([110, 160, 146, 255], fill=(90, 60, 40))                   # usa
    d.rectangle([0, 230, 255, 255], fill=(150, 140, 120))                  # soclul
    speckle(img, (256, 0, 511, 255), (130, 56, 40), 12, 2000, 8)
    for y in range(0, 256, 12):
        d.line([256, y, 511, y], fill=(96, 40, 30), width=2)
    speckle(img, (0, 256, 255, 511), (150, 148, 142), 14, 3000, 9)
    for y in range(256, 512, 32):
        d.line([0, y, 255, y], fill=(125, 123, 118))
    speckle(img, (256, 256, 511, 511), (110, 116, 112), 8, 1500, 10)
    img.save(OUT / "decor.png")
    wall, roof, concrete, steel = TL, TR, BL, BR

    m = Model()  # cladirea garii: 30 x 10 m, cu fata (peronul) spre -X
    m.box((0, 4.0, 0), (10.0, 8.0, 30.0), region=wall)
    for s in (-1, 1):
        m.box((s * 2.9, 9.4, 0), (6.6, 0.35, 31.0), rot=(0, 0, -s * 32), region=roof)
    m.box((0, 9.0, 0), (0.4, 2.6, 30.0), region=wall)                      # frontonul (simplificat)
    m.box((-6.5, 3.6, 0), (3.0, 0.25, 26.0), rot=(0, 0, 8), region=roof)   # copertina peronului
    for z in range(-12, 13, 6):
        m.box((-7.6, 1.8, z), (0.18, 3.6, 0.18), region=steel)
    m.save(OUT / "gara.obj", "cladirea garii")

    m = Model()  # stalpul catenarei: 8 m, consola spre -X (spre axul caii)
    m.box((0, 4.0, 0), (0.35, 8.0, 0.25), region=steel)
    m.box((-1.6, 6.9, 0), (3.4, 0.12, 0.12), region=steel)
    m.box((-1.6, 7.5, 0), (3.4, 0.10, 0.10), rot=(0, 0, -10), region=steel)
    m.box((-3.2, 6.5, 0), (0.08, 0.8, 0.08), region=steel)
    m.save(OUT / "stalp.obj", "stalp de catenara")

    m = Model()  # portalul tunelului: 18 x 14 m, deschiderea de 7.2 x 9.5 m centrata pe x = 0
    m.box((-6.3, 7.0, 0), (5.4, 14.0, 1.6), region=concrete)
    m.box((6.3, 7.0, 0), (5.4, 14.0, 1.6), region=concrete)
    m.box((0, 11.75, 0), (7.2, 4.5, 1.6), region=concrete)
    m.box((0, 14.3, 0.3), (19.0, 0.6, 2.4), region=concrete)
    m.save(OUT / "portal.obj", "portal de tunel")

    # Bradul (~14 m): atlas 64 x 64 (ace sus, scoarta jos).
    img = Image.new("RGB", (64, 64))
    speckle(img, (0, 0, 63, 31), (36, 70, 44), 18, 900, 11)
    speckle(img, (0, 32, 63, 63), (84, 60, 42), 12, 500, 12)
    img.save(OUT / "brad.png")
    m = Model()
    m.cylinder((0, 1.5, 0), 0.25, 3.0, segments=6, radius_end=0.18, region=(0, 0, 1, 0.5))
    for y, r, h in ((5.5, 2.6, 6.0), (8.3, 2.0, 5.5), (11.2, 1.3, 5.0)):
        m.cone((0, y, 0), r, h, segments=8, region=(0, 0.5, 1, 1))
    m.save(OUT / "brad.obj", "brad")


def boards() -> None:
    # Panourile cu numele garilor (albastre, litere albe), cate un PNG: panou_<nume>.png.
    for name, _, _ in STATIONS:
        img = Image.new("RGB", (512, 96), (20, 60, 140))
        d = ImageDraw.Draw(img)
        d.rectangle([4, 4, 507, 91], outline=(240, 240, 240), width=4)
        label = {"Busteni": "BUȘTENI"}.get(name, name.upper())
        try:  # DejaVu are literele romanesti; fontul implicit din Pillow nu are "Ș"
            font = ImageFont.truetype("DejaVuSans-Bold.ttf", 56)
        except OSError:
            font = ImageFont.load_default(56)
            label = label.replace("Ș", "S")
        w = d.textlength(label, font=font)
        d.text(((512 - w) / 2, 14), label, fill=(250, 250, 250), font=font)
        img.save(OUT / f"panou_{name.lower()}.png")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    track()
    ground_textures()
    train()
    scenery()
    boards()
