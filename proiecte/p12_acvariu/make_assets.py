#!/usr/bin/env python3
"""Genereaza texturile proiectului 12 in assets/ (rulati din radacina repository-ului).

  python proiecte/p12_acvariu/make_assets.py

Pestii, plantele si pietrele se construiesc din cod in aplicatie (forme parametrizate); aici sunt doar
texturile: nisipul, fundalul lipit pe peretele din spate al acvariului, lemnul mobilei si peretele camerei.
"""

import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parent / "assets"


def speckle(img, box, base, spread, count, seed, size=1):
    random.seed(seed)
    d = ImageDraw.Draw(img)
    d.rectangle(box, fill=base)
    x0, y0, x1, y1 = box
    for _ in range(count):
        x, y = random.randint(x0, x1), random.randint(y0, y1)
        c = random.randint(-spread, spread)
        d.ellipse([x, y, x + size, y + size], fill=tuple(max(0, min(255, v + c)) for v in base))


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    # Nisipul (repetat la ~20 cm): boabe deschise si cateva pietricele.
    img = Image.new("RGB", (256, 256))
    speckle(img, (0, 0, 255, 255), (196, 176, 136), 30, 9000, 1)
    speckle_img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    random.seed(2)
    for _ in range(60):
        x, y, r = random.randint(0, 255), random.randint(0, 255), random.randint(2, 5)
        c = random.choice([(120, 110, 100), (160, 140, 120), (90, 85, 80)])
        d.ellipse([x - r, y - r, x + r, y + r], fill=c)
    img.filter(ImageFilter.GaussianBlur(0.5)).save(OUT / "nisip.png")
    del speckle_img

    # Fundalul acvariului (poster pe peretele din spate): albastru, cu siluete de plante si pietre.
    W, H = 1024, 512
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    for y in range(H):
        t = y / H
        d.line([0, y, W, y], fill=(int(20 + 20 * t), int(70 + 50 * (1 - t)), int(90 + 60 * (1 - t))))
    random.seed(3)
    for _ in range(90):
        x = random.randint(0, W)
        h = random.randint(120, 380)
        col = (20 + random.randint(0, 25), 70 + random.randint(0, 50), 50 + random.randint(0, 25))
        for k in range(0, h, 6):
            sway = 14 * math.sin(k / 50 + x)
            d.line([x + sway, H - k, x + 14 * math.sin((k + 6) / 50 + x), H - k - 6], fill=col, width=random.randint(3, 6))
    for _ in range(14):
        x, r = random.randint(0, W), random.randint(30, 90)
        d.ellipse([x - r, H - r * 0.8, x + r, H + r * 0.6], fill=(70, 66, 62))
    img.filter(ImageFilter.GaussianBlur(2.0)).save(OUT / "fundal.png")

    # Lemnul mobilei si peretele camerei.
    img = Image.new("RGB", (256, 256))
    speckle(img, (0, 0, 255, 255), (96, 62, 38), 10, 1500, 4)
    d = ImageDraw.Draw(img)
    for y in range(0, 256, 3):
        d.line([0, y, 255, y + int(4 * math.sin(y / 9))], fill=(84, 54, 33) if y % 2 else (104, 68, 42), width=1)
    img.filter(ImageFilter.GaussianBlur(0.7)).save(OUT / "lemn.png")
    img = Image.new("RGB", (128, 128))
    speckle(img, (0, 0, 127, 127), (180, 170, 150), 6, 1500, 5)
    img.save(OUT / "perete.png")


if __name__ == "__main__":
    main()
