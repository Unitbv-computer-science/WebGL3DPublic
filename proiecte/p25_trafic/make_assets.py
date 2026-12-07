#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 25 in assets/ (rulati din radacina repository-ului).

  python proiecte/p25_trafic/make_assets.py

Modele proprii, simple:
  masina.obj, duba.obj  - vehiculele (originea pe sol, in centru, fata spre -Z); culoarea caroseriei vine
                          din material (regiunea "vopsea" a atlasului e alba); farurile la z = -2.2 / -2.6
  semafor.obj           - stalpul cu bratul (spre +Z) si cutia; becurile (rosu, galben, verde) se deseneaza
                          separat, la (0.3, 4.95 / 4.55 / 4.15, 2.9), cu fata spre +X (spre soferi)
  felinar.obj           - globul la (0, 6.2, 1.2)
  copac.obj             - foios simplu
  vehicule.png          - atlasul vehiculelor si al mobilierului stradal (2 x 2)
  asfalt.png            - drumul (7.6 m latime, 8 m lungime): banda din mijloc intrerupta, marginile continue
  intersectie.png       - asfaltul intersectiei (o latura = 22 m), cu trecerile de pietoni pe margini
  iarba.png (8 m), fatada.png (o travee de 3 m x un etaj de 3 m: perete si fereastra)
"""

import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"
PAINT, GLASS, DARK, LIGHTS = (0.01, 0.51, 0.49, 0.99), (0.51, 0.51, 0.99, 0.99), (0.01, 0.01, 0.49, 0.49), (0.51, 0.01, 0.99, 0.49)


def noise(img, box, amount, seed):
    random.seed(seed)
    px = img.load()
    x0, y0, x1, y1 = box
    for y in range(y0, y1):
        for x in range(x0, x1):
            p = px[x, y]
            c = random.randint(-amount, amount)
            px[x, y] = tuple(max(0, min(255, v + c)) for v in p[:3])


def atlas() -> None:
    img = Image.new("RGB", (256, 256), (255, 255, 255))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 127, 127], fill=(246, 246, 246))     # vopsea (alba, se coloreaza)
    d.rectangle([0, 60, 127, 66], fill=(225, 225, 225))     # o linie de caroserie
    d.rectangle([128, 0, 255, 127], fill=(40, 52, 66))      # geamuri
    d.line([140, 10, 200, 70], fill=(90, 110, 130), width=6)
    d.rectangle([0, 128, 127, 255], fill=(36, 36, 40))      # anvelope, plastic, stalpi
    noise(img, (0, 128, 128, 256), 6, 1)
    d.rectangle([128, 128, 255, 255], fill=(255, 250, 225)) # faruri, becuri
    img.save(OUT / "vehicule.png")


def road_textures() -> None:
    # Drumul: 7.6 m pe 8 m = 304 x 320 px (40 px / m); se repeta de-a lungul (v = metri / 8).
    w, h = 304, 320
    img = Image.new("RGB", (w, h), (62, 63, 66))
    noise(img, (0, 0, w, h), 10, 2)
    d = ImageDraw.Draw(img)
    d.rectangle([8, 0, 13, h], fill=(225, 225, 220))                    # marginea din stanga
    d.rectangle([w - 14, 0, w - 9, h], fill=(225, 225, 220))            # marginea din dreapta
    d.rectangle([w // 2 - 3, 0, w // 2 + 3, 120], fill=(232, 232, 225)) # axul: 3 m linie, 5 m pauza
    img.filter(ImageFilter.GaussianBlur(0.5)).save(OUT / "asfalt.png")

    # Intersectia: 22 m = 440 px; trecerile de pietoni (3 m) pe fiecare latura, la 1 m de margine.
    n = 440
    img = Image.new("RGB", (n, n), (60, 61, 64))
    noise(img, (0, 0, n, n), 10, 3)
    d = ImageDraw.Draw(img)
    for k in range(40, n - 40, 24):
        d.rectangle([k, 20, k + 12, 80], fill=(228, 228, 222))
        d.rectangle([k, n - 80, k + 12, n - 20], fill=(228, 228, 222))
        d.rectangle([20, k, 80, k + 12], fill=(228, 228, 222))
        d.rectangle([n - 80, k, n - 20, k + 12], fill=(228, 228, 222))
    img.filter(ImageFilter.GaussianBlur(0.5)).save(OUT / "intersectie.png")

    img = Image.new("RGB", (256, 256), (96, 132, 70))
    noise(img, (0, 0, 256, 256), 14, 4)
    img.filter(ImageFilter.GaussianBlur(0.8)).save(OUT / "iarba.png")

    # Fatada: 3 x 3 m = 128 x 128 px; peretele alb (se coloreaza pe cladire), fereastra cu rama.
    img = Image.new("RGB", (128, 128), (236, 232, 226))
    noise(img, (0, 0, 128, 128), 6, 5)
    d = ImageDraw.Draw(img)
    d.rectangle([30, 30, 98, 104], fill=(250, 250, 250))
    d.rectangle([36, 36, 92, 98], fill=(70, 86, 104))
    d.line([64, 36, 64, 98], fill=(250, 250, 250), width=4)
    d.rectangle([26, 104, 102, 110], fill=(205, 200, 194))
    img.save(OUT / "fatada.png")


def vehicles() -> None:
    m = Model()  # masina: 1.8 x 4.4 m
    m.box((0, 0.62, 0), (1.8, 0.62, 4.4), region=PAINT)
    m.box((0, 1.17, 0.25), (1.62, 0.5, 2.2), region=GLASS)
    m.box((0, 1.43, 0.25), (1.5, 0.04, 2.0), region=PAINT)
    for x in (-0.82, 0.82):
        for z in (-1.4, 1.4):
            m.cylinder((x, 0.34, z), 0.34, 0.24, axis="x", segments=12, region=DARK)
    for x in (-0.6, 0.6):
        m.box((x, 0.72, -2.21), (0.4, 0.16, 0.04), region=LIGHTS)          # farurile
        m.box((x, 0.72, 2.21), (0.4, 0.14, 0.04), region=DARK)             # stopurile (se aprind separat)
    m.box((0, 0.42, -2.22), (1.7, 0.2, 0.06), region=DARK)                 # bara
    m.box((0, 0.42, 2.22), (1.7, 0.2, 0.06), region=DARK)
    m.save(OUT / "masina.obj", "masina")
    m = Model()  # duba: 2.0 x 5.2 m
    m.box((0, 1.25, 0.35), (2.0, 1.9, 4.4), region=PAINT)
    m.box((0, 0.85, -2.2), (2.0, 1.1, 0.8), region=PAINT)
    m.box((0, 1.65, -2.05), (1.9, 0.7, 0.5), rot=(-25, 0, 0), region=GLASS)
    for x in (-0.9, 0.9):
        for z in (-1.7, 1.7):
            m.cylinder((x, 0.38, z), 0.38, 0.26, axis="x", segments=12, region=DARK)
    for x in (-0.65, 0.65):
        m.box((x, 0.9, -2.61), (0.4, 0.18, 0.04), region=LIGHTS)
    m.box((0, 0.45, -2.63), (1.9, 0.22, 0.06), region=DARK)
    m.save(OUT / "duba.obj", "duba")


def street_furniture() -> None:
    m = Model()  # semaforul: stalp la marginea drumului, brat peste banda, cutia pe brat
    m.cylinder((0, 2.6, 0), 0.1, 5.2, segments=10, region=DARK)
    m.box((0, 5.15, 1.6), (0.1, 0.1, 3.3), region=DARK)
    m.box((0, 4.55, 2.9), (0.3, 1.25, 0.42), region=DARK)
    m.box((-0.17, 4.55, 2.9), (0.04, 1.35, 0.55), region=DARK)
    m.save(OUT / "semafor.obj", "semafor")
    m = Model()
    m.cylinder((0, 3.2, 0), 0.09, 6.4, segments=10, region=DARK)
    m.box((0, 6.35, 0.6), (0.08, 0.08, 1.3), region=DARK)
    m.ellipsoid((0, 6.2, 1.2), (0.28, 0.18, 0.28), slices=10, stacks=6, region=LIGHTS)
    m.save(OUT / "felinar.obj", "felinar")
    m = Model()
    m.cylinder((0, 1.4, 0), 0.18, 2.8, segments=8, region=DARK)
    m.ellipsoid((0, 4.0, 0), (2.0, 2.2, 2.0), slices=12, stacks=8, region=PAINT)
    m.ellipsoid((0.6, 4.8, 0.3), (1.3, 1.3, 1.3), slices=10, stacks=6, region=PAINT)
    m.save(OUT / "copac.obj", "copac")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    atlas()
    road_textures()
    vehicles()
    street_furniture()
