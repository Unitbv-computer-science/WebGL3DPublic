#!/usr/bin/env python3
"""Genereaza datele, modelele si texturile proiectului 13 in assets/ (rulati din radacina repository-ului).

  python proiecte/p13_bran_fundata/make_assets.py

Date reale:
  - date/dn73.geojson: drumurile principale din zona (OpenStreetMap, prin Overture Maps), extrase cu
      python tools/overture_extract.py strazi 25.13 45.37 25.41 45.55 drumuri.geojson
    si pastrate doar cele cu class = trunk sau primary (DN73 Pitesti - Brasov). Scriptul leaga segmentele de la
    Rucar la Bran -> assets/traseu.txt.
  - assets/relief.png (SRTM) si assets/ortofoto.jpg (Sentinel-2, 22 iulie 2022) au fost decupate cu
      python tools/srtm_crop.py N45E025.hgt --center 45.4625 25.275 --size-km 20 17.5 --pixels 513 449 ...
      python tools/sentinel_crop.py <TCI.tif> --center 45.4625 25.275 --size-km 20 17.5 --pixels 2049 1793 --gain 1.35 ...
Modele proprii, simplificate: castelul Bran (forma generala, nu o reconstructie), masina, casele, arborii.
"""

import heapq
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
LAT0, LON0 = 45.4625, 25.275
SIZE_X, SIZE_Z = 20000.0, 17500.0
M_LAT = 111320.0
M_LON = M_LAT * math.cos(math.radians(LAT0))

START = (45.3885, 25.1707)   # Rucar, pe DN73 (la ~500 m de marginea de sud a decupajului)
END = (45.5190, 25.3707)     # Bran, dupa castel
CASTLE = (45.51495, 25.36720)
# Localitatile de pe traseu (centrul aproximativ, pe drum): panourile de intrare.
PLACES = [("Rucăr", 45.3960, 25.1717), ("Podu Dâmboviței", 45.4058, 25.2130), ("Fundata", 45.4405, 25.2745),
          ("Fundățica", 45.4600, 25.2885), ("Moieciu de Jos", 45.4985, 25.3290), ("Bran", 45.5110, 25.3560)]


def local(lon: float, lat: float) -> tuple[float, float]:
    """Grade -> metri in scena: x spre est, z spre sud, originea in centrul decupajului."""
    return (lon - LON0) * M_LON, -(lat - LAT0) * M_LAT


def road() -> list[tuple[float, float]]:
    feats = json.loads((HERE / "date" / "dn73.geojson").read_text(encoding="utf-8"))["features"]
    key = lambda c: (round(c[0], 7), round(c[1], 7))  # noqa: E731
    graph: dict = {}
    for f in feats:
        c = f["geometry"]["coordinates"]
        a, b = key(c[0]), key(c[-1])
        length = sum(math.dist(local(*c[i]), local(*c[i + 1])) for i in range(len(c) - 1))
        graph.setdefault(a, []).append((b, length, c))
        graph.setdefault(b, []).append((a, length, c[::-1]))

    def nearest(lat, lon):
        p = local(lon, lat)
        return min(graph, key=lambda k: math.dist(local(*k), p))

    # Dijkstra pe lungimea segmentelor (in Bran sunt cateva bucle: le ocolim pe cea mai scurta cale).
    s, e = nearest(*START), nearest(*END)
    dist, prev, heap = {s: 0.0}, {}, [(0.0, s)]
    while heap:
        d, u = heapq.heappop(heap)
        if u == e:
            break
        if d > dist.get(u, 1e18):
            continue
        for v, w, coords in graph[u]:
            if d + w < dist.get(v, 1e18):
                dist[v] = d + w
                prev[v] = (u, coords)
                heapq.heappush(heap, (d + w, v))
    chain, u = [], e
    while u != s:
        u, coords = prev[u]
        chain.append(coords)
    pts = []
    for coords in reversed(chain):
        for c in coords:
            q = local(*c)
            if not pts or math.dist(pts[-1], q) > 0.5:
                pts.append(q)
    # Segmentele din OSM se suprapun pe alocuri (benzi separate, intersectii): drumul gasit face mici
    # "dus-intors". Le taiem: daca drumul revine la mai putin de 15 m de un punct dupa un ocol de peste 60 m.
    i = 0
    while i < len(pts):
        arc, cut = 0.0, None
        for j in range(i + 1, min(len(pts), i + 400)):
            arc += math.dist(pts[j - 1], pts[j])
            if arc > 60.0 and math.dist(pts[i], pts[j]) < 15.0 and arc > 4.0 * math.dist(pts[i], pts[j]):
                cut = j
        if cut is not None:
            del pts[i + 1:cut]
        i += 1
    # reesantionare la 10 m (de-a lungul poliliniei)
    out, carry = [pts[0]], 0.0
    for a, b in zip(pts, pts[1:]):
        seg = math.dist(a, b)
        t = 10.0 - carry
        while t <= seg:
            out.append((a[0] + (b[0] - a[0]) * t / seg, a[1] + (b[1] - a[1]) * t / seg))
            t += 10.0
        carry = seg - (t - 10.0)
    if math.dist(out[-1], pts[-1]) > 2.0:
        out.append(pts[-1])
    total = sum(math.dist(a, b) for a, b in zip(out, out[1:]))
    with open(OUT / "traseu.txt", "w", encoding="utf-8") as f:
        f.write(f"# DN73 Rucar - Bran, x z in metri (x spre est, z spre sud), la ~10 m; {total / 1000:.1f} km\n")
        for x, z in out:
            f.write(f"{x:.1f} {z:.1f}\n")
    print(f"traseu: {len(out)} puncte, {total / 1000:.1f} km")
    return out


def places() -> None:
    with open(OUT / "localitati.txt", "w", encoding="utf-8") as f:
        f.write("# nume|x|z  (panoul de intrare se pune pe drum, langa acest punct)\n")
        for name, lat, lon in PLACES:
            x, z = local(lon, lat)
            f.write(f"{name}|{x:.1f}|{z:.1f}\n")
        x, z = local(CASTLE[1], CASTLE[0])
        f.write(f"#castel|{x:.1f}|{z:.1f}\n")
    for name, _, _ in PLACES:
        img = Image.new("RGB", (512, 128), (250, 250, 250))
        d = ImageDraw.Draw(img)
        d.rectangle([6, 6, 505, 121], outline=(20, 20, 20), width=6)
        label = name.upper()
        try:  # DejaVu are literele romanesti; fontul implicit din Pillow nu are diacritice
            font = ImageFont.truetype("DejaVuSans-Bold.ttf", 54 if len(label) < 12 else 40)
        except OSError:
            font = ImageFont.load_default(48)
            label = label.translate(str.maketrans("ĂÂÎȘȚ", "AAIST"))
        w = d.textlength(label, font=font)
        bb = d.textbbox((0, 0), label, font=font)
        d.text(((512 - w) / 2, (128 - (bb[3] - bb[1])) / 2 - bb[1]), label, fill=(20, 20, 20), font=font)
        key = name.lower().translate(str.maketrans("ăâîșț ", "aaist_"))
        img.save(OUT / f"panou_{key}.png")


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


def textures() -> None:
    # Asfaltul: 7 m latime (u), 12 m lungime (v); marcaj continuu pe margini, intrerupt la mijloc.
    img = Image.new("RGB", (128, 256))
    speckle(img, (0, 0, 127, 255), (78, 78, 80), 14, 6000, 1)
    d = ImageDraw.Draw(img)
    for x in (6, 119):
        d.rectangle([x, 0, x + 2, 255], fill=(225, 225, 220))
    d.rectangle([63, 0, 65, 127], fill=(225, 225, 220))
    img.filter(ImageFilter.GaussianBlur(0.5)).save(OUT / "asfalt.png")


def gable(m: Model, center, width, length, region, axis="z") -> None:
    """Acoperis in doua ape: o prisma triunghiulara cu baza 'width' (panta ~60 de grade, ca la munte)."""
    r = width / math.sqrt(3.0)
    cx, cy, cz = center
    if axis == "z":
        m.cylinder((cx, cy + r / 2, cz), r, length, axis="z", segments=3, rot=(0, 0, 90), region=region)
    else:
        m.cylinder((cx, cy + r / 2, cz), r, length, axis="z", segments=3, rot=(0, 90, 90), region=region)


def castle() -> None:
    # Atlas: TL zidul alb cu ferestre, TR tigla, BL stanca, BR lemnul galeriilor.
    img = Image.new("RGB", (512, 512))
    speckle(img, (0, 0, 255, 255), (232, 226, 212), 8, 4000, 2)
    d = ImageDraw.Draw(img)
    for row in range(4):
        for col in range(5):
            x, y = 18 + col * 48, 22 + row * 60
            if (row + col) % 3 == 1:
                continue
            d.rectangle([x, y, x + 14, y + 22], fill=(48, 44, 40))
            d.rectangle([x - 2, y - 2, x + 16, y], fill=(200, 196, 186))
    speckle(img, (256, 0, 511, 255), (128, 52, 36), 14, 3000, 3)
    for y in range(0, 256, 10):
        d.line([256, y, 511, y], fill=(96, 36, 26), width=2)
    speckle(img, (0, 256, 255, 511), (126, 120, 108), 30, 6000, 4, 2)
    speckle(img, (256, 256, 511, 511), (96, 64, 40), 10, 1500, 5)
    for x in range(256, 512, 16):
        d.line([x, 256, x, 511], fill=(70, 46, 28), width=3)
    img.save(OUT / "castel.png")
    wall, roof, rock, wood = TL, TR, BL, BR

    m = Model()  # originea: centrul stancii, la nivelul terenului; nordul = -Z
    m.ellipsoid((0, 2, 0), (30, 20, 26), slices=18, stacks=10, region=rock)
    m.ellipsoid((14, 6, 6), (14, 14, 12), slices=14, stacks=8, region=rock)
    # corpurile de cladire in jurul curtii (zidurile pornesc din stanca)
    m.box((-9, 18, 0), (11, 16, 28), region=wall)          # aripa de vest
    m.box((8, 17, 2), (9, 14, 22), region=wall)            # aripa de est
    m.box((0, 16, 11), (12, 12, 6), region=wall)           # latura de sud
    m.box((-2, 21, -13), (10, 22, 10), region=wall)        # turnul patrat de nord
    m.cylinder((10, 20, 12), 5.5, 24, segments=16, region=wall)   # turnul rotund de sud-est
    m.cylinder((-13, 19, 13), 3.2, 18, segments=12, region=wall)  # turnul mic de sud-vest
    m.box((-14.8, 21, -2), (1.2, 4, 14), region=wood)      # galeria de lemn de pe zidul de vest
    # acoperisurile
    gable(m, (-9, 26, 0), 12, 29, roof)
    gable(m, (8, 24, 2), 10, 23, roof)
    gable(m, (0, 22, 11), 7, 13, roof, axis="x")
    m.cone((-2, 36, -13), 7.6, 8, segments=4, rot=(0, 45, 0), region=roof)
    m.cone((10, 36.5, 12), 6.3, 9, segments=16, region=roof)
    m.cone((-13, 31, 13), 3.8, 6, segments=12, region=roof)
    m.save(OUT / "castel.obj", "castelul Bran (forma generala)")


def car() -> None:
    # Atlas: TL caroseria (rosie, cu liniile usilor), TR geamurile, BL farurile si grila, BR anvelopa.
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 127, 127], fill=(170, 28, 30))
    for x in (50, 88):
        d.line([x, 10, x, 118], fill=(110, 18, 20), width=2)
    d.rectangle([0, 110, 127, 127], fill=(40, 40, 42))
    d.rectangle([128, 0, 255, 127], fill=(34, 44, 56))
    d.rectangle([128, 0, 255, 8], fill=(170, 28, 30))
    d.rectangle([0, 128, 127, 255], fill=(170, 28, 30))
    d.rectangle([30, 180, 98, 210], fill=(30, 30, 32))
    for x in (6, 104):
        d.rectangle([x, 160, x + 18, 176], fill=(250, 248, 230))
    speckle(img, (128, 128, 255, 255), (28, 28, 30), 6, 600, 6)
    d.ellipse([160, 160, 224, 224], fill=(150, 150, 155))
    img.save(OUT / "masina.png")
    body, glass, front, tire = TL, TR, BL, BR

    m = Model()  # inainte = -Z, roata din fata la z = -1.3, cea din spate la z = +1.3; y = 0 pe sosea
    m.box((0, 0.62, 0), (1.76, 0.62, 4.1), region=body)
    m.box((0, 0.62, -2.06), (1.7, 0.5, 0.04), region=front)
    m.box((0, 0.62, 2.06), (1.7, 0.5, 0.04), region=front)
    m.box((0, 1.2, 0.25), (1.6, 0.56, 2.3), region=glass)
    m.box((0, 1.5, 0.25), (1.5, 0.06, 2.1), region=body)
    m.save(OUT / "masina.obj", "masina")
    m = Model()
    m.cylinder((0, 0, 0), 0.33, 0.22, axis="x", segments=14, region=tire)
    m.save(OUT / "roata.obj", "roata")


def village() -> None:
    # Casa de munte: parter de zidarie alba, etaj de lemn, acoperis abrupt. Atlas: TL zid, TR acoperis,
    # BL lemn cu ferestre, BR soclu de piatra.
    img = Image.new("RGB", (256, 256))
    speckle(img, (0, 0, 127, 127), (236, 232, 222), 6, 1500, 7)
    d = ImageDraw.Draw(img)
    for x in (20, 80):
        d.rectangle([x, 40, x + 24, 80], fill=(60, 54, 48))
    speckle(img, (128, 0, 255, 127), (88, 48, 34), 10, 1500, 8)
    for y in range(0, 128, 8):
        d.line([128, y, 255, y], fill=(66, 36, 26))
    speckle(img, (0, 128, 127, 255), (122, 84, 52), 10, 1500, 9)
    for x in range(0, 128, 10):
        d.line([x, 128, x, 255], fill=(92, 62, 38), width=2)
    for x in (24, 84):
        d.rectangle([x, 160, x + 20, 200], fill=(50, 56, 64))
    speckle(img, (128, 128, 255, 255), (130, 128, 120), 25, 2500, 10, 2)
    img.save(OUT / "casa.png")
    wall, roof, wood, stone = TL, TR, BL, BR
    m = Model()  # fata spre +Z (spre drum), 8 x 10 m
    m.box((0, 0.4, 0), (8.4, 0.8, 10.4), region=stone)
    m.box((0, 2.1, 0), (8, 2.6, 10), region=wall)
    m.box((0, 4.6, 0), (8, 2.4, 10), region=wood)
    gable(m, (0, 5.8, 0), 9.6, 11.4, roof)
    m.save(OUT / "casa.obj", "casa de munte")

    # Arborii: bradul (~16 m) si fagul (~14 m). Atlas 64 x 64: frunzis sus, scoarta jos.
    img = Image.new("RGB", (64, 64))
    speckle(img, (0, 0, 63, 31), (36, 70, 44), 18, 900, 11)
    speckle(img, (0, 32, 63, 63), (84, 60, 42), 12, 500, 12)
    img.save(OUT / "brad.png")
    m = Model()
    m.cylinder((0, 1.5, 0), 0.3, 3.0, segments=6, radius_end=0.2, region=(0, 0, 1, 0.5))
    for y, r, h in ((6.0, 3.0, 7.0), (9.4, 2.3, 6.0), (12.8, 1.5, 5.5)):
        m.cone((0, y, 0), r, h, segments=8, region=(0, 0.5, 1, 1))
    m.save(OUT / "brad.obj", "brad")
    img = Image.new("RGB", (64, 64))
    speckle(img, (0, 0, 63, 31), (70, 104, 46), 22, 900, 13)
    speckle(img, (0, 32, 63, 63), (120, 116, 106), 10, 500, 14)
    img.save(OUT / "fag.png")
    m = Model()
    m.cylinder((0, 2.5, 0), 0.3, 5.0, segments=6, radius_end=0.22, region=(0, 0, 1, 0.5))
    m.ellipsoid((0, 8.5, 0), (4.2, 5.0, 4.2), slices=10, stacks=6, region=(0, 0.5, 1, 1))
    m.ellipsoid((1.2, 10.5, 0.8), (2.8, 3.0, 2.8), slices=8, stacks=5, region=(0, 0.5, 1, 1))
    m.save(OUT / "fag.obj", "fag")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    road()
    places()
    textures()
    castle()
    car()
    village()
