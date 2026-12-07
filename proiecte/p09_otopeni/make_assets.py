#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 9 in assets/ (rulati din radacina repository-ului).

  python proiecte/p09_otopeni/make_assets.py

Modele proprii, simple: avionul de linie (bimotor generic, ~38 m, cu o livrea inventata), turnul de
control, terminalul si hangarul; texturile pistei (marcaje dupa regulile ICAO, simplificate), ale caii de
rulare si ale platformei de beton. Asezarea pistelor e inspirata de Otopeni (doua piste paralele de 3,5 km),
dar nu e o copie exacta a aeroportului.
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


def speckle(img: Image.Image, box, base, spread, count, seed):
    random.seed(seed)
    d = ImageDraw.Draw(img)
    d.rectangle(box, fill=base)
    x0, y0, x1, y1 = box
    for _ in range(count):
        x, y = random.randint(x0, x1), random.randint(y0, y1)
        c = random.randint(-spread, spread)
        d.point((x, y), fill=tuple(max(0, min(255, v + c)) for v in base))


def ground_textures() -> None:
    # Pista: o bucata de 45 m (latime) x 90 m (lungime), repetata; u = latime, v = lungime.
    img = Image.new("RGB", (128, 256))
    speckle(img, (0, 0, 127, 255), (58, 58, 60), 10, 6000, 1)
    d = ImageDraw.Draw(img)
    d.rectangle([2, 0, 4, 255], fill=(225, 225, 225))      # marginile
    d.rectangle([123, 0, 125, 255], fill=(225, 225, 225))
    d.rectangle([62, 20, 65, 105], fill=(230, 230, 230))    # axul: linii de 30 m cu pauze de 15 m
    d.rectangle([62, 148, 65, 233], fill=(230, 230, 230))
    for y in range(0, 256, 32):                              # urme de cauciuc
        d.ellipse([40 + (y % 7), y, 88 - (y % 5), y + 20], fill=(48, 48, 50))
    img.filter(ImageFilter.GaussianBlur(0.5)).save(OUT / "pista.png")

    # Pragul pistei (45 x 60 m): "clapele de pian" si zona de aterizare.
    img = Image.new("RGB", (128, 170))
    speckle(img, (0, 0, 127, 169), (58, 58, 60), 10, 4000, 2)
    d = ImageDraw.Draw(img)
    for i in range(8):
        x = 6 + i * 15 + (6 if i >= 4 else 0)
        if x + 8 < 124:
            d.rectangle([x, 110, x + 7, 165], fill=(235, 235, 235))
    d.rectangle([36, 20, 46, 70], fill=(235, 235, 235))     # zona de tinta
    d.rectangle([82, 20, 92, 70], fill=(235, 235, 235))
    img.save(OUT / "prag.png")

    # Calea de rulare (23 m): asfalt cu axul galben continuu si marginile duble.
    img = Image.new("RGB", (64, 64))
    speckle(img, (0, 0, 63, 63), (66, 66, 66), 9, 1500, 3)
    d = ImageDraw.Draw(img)
    d.rectangle([31, 0, 33, 63], fill=(230, 180, 30))
    for x in (2, 5, 58, 61):
        d.line([x, 0, x, 63], fill=(220, 170, 30), width=1)
    img.save(OUT / "taxi.png")

    # Platforma: placi de beton de 5 x 5 m.
    img = Image.new("RGB", (64, 64))
    speckle(img, (0, 0, 63, 63), (150, 150, 145), 12, 1500, 4)
    d = ImageDraw.Draw(img)
    d.line([0, 0, 63, 0], fill=(110, 110, 108))
    d.line([0, 0, 0, 63], fill=(110, 110, 108))
    img.save(OUT / "beton.png")


def airliner() -> None:
    img = Image.new("RGB", (256, 256), (240, 240, 242))
    d = ImageDraw.Draw(img)
    # Fuzelajul (TL): u = in jurul cilindrului (0 = dreapta, 0.25 = jos, 0.5 = stanga, 0.75 = sus),
    # v = de-a lungul lui. Ferestrele putin deasupra mijlocului fiecarei parti, dunga albastra sub ele.
    d.rectangle([0, 0, 127, 127], fill=(242, 243, 245))
    d.rectangle([20, 0, 44, 127], fill=(200, 202, 206))     # burta
    for x in (122, 66):
        for y in range(18, 116, 5):
            d.rectangle([x, y, x + 2, y + 2], fill=(40, 50, 70))
    for x in (1, 59):
        d.rectangle([x, 0, x + 5, 127], fill=(20, 70, 160))
    d.rectangle([118, 6, 127, 13], fill=(40, 50, 70))       # usile din fata
    d.rectangle([62, 6, 71, 13], fill=(40, 50, 70))
    # Coada (TR): albastru cu un cerc alb (o livrea inventata).
    d.rectangle([128, 0, 255, 127], fill=(20, 70, 160))
    d.ellipse([160, 30, 224, 94], outline=(255, 255, 255), width=8)
    d.line([170, 62, 214, 62], fill=(255, 255, 255), width=8)
    # Aripile (BL) si motoarele (BR).
    speckle(img, (0, 128, 127, 255), (190, 192, 196), 6, 800, 5)
    d.rectangle([128, 128, 255, 255], fill=(170, 172, 176))
    d.rectangle([128, 128, 255, 150], fill=(30, 30, 34))
    img.save(OUT / "avion.png")

    m = Model()
    # Inainte = -Z. Lungime ~38 m, anvergura ~34 m, inaltimea cozii ~12 m; roata din fata la y = 0.
    m.cylinder((0, 4.0, 0.5), 2.0, 30.0, axis="z", segments=20, region=TL)
    m.ellipsoid((0, 4.0, -14.5), (2.0, 2.0, 4.0), slices=20, stacks=10, region=TL)        # botul
    m.cylinder((0, 4.6, 19.0), 2.0, 7.0, axis="z", segments=20, radius_end=0.45, region=TL)  # coada
    for s in (-1, 1):
        m.box((s * 9.5, 3.2, 1.5), (16.0, 0.45, 5.0), rot=(0, -s * 24, s * 5), region=BL)  # aripile
        m.box((s * 4.0, 3.0, -0.5), (4.5, 0.5, 6.5), region=BL)                           # radacina
        m.cylinder((s * 5.6, 2.1, -2.0), 1.1, 4.2, axis="z", segments=14, region=BR)      # motoarele
        m.box((s * 5.6, 2.9, -1.2), (0.3, 0.9, 2.0), region=BL)                           # pilonul
        m.box((s * 3.6, 5.4, 19.5), (6.5, 0.3, 2.6), rot=(0, -s * 25, 0), region=BL)       # stabilizatorii
        m.cylinder((s * 2.6, 0.9, 1.5), 0.55, 0.45, axis="x", segments=10, region=BR)     # trenul principal
        m.box((s * 2.6, 1.8, 1.5), (0.25, 1.8, 0.25), region=BR)
    m.box((0, 8.3, 20.4), (0.4, 7.5, 4.0), rot=(28, 0, 0), region=TR)                    # deriva
    m.cylinder((0, 0.45, -11.0), 0.45, 0.4, axis="x", segments=10, region=BR)            # roata din fata
    m.box((0, 1.4, -11.0), (0.2, 1.6, 0.2), region=BR)
    m.save(OUT / "avion.obj", "avion de linie generic")


def buildings() -> None:
    img = Image.new("RGB", (256, 256), (180, 182, 186))
    d = ImageDraw.Draw(img)
    # TL: fatada de sticla a terminalului; TR: beton; BL: geamul cabinei turnului; BR: tabla ondulata.
    d.rectangle([0, 0, 127, 127], fill=(70, 100, 130))
    for x in range(0, 128, 8):
        d.line([x, 0, x, 127], fill=(190, 195, 200), width=1)
    for y in range(0, 128, 32):
        d.line([0, y, 127, y], fill=(200, 205, 210), width=3)
    speckle(img, (128, 0, 255, 127), (200, 198, 192), 10, 2000, 7)
    d.rectangle([0, 128, 127, 255], fill=(40, 80, 90))
    for x in range(0, 128, 16):
        d.line([x, 128, x, 255], fill=(60, 60, 60), width=2)
    for x in range(128, 256, 6):
        d.line([x, 128, x, 255], fill=(150, 154, 160), width=3)
    img.save(OUT / "cladiri.png")
    glass, concrete, cab, metal = TL, TR, BL, BR

    m = Model()  # turnul de control: ~58 m
    m.box((0, 2, 0), (14, 4, 14), region=concrete)
    m.cylinder((0, 26, 0), 3.2, 44, segments=16, radius_end=2.6, region=concrete)
    m.cylinder((0, 49.5, 0), 4.0, 3, segments=8, radius_end=6.0, region=concrete)
    m.cylinder((0, 53.5, 0), 6.0, 5, segments=8, radius_end=6.6, caps=False, region=cab)
    m.cylinder((0, 56.3, 0), 6.8, 0.6, segments=8, region=concrete)
    m.cylinder((0, 58.5, 0), 0.25, 4, segments=6, region=metal)
    m.save(OUT / "turn_control.obj", "turnul de control")

    m = Model()  # terminalul: 420 x 70 m, cu fatada de sticla spre platforma (+Z)
    m.box((0, 9, 0), (420, 18, 70), region=concrete)
    m.box((0, 9, 35.2), (416, 16, 0.5), region=glass)
    m.box((0, 18.6, 0), (424, 1.2, 74), region=concrete)
    for x in range(-180, 181, 60):                        # pasarelele (degetele) spre avioane
        m.box((x, 6, 50), (5, 4, 30), region=glass)
        m.box((x, 2, 64), (1.5, 4, 1.5), region=concrete)
    m.save(OUT / "terminal.obj", "terminalul")

    m = Model()  # hangarul: 90 x 70 m, acoperis boltit, usa spre +Z
    m.cylinder((0, 0, 0), 35, 90, axis="x", segments=16, arc=180, caps=False, rot=(-90, 0, 0), region=metal)
    m.box((0, 10, 35.3), (88, 20, 0.6), region=metal)
    m.box((0, 10, -35.3), (88, 20, 0.6), region=metal)
    m.save(OUT / "hangar.obj", "hangar")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    ground_textures()
    airliner()
    buildings()
