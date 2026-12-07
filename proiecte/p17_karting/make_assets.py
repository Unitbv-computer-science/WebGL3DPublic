#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 17 in assets/ (rulati din radacina repository-ului).

  python proiecte/p17_karting/make_assets.py

Modele proprii, low-poly (originea la sol; fata kartului spre -Z):
  kart.obj (sasiul, caroseria, scaunul, bara din spate; fara roti), roata.obj (axa pe X, raza 0.14 m),
  volan.obj (axa pe Z, in planul XY), pilot.obj (corpul si casca), cauciucuri.obj (stiva de 3 anvelope, parapet),
  tribuna.obj, portal.obj (portalul de start cu cele 5 lumini), lumina.obj (o lumina de start),
  biserica.obj (biserica fortificata de la Prejmer: zidul circular cu galerie si biserica-sala cu turn), copac.obj
Texturi: kart.png (atlasul 4 x 4), asfalt.png, bordura.png (rosu-alb), iarba.png, start.png (tabla de sah),
relief.png (SRTM, 40 x 40 km in jurul Prejmerului, cu muntii din sud; generat cu tools/srtm_crop.py, vezi mai jos).
Relieful: python tools/srtm_crop.py N45E025.hgt.gz --center 45.705 25.745 --size-km 40 --pixels 513 --out proiecte/p17_karting/assets/relief.png
Sunetele se genereaza cu: python tools/sound_kit.py p17_karting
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


def cell(i: int, j: int):
    e = 0.01
    return (i / 4 + e, j / 4 + e, (i + 1) / 4 - e, (j + 1) / 4 - e)


BODY, BLACK, METAL, TIRE = cell(0, 3), cell(1, 3), cell(2, 3), cell(3, 3)
SEAT, NUMBER, HELMET, SKIN = cell(0, 2), cell(1, 2), cell(2, 2), cell(3, 2)
PLASTER, ROOF, WOOD, STONE = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
LEAF, BARK, LAMP, GLASS = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)


def noise_fill(d, box, base, amount, rng, step=2):
    x0, y0, x1, y1 = box
    for y in range(y0, y1, step):
        for x in range(x0, x1, step):
            c = rng.randint(-amount, amount)
            d.rectangle([x, y, x + step - 1, y + step - 1], fill=tuple(max(0, min(255, v + c)) for v in base))


def textures() -> None:
    rng = random.Random(17)
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)

    def box(i, j):
        return (i * 64, (3 - j) * 64, i * 64 + 64, (3 - j) * 64 + 64)

    d.rectangle(box(0, 3), fill=(235, 235, 235))       # caroseria: alba, colorata de material
    x0, y0, x1, y1 = box(0, 3)
    d.rectangle([x0, y0 + 26, x1, y0 + 38], fill=(40, 40, 40))  # dunga
    noise_fill(d, box(1, 3), (28, 28, 30), 4, rng)      # plastic negru
    noise_fill(d, box(2, 3), (170, 172, 178), 8, rng)   # metal
    x0, y0, x1, y1 = box(3, 3)                          # anvelopa: profil
    d.rectangle(box(3, 3), fill=(22, 22, 22))
    for x in range(x0, x1, 8):
        d.rectangle([x, y0, x + 3, y1], fill=(40, 40, 40))
    noise_fill(d, box(0, 2), (40, 40, 60), 6, rng)      # scaunul
    x0, y0, x1, y1 = box(1, 2)                          # placa cu numarul
    d.rectangle(box(1, 2), fill=(250, 220, 40))
    d.text((x0 + 22, y0 + 26), "17", fill=(0, 0, 0))
    d.rectangle(box(2, 2), fill=(240, 240, 240))        # casca (alba, colorata de material)
    x0, y0, x1, y1 = box(2, 2)
    d.rectangle([x0, y0 + 20, x1, y0 + 34], fill=(30, 30, 40))  # vizorul
    d.rectangle(box(3, 2), fill=(222, 180, 150))
    noise_fill(d, box(0, 1), (232, 226, 210), 8, rng, 4)  # tencuiala
    x0, y0, x1, y1 = box(1, 1)                            # tigla rosie
    for y in range(y0, y1, 8):
        d.rectangle([x0, y, x1, y + 7], fill=(160, 66, 44))
        for x in range(x0 + (y // 8 % 2) * 5, x1, 10):
            d.line([x, y, x, y + 7], fill=(120, 48, 30))
    noise_fill(d, box(2, 1), (130, 96, 60), 8, rng)
    noise_fill(d, box(3, 1), (150, 146, 138), 12, rng, 4)
    noise_fill(d, box(0, 0), (70, 120, 50), 14, rng, 4)
    noise_fill(d, box(1, 0), (90, 66, 44), 8, rng)
    d.rectangle(box(2, 0), fill=(255, 255, 255))
    d.rectangle(box(3, 0), fill=(60, 80, 100))
    img.save(OUT / "kart.png")

    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    noise_fill(d, (0, 0, 256, 256), (78, 78, 82), 16, rng, 1)
    for k in range(300):  # pietrisul din asfalt
        x, y = rng.randint(0, 255), rng.randint(0, 255)
        d.point((x, y), fill=(120, 120, 124))
    img.filter(ImageFilter.GaussianBlur(0.5)).save(OUT / "asfalt.png")
    img = Image.new("RGB", (64, 128))
    d = ImageDraw.Draw(img)
    for y in range(0, 128, 32):
        d.rectangle([0, y, 64, y + 15], fill=(210, 30, 30))
        d.rectangle([0, y + 16, 64, y + 31], fill=(245, 245, 245))
    img.save(OUT / "bordura.png")
    img = Image.new("RGB", (256, 256))
    noise_fill(ImageDraw.Draw(img), (0, 0, 256, 256), (200, 200, 200), 26, rng, 1)  # gri: culoarea din material
    img.filter(ImageFilter.GaussianBlur(0.8)).save(OUT / "iarba.png")
    img = Image.new("RGB", (64, 64))
    d = ImageDraw.Draw(img)
    for y in range(0, 64, 16):
        for x in range(0, 64, 16):
            if (x // 16 + y // 16) % 2 == 0:
                d.rectangle([x, y, x + 15, y + 15], fill=(255, 255, 255))
    img.save(OUT / "start.png")


def models() -> None:
    m = Model()  # kartul: ~1.8 x 1.3 m
    for x in (-0.22, 0.22):  # tevile sasiului
        m.cylinder((x, 0.12, 0), 0.025, 1.7, axis="z", segments=8, region=METAL)
    m.cylinder((0, 0.12, -0.62), 0.025, 0.95, axis="x", segments=8, region=METAL)  # axa fata
    m.cylinder((0, 0.14, 0.55), 0.03, 1.15, axis="x", segments=8, region=METAL)    # axa spate
    m.box((0, 0.18, -0.78), (0.95, 0.16, 0.3), region=BODY)       # spoilerul fata
    m.box((0, 0.3, -0.45), (0.45, 0.2, 0.5), rot=(-15, 0, 0), region=BODY)  # carenajul fata
    m.box((0, 0.36, -0.6), (0.32, 0.22, 0.04), rot=(-20, 0, 0), region=NUMBER)
    for s in (-1, 1):
        m.box((s * 0.52, 0.2, 0.05), (0.14, 0.16, 0.8), region=BODY)  # pontoanele laterale
    m.box((0, 0.22, 0.12), (0.42, 0.12, 0.5), region=SEAT)        # scaunul
    m.box((0, 0.42, 0.36), (0.42, 0.42, 0.08), rot=(-12, 0, 0), region=SEAT)
    m.box((0, 0.28, 0.48), (0.4, 0.22, 0.22), region=METAL)        # motorul
    m.cylinder((0.25, 0.32, 0.5), 0.05, 0.3, axis="z", segments=8, region=BLACK)  # esapamentul
    m.box((0, 0.2, 0.82), (1.2, 0.12, 0.14), region=BLACK)         # bara din spate
    m.cylinder((0, 0.45, -0.455), 0.015, 0.39, axis="z", segments=6, rot=(-50, 0, 0), region=METAL)  # coloana volanului
    m.box((0, 0.42, -0.6), (0.36, 0.1, 0.08), rot=(-30, 0, 0), region=BLACK)  # bordul (afisajul e desenat de aplicatie)
    m.save(OUT / "kart.obj", "kart")
    m = Model()
    m.cylinder((0, 0, 0), 0.14, 0.18, axis="x", segments=16, region=TIRE)
    m.cylinder((0, 0, 0), 0.08, 0.19, axis="x", segments=12, region=METAL)
    m.save(OUT / "roata.obj", "roata")
    m = Model()  # volanul: inel din 16 segmente + spite, in planul XY (axa Z)
    R = 0.15
    for k in range(16):
        a = k / 16 * 2 * math.pi
        m.box((math.cos(a) * R, math.sin(a) * R, 0), (0.025, 0.065, 0.025), rot=(0, 0, math.degrees(a)), region=BLACK)
    m.box((0, 0, 0), (0.28, 0.03, 0.02), region=METAL)
    m.box((0, -0.07, 0), (0.03, 0.14, 0.02), region=METAL)
    m.box((0, 0.11, 0.005), (0.04, 0.03, 0.03), region=LAMP)  # semnul de sus (arata rotirea)
    m.save(OUT / "volan.obj", "volan")
    m = Model()  # pilotul (asezat)
    m.box((0, 0.5, 0.25), (0.4, 0.5, 0.25), rot=(-15, 0, 0), region=BODY)
    m.ellipsoid((0, 0.9, 0.2), (0.15, 0.16, 0.17), slices=12, stacks=8, region=HELMET)
    for s in (-1, 1):
        m.box((s * 0.12, 0.25, -0.2), (0.12, 0.12, 0.6), region=BODY)       # picioarele
        m.box((s * 0.18, 0.55, -0.1), (0.08, 0.08, 0.4), rot=(25, 0, 0), region=BODY)  # bratele
    m.save(OUT / "pilot.obj", "pilot")
    m = Model()  # stiva de anvelope (parapet)
    for k in range(3):
        m.cylinder((0, 0.15 + k * 0.28, 0), 0.32, 0.27, segments=12, region=TIRE)
    m.save(OUT / "cauciucuri.obj", "cauciucuri")
    m = Model()  # tribuna: trepte si acoperis
    for k in range(6):
        m.box((0, 0.3 + k * 0.5, k * 0.9), (24, 0.6 + k * 1.0, 0.9), region=STONE)
    for x in (-11.5, 11.5):
        m.box((x, 3.5, 4.5), (0.3, 7, 0.3), region=METAL)
    m.box((0, 7.1, 2.5), (25, 0.2, 7), rot=(-8, 0, 0), region=METAL)
    m.save(OUT / "tribuna.obj", "tribuna")
    m = Model()  # portalul de start: doi stalpi, grinda, panoul luminilor
    for x in (-6.5, 6.5):
        m.box((x, 2.75, 0), (0.3, 5.5, 0.3), region=METAL)
    m.box((0, 5.4, 0), (13.3, 0.4, 0.4), region=METAL)
    m.box((0, 4.75, 0), (3.0, 0.8, 0.3), region=BLACK)
    m.save(OUT / "portal.obj", "portal")
    m = Model()
    m.ellipsoid((0, 0, 0), (0.18, 0.18, 0.08), slices=12, stacks=6, region=LAMP)
    m.save(OUT / "lumina.obj", "lumina")

    m = Model()  # biserica fortificata: zidul circular (Ø ~70 m, 12 m) cu galeria acoperita, biserica in cruce, turnul
    N = 28
    R = 35.0
    for k in range(N):
        a = k / N * 2 * math.pi
        x, z = math.cos(a) * R, math.sin(a) * R
        seg = 2 * R * math.sin(math.pi / N) + 0.3
        m.box((x, 6.0, z), (seg, 12.0, 2.5), rot=(0, -math.degrees(a) + 90, 0), region=PLASTER)
        m.box((x * 0.985, 12.6, z * 0.985), (seg, 0.15, 4.0), rot=(18, -math.degrees(a) + 90, 0), region=ROOF)
    m.box((0, 6.0, 0), (9, 12, 30), region=PLASTER)   # nava
    m.box((0, 6.0, 0), (30, 12, 9), region=PLASTER)   # transeptul
    for (w, d) in ((9, 30), (30, 9)):
        for s in (-1, 1):
            if w < d:
                m.box((s * 2.6, 14.5, 0), (6.2, 0.2, d + 1), rot=(0, 0, -s * 40), region=ROOF)
            else:
                m.box((0, 14.5, s * 2.6), (w + 1, 0.2, 6.2), rot=(s * 40, 0, 0), region=ROOF)
    m.box((0, 14.0, 0), (6, 28, 6), region=PLASTER)   # turnul
    m.cone((0, 31.5, 0), 4.6, 7.0, segments=4, rot=(0, 45, 0), region=ROOF)
    m.save(OUT / "biserica.obj", "biserica fortificata")
    m = Model()
    m.cylinder((0, 1.5, 0), 0.25, 3.0, segments=8, radius_end=0.16, region=BARK)
    m.ellipsoid((0, 4.4, 0), (2.4, 2.3, 2.4), slices=12, stacks=8, region=LEAF)
    m.save(OUT / "copac.obj", "copac")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    models()
