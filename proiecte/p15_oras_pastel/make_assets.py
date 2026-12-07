#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 15 in assets/ (rulati din radacina repository-ului).

  python proiecte/p15_oras_pastel/make_assets.py

Un oras de jucarie, cu modele proprii, simple (forme rotunjite, culori pastel). Texturile sunt aproape albe:
culoarea fiecarei case, a fiecarui acoperis, copac sau masini vine din culoarea instantei (aInstanceColor).
  oras.png              - atlasul (4 x 4 regiuni de 128 px)
  casa{1,2,3}.obj       - peretii celor trei tipuri de case; casa{1,2,3}_acoperis.obj - acoperisurile
                          (originea pe sol, in centru; fata, cu usa, spre +Z; amprenta <= 9 x 9 m)
  copac.obj, banca.obj, felinar.obj (globul la y = 3.6), fantana.obj (apa la y = 0.55, jetul la y = 2.4)
  masina.obj            - masinuta (fata spre -Z, 1.9 x 3.6 m)
  roata_suport.obj      - picioarele rotii mari (axul la y = 13); roata.obj - roata (in planul XY, originea pe
                          ax, raza 10); cabina.obj - o cabina (originea in punctul de agatare, sus)
  papusa_corp.obj       - personajul fara brate si picioare (originea pe sol, fata spre -Z, 1.75 m);
  papusa_brat.obj       - bratul (originea in umar, in jos 0.62 m), la (+-0.25, 1.33, 0) pe corp
  papusa_picior.obj     - piciorul (originea in sold, in jos 0.86 m), la (+-0.1, 0.86, 0) pe corp
  iarba.png (8 m), strada.png (o celula a grilei: 22 m, strada pe mijlocul ei, cu marcaje)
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


def cell(c, r):
    """Regiunea (u0, v0, u1, v1) a celulei (coloana c, randul r de sus) din atlasul 4 x 4."""
    pad = 0.004
    return (c / 4 + pad, 1 - (r + 1) / 4 + pad, (c + 1) / 4 - pad, 1 - r / 4 - pad)


WALL, WINDOW, DOOR, ROOF = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)
LEAVES, WOOD, METAL, PAINT = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
SKIN, HAIR, DRESS, WATER = cell(0, 2), cell(1, 2), cell(2, 2), cell(3, 2)
STONE, TIRE, GLASS, WHITE = cell(0, 3), cell(1, 3), cell(2, 3), cell(3, 3)


def noise(img, box, amount, seed):
    random.seed(seed)
    px = img.load()
    x0, y0, x1, y1 = box
    for y in range(y0, y1):
        for x in range(x0, x1):
            r, g, b = px[x, y]
            c = random.randint(-amount, amount)
            px[x, y] = (max(0, min(255, r + c)), max(0, min(255, g + c)), max(0, min(255, b + c)))


def atlas() -> None:
    img = Image.new("RGB", (512, 512), (255, 255, 255))
    d = ImageDraw.Draw(img)

    def box(c, r):
        return (c * 128, r * 128, c * 128 + 127, r * 128 + 127)

    d.rectangle(box(0, 0), fill=(250, 248, 246))                       # tencuiala (se coloreaza)
    x0, y0, _, _ = box(1, 0)                                           # fereastra cu obloane
    d.rectangle(box(1, 0), fill=(255, 255, 255))
    d.rectangle([x0 + 22, y0 + 14, x0 + 105, y0 + 113], fill=(150, 196, 230))
    d.line([x0 + 64, y0 + 14, x0 + 64, y0 + 113], fill=(255, 255, 255), width=8)
    d.line([x0 + 22, y0 + 60, x0 + 105, y0 + 60], fill=(255, 255, 255), width=8)
    d.polygon([(x0 + 30, y0 + 24), (x0 + 50, y0 + 24), (x0 + 30, y0 + 44)], fill=(205, 230, 248))
    x0, y0, _, _ = box(2, 0)                                           # usa rotunjita
    d.rectangle(box(2, 0), fill=(255, 255, 255))
    d.rounded_rectangle([x0 + 24, y0 + 10, x0 + 103, y0 + 127], radius=36, fill=(236, 214, 226))
    d.ellipse([x0 + 84, y0 + 70, x0 + 94, y0 + 80], fill=(240, 200, 90))
    d.ellipse([x0 + 50, y0 + 26, x0 + 78, y0 + 54], fill=(170, 210, 235))
    x0, y0, _, _ = box(3, 0)                                           # tigle rotunjite ("solzi")
    d.rectangle(box(3, 0), fill=(246, 244, 244))
    for row in range(9):
        off = 0 if row % 2 else 8
        for col in range(-1, 9):
            cx, cy = x0 + off + col * 16, y0 + row * 15
            d.arc([cx, cy - 8, cx + 16, cy + 12], 0, 180, fill=(214, 208, 210), width=2)
    noise(img, box(0, 0), 4, 1)
    random.seed(2)                                                     # frunzis (se coloreaza)
    x0, y0, _, _ = box(0, 1)
    d.rectangle(box(0, 1), fill=(236, 240, 236))
    for _ in range(90):
        x, y, r = random.randint(x0, x0 + 127), random.randint(y0, y0 + 127), random.randint(4, 10)
        g = random.randint(212, 255)
        d.ellipse([x - r, y - r, x + r, y + r], fill=(g, g, g))
    d.rectangle(box(1, 1), fill=(214, 180, 150))                       # lemn
    for y in range(128, 256, 9):
        d.line([128, y, 255, y + 2], fill=(196, 160, 132), width=2)
    d.rectangle(box(2, 1), fill=(226, 226, 232))                       # metal deschis
    d.rectangle(box(3, 1), fill=(252, 252, 252))                       # vopsea (masini)
    d.rectangle([384, 186, 511, 196], fill=(255, 255, 255))
    noise(img, box(2, 1), 3, 3)
    d.rectangle(box(0, 2), fill=(250, 214, 192))                       # piele
    x0, y0, _, _ = box(1, 2)                                           # par auriu, cu suvite
    d.rectangle(box(1, 2), fill=(246, 216, 126))
    for x in range(x0, x0 + 128, 6):
        d.line([x, y0, x + 3, y0 + 127], fill=(232, 196, 100), width=2)
    x0, y0, _, _ = box(2, 2)                                           # rochie: roz cu buline albe
    d.rectangle(box(2, 2), fill=(250, 168, 204))
    for row in range(8):
        for col in range(8):
            cx, cy = x0 + col * 16 + (8 if row % 2 else 0), y0 + row * 16 + 8
            d.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=(255, 240, 246))
    x0, y0, _, _ = box(3, 2)                                           # apa
    d.rectangle(box(3, 2), fill=(170, 226, 236))
    for k in range(10):
        d.arc([x0 + 10 * k - 30, y0 + 12 * k, x0 + 10 * k + 60, y0 + 12 * k + 30], 200, 340, fill=(220, 246, 250), width=2)
    d.rectangle(box(0, 3), fill=(240, 224, 218))                       # piatra (bordura, fantana)
    noise(img, box(0, 3), 8, 4)
    d.rectangle(box(1, 3), fill=(88, 84, 96))                          # anvelope
    d.rectangle(box(2, 3), fill=(176, 214, 240))                       # parbriz
    d.rectangle(box(3, 3), fill=(255, 255, 255))                       # alb (detalii)
    img.save(OUT / "oras.png")


def ground() -> None:
    img = Image.new("RGB", (256, 256), (184, 226, 176))                # iarba pastel, 8 m
    noise(img, (0, 0, 256, 256), 10, 5)
    d = ImageDraw.Draw(img)
    random.seed(6)
    for _ in range(40):                                                # floricele
        x, y = random.randint(0, 255), random.randint(0, 255)
        col = random.choice([(255, 236, 246), (255, 246, 196), (238, 226, 255)])
        d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=col)
    img.filter(ImageFilter.GaussianBlur(0.6)).save(OUT / "iarba.png")

    # o celula a grilei: 22 m = 512 px; strada (8 m) pe mijlocul ei, pe ambele directii, cu linii
    # intrerupte albe; restul celulei e acoperit de cvartal (bordura + gazon).
    n, m = 512, 512 / 22.0
    img = Image.new("RGB", (n, n), (206, 200, 226))                    # asfalt lavanda
    noise(img, (0, 0, n, n), 5, 7)
    d = ImageDraw.Draw(img)
    c = n // 2
    for k in range(0, n, int(2 * m)):                                  # linia din mijloc, 1 m din 2
        d.rectangle([k, c - 2, k + int(m), c + 2], fill=(255, 255, 255))
        d.rectangle([c - 2, k, c + 2, k + int(m)], fill=(255, 255, 255))
    zebra = int(4 * m)                                                 # trecerile de pietoni
    for k in range(c - zebra, c + zebra, 12):
        if abs(k - c) < int(4.2 * m) and abs(k - c) > 8:
            for y0 in (c - int(5.4 * m), c + int(4.4 * m)):
                d.rectangle([k, y0, k + 6, y0 + int(m)], fill=(255, 250, 252))
                d.rectangle([y0, k, y0 + int(m), k + 6], fill=(255, 250, 252))
    img.save(OUT / "strada.png")


def houses() -> None:
    # Tipul 1: casuta cu acoperis piramidal si cos.
    m = Model()
    m.box((0, 2.1, 0), (6.4, 4.2, 6.0), region=WALL)
    m.box((0, 1.15, 3.03), (1.3, 2.3, 0.08), region=DOOR)
    for x in (-2.0, 2.0):
        m.box((x, 2.4, 3.03), (1.3, 1.3, 0.08), region=WINDOW)
        m.box((x, 2.4, -3.03), (1.3, 1.3, 0.08), region=WINDOW)
    for z in (-1.4, 1.4):
        m.box((3.23, 2.4, z), (0.08, 1.3, 1.2), region=WINDOW)
        m.box((-3.23, 2.4, z), (0.08, 1.3, 1.2), region=WINDOW)
    m.box((0, 0.12, 4.0), (2.2, 0.24, 1.6), region=STONE)              # treapta
    m.save(OUT / "casa1.obj", "casa 1: pereti")
    m = Model()
    m.cylinder((0, 5.6, 0), 5.3, 2.8, segments=4, radius_end=0.0, rot=(0, 45, 0), region=ROOF)
    m.box((1.6, 6.3, -1.2), (0.8, 2.0, 0.8), region=WALL)              # cosul
    m.save(OUT / "casa1_acoperis.obj", "casa 1: acoperis")

    # Tipul 2: vila cu etaj, balcon si un turnulet rotund.
    m = Model()
    m.box((-0.8, 3.4, 0), (6.6, 6.8, 6.4), region=WALL)
    m.cylinder((2.9, 3.6, 1.6), 1.6, 7.2, segments=16, region=WALL)
    m.box((-0.8, 1.15, 3.23), (1.3, 2.3, 0.08), region=DOOR)
    for x in (-3.0, 1.2):
        m.box((x, 1.6, 3.23), (1.2, 1.2, 0.08), region=WINDOW)
    for x in (-2.9, -0.8, 1.3):
        m.box((x, 4.9, 3.23), (1.1, 1.4, 0.08), region=WINDOW)
        m.box((x, 4.9, -3.23), (1.1, 1.4, 0.08), region=WINDOW)
    m.box((-0.8, 3.75, 3.9), (3.4, 0.16, 1.3), region=WHITE)          # balconul
    for x in (-2.4, -1.6, -0.8, 0.0, 0.8):
        m.box((x, 4.15, 4.5), (0.1, 0.7, 0.1), region=WHITE)
    m.box((-0.8, 4.5, 4.5), (3.4, 0.1, 0.1), region=WHITE)
    m.box((2.9, 5.2, 3.22), (0.9, 1.2, 0.08), region=WINDOW)
    m.save(OUT / "casa2.obj", "casa 2: pereti")
    m = Model()
    m.box((-0.8, 6.95, 0), (7.2, 0.3, 7.0), region=ROOF)
    m.cylinder((2.9, 8.6, 1.6), 2.0, 2.8, segments=16, radius_end=0.0, region=ROOF)
    m.save(OUT / "casa2_acoperis.obj", "casa 2: acoperis")

    # Tipul 3: casa rotunda (ca o ciuperca), cu acoperis conic larg.
    m = Model()
    m.cylinder((0, 2.4, 0), 3.4, 4.8, segments=20, region=WALL)
    m.box((0, 1.15, 3.38), (1.3, 2.3, 0.12), region=DOOR)
    for a in (60, 120, 180, 240, 300):
        r = math.radians(a)
        m.box((3.4 * math.sin(r), 2.8, 3.4 * math.cos(r)), (1.1, 1.1, 0.12), rot=(0, a, 0), region=WINDOW)
    m.save(OUT / "casa3.obj", "casa 3: pereti")
    m = Model()
    m.cylinder((0, 6.2, 0), 4.6, 3.2, segments=20, radius_end=0.0, region=ROOF)
    m.cylinder((0, 4.75, 0), 4.6, 0.3, segments=20, region=ROOF)
    m.save(OUT / "casa3_acoperis.obj", "casa 3: acoperis")


def park() -> None:
    m = Model()  # copac "acadea": trunchi si o coroana rotunda
    m.cylinder((0, 1.2, 0), 0.18, 2.4, segments=8, region=WOOD)
    m.ellipsoid((0, 3.3, 0), (1.5, 1.5, 1.5), slices=16, stacks=10, region=LEAVES)
    m.save(OUT / "copac.obj", "copac")
    m = Model()
    m.box((0, 0.45, 0), (1.8, 0.1, 0.5), region=WOOD)
    m.box((0, 0.8, -0.24), (1.8, 0.5, 0.08), region=WOOD)
    for x in (-0.75, 0.75):
        m.box((x, 0.22, 0), (0.08, 0.45, 0.45), region=METAL)
    m.save(OUT / "banca.obj", "banca")
    m = Model()
    m.cylinder((0, 1.7, 0), 0.07, 3.4, segments=8, region=METAL)
    m.ellipsoid((0, 3.6, 0), (0.32, 0.32, 0.32), slices=12, stacks=8, region=WHITE)
    m.cylinder((0, 3.32, 0), 0.16, 0.12, segments=8, region=METAL)
    m.save(OUT / "felinar.obj", "felinar")
    m = Model()  # fantana
    m.cylinder((0, 0.3, 0), 4.0, 0.6, segments=24, region=STONE)
    m.cylinder((0, 0.56, 0), 3.7, 0.04, segments=24, region=WATER)
    m.cylinder((0, 1.2, 0), 0.35, 1.8, segments=12, region=STONE)
    m.cylinder((0, 2.15, 0), 1.3, 0.25, segments=16, radius_end=0.6, region=STONE)
    m.cylinder((0, 2.3, 0), 1.15, 0.04, segments=16, region=WATER)
    m.save(OUT / "fantana.obj", "fantana")


def car() -> None:
    m = Model()
    m.ellipsoid((0, 0.75, 0), (0.95, 0.45, 1.8), slices=18, stacks=10, region=PAINT)
    m.ellipsoid((0, 1.15, 0.2), (0.75, 0.45, 0.95), slices=16, stacks=8, region=GLASS)
    for x in (-0.82, 0.82):
        for z in (-1.1, 1.1):
            m.cylinder((x, 0.38, z), 0.38, 0.28, axis="x", segments=12, region=TIRE)
    for x in (-0.5, 0.5):
        m.ellipsoid((x, 0.8, -1.72), (0.18, 0.12, 0.08), slices=8, stacks=6, region=WHITE)  # farurile
    m.save(OUT / "masina.obj", "masinuta")


def ferris_wheel() -> None:
    m = Model()  # picioarele in A, de o parte si de alta, si axul
    for z in (-1.4, 1.4):
        for x in (-1, 1):
            m.box((x * 3.3, 6.5, z), (0.4, 14.6, 0.4), rot=(0, 0, x * 14), region=METAL)
        m.box((0, 1.0, z), (7.4, 0.3, 0.3), region=METAL)
    m.cylinder((0, 13, 0), 0.35, 3.4, axis="z", segments=10, region=METAL)
    m.box((0, 0.2, 0), (9.0, 0.4, 4.6), region=STONE)
    m.save(OUT / "roata_suport.obj", "suportul rotii mari")
    m = Model()  # roata: janta (24 de segmente, doua inele), spite si butucul
    for ring_z in (-0.8, 0.8):
        for k in range(24):
            a = 360 * (k + 0.5) / 24
            r = math.radians(a)
            m.box((10 * math.sin(r), 10 * math.cos(r), ring_z), (2.66, 0.28, 0.28), rot=(0, 0, -a), region=WHITE)
        for k in range(12):
            a = 360 * k / 12
            r = math.radians(a)
            m.box((5 * math.sin(r), 5 * math.cos(r), ring_z), (0.16, 10.0, 0.16), rot=(0, 0, -a), region=WHITE)
    m.cylinder((0, 0, 0), 0.8, 2.0, axis="z", segments=12, region=METAL)
    for k in range(8):
        r = math.radians(360 * k / 8)
        m.cylinder((10 * math.sin(r), 10 * math.cos(r), 0), 0.1, 1.9, axis="z", segments=6, region=METAL)
    m.save(OUT / "roata.obj", "roata mare")
    m = Model()  # cabina, agatata de sus (originea)
    m.box((0, -0.5, 0), (0.08, 1.0, 0.08), region=METAL)
    m.ellipsoid((0, -1.25, 0), (0.9, 0.75, 0.75), slices=14, stacks=8, region=PAINT)
    m.cylinder((0, -0.62, 0), 0.95, 0.12, segments=14, radius_end=0.3, region=PAINT)
    m.save(OUT / "cabina.obj", "cabina")


def doll() -> None:
    m = Model()  # corpul: rochia (con), bustul, gatul, capul, parul cu coada
    m.cylinder((0, 1.0, 0), 0.42, 0.42, segments=18, radius_end=0.16, region=DRESS)
    m.ellipsoid((0, 1.24, 0), (0.2, 0.2, 0.13), slices=14, stacks=8, region=DRESS)
    m.cylinder((0, 1.42, 0), 0.06, 0.12, segments=8, region=SKIN)
    m.ellipsoid((0, 1.58, 0), (0.15, 0.17, 0.155), slices=16, stacks=10, region=SKIN)
    m.ellipsoid((0, 1.63, 0.03), (0.165, 0.16, 0.16), slices=16, stacks=10, region=HAIR)
    m.ellipsoid((0, 1.45, 0.2), (0.08, 0.22, 0.08), rot=(25, 0, 0), slices=10, stacks=8, region=HAIR)
    for x in (-0.055, 0.055):
        m.ellipsoid((x, 1.6, -0.145), (0.022, 0.03, 0.01), slices=8, stacks=4, region=TIRE)  # ochii
    m.ellipsoid((0, 1.505, -0.135), (0.035, 0.012, 0.01), slices=8, stacks=4, region=DOOR)
    m.save(OUT / "papusa_corp.obj", "personajul")
    m = Model()
    m.cylinder((0, -0.28, 0), 0.05, 0.56, segments=8, region=SKIN)
    m.ellipsoid((0, -0.59, 0), (0.06, 0.07, 0.05), slices=8, stacks=6, region=SKIN)
    m.ellipsoid((0, -0.02, 0), (0.07, 0.07, 0.07), slices=8, stacks=6, region=DRESS)
    m.save(OUT / "papusa_brat.obj", "bratul")
    m = Model()
    m.cylinder((0, -0.4, 0), 0.065, 0.8, segments=8, radius_end=0.05, region=SKIN)
    m.ellipsoid((0, -0.82, -0.05), (0.07, 0.05, 0.13), slices=8, stacks=6, region=DRESS)
    m.save(OUT / "papusa_picior.obj", "piciorul")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    atlas()
    ground()
    houses()
    park()
    car()
    ferris_wheel()
    doll()
