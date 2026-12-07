#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 29 in assets/ (rulati din radacina repository-ului).

  python proiecte/p29_lupte/make_assets.py

Modele proprii, simple (fata spre -Z, originea la picioare). Fiecare tip de unitate are doua fisiere:
  *_armata.obj - partile in culorile armatei (tunica, scutul, schabraca): culoarea vine din culoarea instantei
  *_rest.obj   - restul (pielea, metalul, lemnul, calul)
  soldat   - infanterist cu scut si sulita (1.8 m)
  arcas    - arcas cu arc si tolba
  puscas   - infanterist cu pusca (Waterloo)
  calaret  - calaret cu lance (2.5 m lungime, 2.6 m inaltime)
  steag.obj (stindardul regimentului: pe _armata e panza), sageata.obj (0.8 m, spre -Z), copac.obj
  lupta.png - atlasul (2 x 2): alb (culoarea armatei), piele / metal, lemn, calul
  iarba.png (8 m)
"""

import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"
WHITE, SKIN, METAL, WOOD, HORSE = (0.01, 0.51, 0.49, 0.99), (0.51, 0.76, 0.74, 0.99), (0.76, 0.76, 0.99, 0.99), (0.01, 0.01, 0.49, 0.49), (0.51, 0.01, 0.99, 0.49)


def textures() -> None:
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 127, 127], fill=(240, 240, 240))
    d.rectangle([0, 60, 127, 66], fill=(210, 210, 210))
    d.rectangle([128, 0, 191, 63], fill=(226, 180, 140))     # pielea
    d.rectangle([192, 0, 255, 63], fill=(150, 154, 160))     # metalul
    d.rectangle([128, 64, 255, 127], fill=(170, 170, 176))
    d.rectangle([0, 128, 127, 255], fill=(116, 82, 50))      # lemnul
    d.rectangle([128, 128, 255, 255], fill=(104, 70, 44))    # calul
    d.rectangle([128, 236, 255, 255], fill=(40, 30, 24))
    img.save(OUT / "lupta.png")

    random.seed(29)
    img = Image.new("RGB", (256, 256), (96, 124, 62))
    px = img.load()
    for y in range(256):
        for x in range(256):
            c = random.randint(-14, 14)
            r, g, b = px[x, y]
            px[x, y] = (r + c, g + c, b + c // 2)
    img.filter(ImageFilter.GaussianBlur(0.8)).save(OUT / "iarba.png")


def body(a: Model, b: Model, hat: str) -> None:
    for x in (-0.11, 0.11):
        b.box((x, 0.42, 0), (0.14, 0.84, 0.16), region=WOOD)       # picioarele (pantaloni / cizme)
    a.box((0, 1.12, 0), (0.46, 0.6, 0.26), region=WHITE)            # tunica
    for x in (-0.3, 0.3):
        a.box((x, 1.1, 0), (0.12, 0.55, 0.14), region=WHITE)        # bratele
    b.ellipsoid((0, 1.58, 0), (0.12, 0.14, 0.12), slices=10, stacks=6, region=SKIN)
    if hat == "coif":
        b.cone((0, 1.66, 0), 0.14, 0.24, segments=10, region=METAL)
    elif hat == "gluga":
        a.ellipsoid((0, 1.64, 0.02), (0.14, 0.12, 0.14), slices=10, stacks=6, region=WHITE)
    else:  # shako
        b.cylinder((0, 1.76, 0), 0.12, 0.26, segments=10, region=WOOD)


def models() -> None:
    a, b = Model(), Model()
    body(a, b, "coif")
    a.cylinder((-0.34, 1.05, -0.12), 0.3, 0.05, axis="z", segments=14, region=WHITE)  # scutul rotund
    b.box((0.36, 1.3, -0.1), (0.04, 2.6, 0.04), region=WOOD)                        # sulita
    b.cone((0.36, 2.6, -0.1), 0.05, 0.25, segments=6, region=METAL)
    a.save(OUT / "soldat_armata.obj", "soldat")
    b.save(OUT / "soldat_rest.obj", "soldat")

    a, b = Model(), Model()
    body(a, b, "gluga")
    for k in range(5):  # arcul: segmente pe un arc de cerc
        y = 0.75 + k * 0.17
        b.box((-0.36, y + 0.08, -0.12 - 0.06 * (1 - abs(k - 2) / 2)), (0.03, 0.2, 0.03), region=WOOD)
    b.cylinder((0.12, 1.3, 0.18), 0.07, 0.6, segments=8, region=WOOD)               # tolba
    a.save(OUT / "arcas_armata.obj", "arcas")
    b.save(OUT / "arcas_rest.obj", "arcas")

    a, b = Model(), Model()
    body(a, b, "shako")
    a.box((0, 1.25, 0.15), (0.3, 0.3, 0.06), region=WHITE)                          # raniţa
    b.box((0.3, 1.2, -0.2), (0.05, 0.05, 1.5), rot=(-25, 0, 0), region=WOOD)        # pusca
    b.box((0.3, 1.55, -0.88), (0.02, 0.02, 0.3), rot=(-25, 0, 0), region=METAL)     # baioneta
    a.save(OUT / "puscas_armata.obj", "puscas")
    b.save(OUT / "puscas_rest.obj", "puscas")

    a, b = Model(), Model()
    b.ellipsoid((0, 1.25, 0), (0.32, 0.36, 0.95), slices=12, stacks=8, region=HORSE)  # calul
    for x in (-0.18, 0.18):
        for z in (-0.6, 0.6):
            b.box((x, 0.55, z), (0.12, 1.1, 0.14), region=HORSE)
    b.box((0, 1.6, -0.95), (0.18, 0.6, 0.22), rot=(35, 0, 0), region=HORSE)            # gatul
    b.box((0, 1.88, -1.22), (0.16, 0.2, 0.42), region=HORSE)                         # capul
    b.box((0, 1.3, 0.98), (0.08, 0.5, 0.08), rot=(-30, 0, 0), region=HORSE)          # coada
    a.box((0, 1.5, 0.05), (0.7, 0.06, 0.9), region=WHITE)                            # schabraca
    a.box((0, 2.0, 0.05), (0.42, 0.6, 0.26), region=WHITE)                           # calaretul
    b.ellipsoid((0, 2.45, 0.05), (0.12, 0.14, 0.12), slices=10, stacks=6, region=SKIN)
    b.cone((0, 2.53, 0.05), 0.14, 0.24, segments=10, region=METAL)
    b.box((0.3, 2.1, -0.6), (0.04, 0.04, 3.0), rot=(-8, 0, 0), region=WOOD)          # lancea
    for x in (-0.25, 0.25):
        b.box((x, 1.55, 0.05), (0.1, 0.45, 0.14), region=WOOD)                       # picioarele calaretului
    a.save(OUT / "calaret_armata.obj", "calaret")
    b.save(OUT / "calaret_rest.obj", "calaret")

    a, b = Model(), Model()
    b.cylinder((0, 1.75, 0), 0.03, 3.5, segments=6, region=WOOD)
    a.box((0.45, 3.0, 0), (0.85, 0.6, 0.03), region=WHITE)
    b.cone((0, 3.5, 0), 0.06, 0.15, segments=6, region=METAL)
    a.save(OUT / "steag_armata.obj", "steag")
    b.save(OUT / "steag_rest.obj", "steag")

    m = Model()
    m.box((0, 0, 0), (0.015, 0.015, 0.8), region=WOOD)
    m.cone((0, 0, -0.42), 0.02, 0.06, axis="z", segments=4, rot=(0, 180, 0), region=METAL)
    m.box((0, 0, 0.36), (0.002, 0.05, 0.08), region=WHITE)
    m.save(OUT / "sageata.obj", "sageata")

    m = Model()
    m.cylinder((0, 1.5, 0), 0.25, 3.0, segments=8, radius_end=0.18, region=WOOD)
    m.ellipsoid((0, 5.0, 0), (2.6, 2.8, 2.6), slices=12, stacks=8, region=WHITE)
    m.ellipsoid((0.9, 6.2, 0.4), (1.6, 1.5, 1.6), slices=10, stacks=6, region=WHITE)
    m.save(OUT / "copac.obj", "copac")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    models()
