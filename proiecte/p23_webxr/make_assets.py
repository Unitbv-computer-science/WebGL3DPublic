#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 23 in assets/ (rulati din radacina repository-ului).

  python proiecte/p23_webxr/make_assets.py

Interiorul Bisericii Negre din Brasov, simplificat: o biserica-hala gotica (trei nave de aceeasi inaltime) cu corul
la est, terminat cu o absida poligonala. Proportiile sunt aproximative (nu un releveu): hala 30 x 48 m, corul 13 m
latime, bolta la 21 m. Coordonatele: metri, Y in sus, X pe latime, altarul spre -Z (est), intrarea spre +Z (vest).

  podea.obj      pardoseala halei, a corului si a absidei (dale de piatra, textura podea.png se repeta)
  pereti.obj     zidurile, cu ferestrele gotice (arc frant) taiate in ele (tencuiala.png)
  bolta.obj      boltile in cruce ale celor 18 travee ale halei, ale corului si semicupola absidei (tencuiala.png)
  stalpi.obj     stalpii octogonali, bazele, capitelurile, nervurile boltilor si arcele (piatra.png)
  ferestre.obj   geamurile ferestrelor (vitraliu.png: ochiuri de geam in plumb, cu cateva culori)
  galerii.obj    galeriile (emporele) de pe navele laterale si de la vest, cu parapetele si coloanele (atlas)
  covoare.obj    covoarele anatoliene atarnate pe parapete (covoare.png, 6 modele generate)
  orga.obj       orga de pe galeria de vest (dulapul pictat si tuburile)
  banca.obj      o banca (4 m), instantiata; amvon.obj, cristelnita.obj, altar.obj, candelabru.obj
  carte.obj, sfesnic.obj   obiectele care se pot apuca (cartile de pe banci, sfesnicele de pe altar)
  panou_N.png    textele punctelor de interes (cu diacritice); puncte.txt: pozitia si titlul lor
  plasare.txt    pozitiile bancilor, candelabrelor si obiectelor: tip x y z rotatie_y
Sunetele se genereaza cu: python tools/sound_kit.py p23_webxr
"""

import math
import unicodedata
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"

# Dimensiunile (aceleasi constante in main.cpp)
HALL_X = 15.0            # hala: x in [-15, 15]
HALL_Z0, HALL_Z1 = -24.0, 24.0
PILLAR_X = 5.5           # randurile de stalpi
PILLAR_Z = [16.0, 8.0, 0.0, -8.0, -16.0]
CHOIR_X = 6.5            # corul: x in [-6.5, 6.5], z in [-42, -24], absida pana la -48.5
CHOIR_Z1 = -42.0
SPRING = 14.0            # nasterea boltilor
RISE = 7.0               # sageata boltilor (cheia la 21 m)
WALL_T = 1.2
GALLERY_Y = 6.0          # galeriile laterale
GALLERY_X = 11.5
WEST_GALLERY_Y = 7.0
WEST_GALLERY_Z = 19.0


def cell(i, j, n=4):
    e = 0.012
    return (i / n + e, j / n + e, (i + 1) / n - e, (j + 1) / n - e)


PLASTER, STONE, FLOOR, DARKWOOD = cell(0, 3), cell(1, 3), cell(2, 3), cell(3, 3)
PAINTED, TIN, GOLD, BRASS = cell(0, 2), cell(1, 2), cell(2, 2), cell(3, 2)
BRONZE, VELVET, PAINTING, BOOK = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
GLASS, DARKSTONE, WAX, IRON = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)


def box_px(i, j, size=128, n=4):
    return (i * size, (n - 1 - j) * size, i * size + size, (n - 1 - j) * size + size)


def font(size, bold=False):
    try:
        return ImageFont.truetype("DejaVuSerif-Bold.ttf" if bold else "DejaVuSans.ttf", size)
    except OSError:
        return ImageFont.load_default(size)


def speckle(d, box, base, amount, rng, count=900, size=2):
    x0, y0, x1, y1 = box
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=base)
    for _ in range(count):
        x, y = rng.randrange(x0, x1 - size), rng.randrange(y0, y1 - size)
        k = rng.uniform(-amount, amount)
        d.rectangle([x, y, x + size, y + size], fill=tuple(int(max(0, min(255, v + k))) for v in base))


# ---------------------------------------------------------------------------------------------
# Texturi


def textures():
    rng = random.Random(23)
    # atlasul obiectelor
    img = Image.new("RGB", (512, 512))
    d = ImageDraw.Draw(img)
    speckle(d, box_px(0, 3), (226, 220, 206), 8, rng)                        # tencuiala
    speckle(d, box_px(1, 3), (168, 150, 120), 18, rng, 1400)                 # gresie (stalpi)
    speckle(d, box_px(2, 3), (150, 142, 130), 14, rng)                       # dale
    for (i, j), base in (((3, 3), (70, 46, 30)), ((0, 2), (96, 62, 40))):
        x0, y0, x1, y1 = box_px(i, j)
        for y in range(y0, y1):
            k = 12 * math.sin(y * 0.8 + 2 * math.sin(y * 0.11)) + rng.uniform(-5, 5)
            d.line([x0, y, x1 - 1, y], fill=tuple(int(max(0, min(255, c + k))) for c in base))
    x0, y0, x1, y1 = box_px(0, 2)                                             # dulapul orgii: panouri pictate
    for k in range(3):
        d.rectangle([x0 + 8 + k * 40, y0 + 10, x0 + 40 + k * 40, y1 - 10], outline=(200, 160, 70), width=3)
        d.ellipse([x0 + 14 + k * 40, y0 + 50, x0 + 34 + k * 40, y0 + 78], fill=(60, 90, 120))
    x0, y0, x1, y1 = box_px(1, 2)                                             # cositor (tuburi): dungi verticale
    for x in range(x0, x1):
        v = int(170 + 50 * math.sin((x - x0) / 128 * math.pi * 4) ** 2)
        d.line([x, y0, x, y1 - 1], fill=(v, v, v + 6))
    speckle(d, box_px(2, 2), (210, 168, 70), 30, rng, 600)                   # aurit
    speckle(d, box_px(3, 2), (196, 150, 72), 20, rng, 400)                   # alama
    speckle(d, box_px(0, 1), (96, 74, 46), 22, rng, 600)                     # bronz
    speckle(d, box_px(1, 1), (120, 20, 26), 12, rng, 600)                    # catifea
    x0, y0, x1, y1 = box_px(2, 1)                                             # tabloul altarului
    for y in range(y0, y1):
        t = (y - y0) / 128
        d.line([x0, y, x1 - 1, y], fill=(int(40 + 140 * t), int(60 + 100 * t), int(110 - 30 * t)))
    d.ellipse([x0 + 44, y0 + 18, x0 + 84, y0 + 58], fill=(240, 210, 120))
    d.polygon([(x0 + 64, y0 + 50), (x0 + 30, y1 - 8), (x0 + 98, y1 - 8)], fill=(150, 40, 40))
    d.rectangle([x0 + 2, y0 + 2, x1 - 3, y1 - 3], outline=(210, 170, 70), width=4)
    x0, y0, x1, y1 = box_px(3, 1)                                             # coperta cartii
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=(60, 30, 22))
    d.rectangle([x0 + 10, y0 + 10, x1 - 11, y1 - 11], outline=(190, 150, 60), width=3)
    d.line([x0 + 64, y0 + 30, x0 + 64, y1 - 30], fill=(190, 150, 60), width=4)
    d.line([x0 + 44, y0 + 54, x0 + 84, y0 + 54], fill=(190, 150, 60), width=4)
    speckle(d, box_px(0, 0), (180, 200, 210), 10, rng, 200)                  # sticla
    speckle(d, box_px(1, 0), (60, 56, 52), 12, rng)                          # piatra innegrita
    speckle(d, box_px(2, 0), (236, 228, 205), 6, rng, 200)                   # ceara
    speckle(d, box_px(3, 0), (34, 32, 30), 8, rng, 300)                      # fier
    img.save(OUT / "atlas.png")

    # tencuiala (pereti, bolti): alb cald, cu pete fine
    img = Image.new("RGB", (256, 256), (222, 216, 202))
    d = ImageDraw.Draw(img)
    for _ in range(3000):
        x, y = rng.randrange(256), rng.randrange(256)
        k = rng.randrange(-10, 10)
        d.point((x, y), fill=(222 + k, 216 + k, 202 + k))
    img = img.filter(ImageFilter.GaussianBlur(0.8))
    img.save(OUT / "tencuiala.png")

    # piatra (stalpi, nervuri): blocuri de gresie cu rosturi
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    for row in range(8):
        y = row * 32
        off = 0 if row % 2 == 0 else 64
        for col in range(-1, 3):
            x = col * 128 + off
            b = rng.randrange(-14, 14)
            d.rectangle([x, y, x + 127, y + 31], fill=(172 + b, 154 + b, 124 + b))
            for _ in range(80):
                px, py = rng.randrange(x, x + 128), rng.randrange(y, y + 32)
                k = rng.randrange(-16, 16)
                d.point((px % 256, py), fill=(172 + b + k, 154 + b + k, 124 + b + k))
        d.line([0, y, 255, y], fill=(120, 110, 96), width=2)
        for col in range(-1, 3):
            d.line([(col * 128 + off) % 256, y, (col * 128 + off) % 256, y + 31], fill=(120, 110, 96), width=2)
    img.save(OUT / "piatra.png")

    # podeaua: dale mari, unele pietre funerare cu inscriptii sterse
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    for gy in range(4):
        for gx in range(4):
            b = rng.randrange(-16, 16)
            box = [gx * 64, gy * 64, gx * 64 + 63, gy * 64 + 63]
            d.rectangle(box, fill=(146 + b, 138 + b, 126 + b), outline=(96, 90, 82), width=2)
            for _ in range(60):
                px, py = rng.randrange(box[0], box[2]), rng.randrange(box[1], box[3])
                k = rng.randrange(-12, 12)
                d.point((px, py), fill=(146 + b + k, 138 + b + k, 126 + b + k))
    d.rectangle([66, 130, 125, 253], fill=(120, 114, 106), outline=(90, 84, 78), width=2)   # lespede funerara
    for k in range(6):
        d.line([74, 150 + k * 14, 116, 150 + k * 14], fill=(100, 94, 88), width=2)
    img.save(OUT / "podea.png")

    # vitraliul: ochiuri romboidale in plumb, sticla deschisa cu cateva culori; partea de sus colorata
    img = Image.new("RGB", (256, 512), (40, 40, 44))
    d = ImageDraw.Draw(img)
    s = 24
    for j in range(-1, 512 // s * 2 + 2):
        for i in range(-1, 256 // s + 2):
            cx = i * s + (s // 2 if j % 2 else 0)
            cy = j * s // 2
            r = rng.random()
            if cy < 140 and r < 0.6:
                c = rng.choice([(150, 40, 40), (40, 70, 150), (200, 170, 60), (60, 120, 70)])
            else:
                g = rng.randrange(196, 236)
                c = (g, g + 6, g + 2) if r > 0.08 else (210, 190, 120)
            d.polygon([(cx, cy - s // 2 + 2), (cx + s // 2 - 2, cy), (cx, cy + s // 2 - 2), (cx - s // 2 + 2, cy)], fill=c)
    for x in (0, 85, 170, 255):                                              # montantii de piatra
        d.rectangle([x - 4, 0, x + 4, 511], fill=(150, 140, 120))
    img.save(OUT / "vitraliu.png")


def carpet(d, box, rng, style):
    """Covor anatolian generat: bordura, camp, medalion romboidal si motive mici."""
    x0, y0, x1, y1 = box
    w, h = x1 - x0, y1 - y0
    palettes = [((150, 28, 30), (30, 40, 90), (220, 190, 120)), ((40, 50, 110), (160, 40, 36), (230, 200, 140)),
                ((170, 60, 30), (40, 80, 60), (235, 215, 160)), ((120, 24, 36), (200, 150, 60), (30, 30, 50)),
                ((60, 90, 70), (170, 40, 40), (230, 210, 150)), ((180, 120, 50), (90, 30, 30), (240, 225, 180))]
    field, accent, light = palettes[style % len(palettes)]
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=accent)
    d.rectangle([x0 + 6, y0 + 6, x1 - 7, y1 - 7], fill=light)
    d.rectangle([x0 + 22, y0 + 22, x1 - 23, y1 - 23], fill=accent)
    d.rectangle([x0 + 28, y0 + 28, x1 - 29, y1 - 29], fill=field)
    # motivele de pe bordura
    for k in range(0, h - 40, 18):
        for x in (x0 + 14, x1 - 15):
            d.polygon([(x, y0 + 20 + k), (x + 5, y0 + 26 + k), (x, y0 + 32 + k), (x - 5, y0 + 26 + k)], fill=field)
    for k in range(0, w - 40, 18):
        for y in (y0 + 14, y1 - 15):
            d.polygon([(x0 + 20 + k, y), (x0 + 26 + k, y + 5), (x0 + 32 + k, y), (x0 + 26 + k, y - 5)], fill=field)
    cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
    if style % 2 == 0:  # "Lotto" / medalion
        for r, c in ((90, accent), (70, light), (50, field), (30, accent), (12, light)):
            d.polygon([(cx, cy - r * 1.3), (cx + r * 0.8, cy), (cx, cy + r * 1.3), (cx - r * 0.8, cy)], fill=c)
    else:              # "Holbein": randuri de octogoane
        for gy in range(3):
            for gx in range(2):
                ox = x0 + 28 + (gx + 0.5) * (w - 56) / 2
                oy = y0 + 28 + (gy + 0.5) * (h - 56) / 3
                r = 26
                pts = [(ox + r * math.cos(a), oy + r * math.sin(a)) for a in [k * math.pi / 4 + math.pi / 8 for k in range(8)]]
                d.polygon(pts, fill=accent)
                d.polygon([(ox, oy - 14), (ox + 14, oy), (ox, oy + 14), (ox - 14, oy)], fill=light)
    for _ in range(40):
        x, y = rng.randrange(x0 + 32, x1 - 36), rng.randrange(y0 + 32, y1 - 36)
        d.rectangle([x, y, x + 3, y + 3], fill=light)


def carpets():
    rng = random.Random(77)
    img = Image.new("RGB", (768, 768))
    d = ImageDraw.Draw(img)
    for k in range(6):
        i, j = k % 3, k // 3
        carpet(d, (i * 256, j * 384, i * 256 + 256, j * 384 + 384), rng, k)
    img = img.filter(ImageFilter.SMOOTH)
    img.save(OUT / "covoare.png")


# Punctele de interes: (x, y, z), titlul, textul (cu diacritice, doar in texturi)
POINTS = [
    ((0.0, 3.4, 17.2), "Orga Buchholz",
     "Construită în 1839 de Carl August Buchholz din Berlin: aproape 4000 de tuburi și 4 claviaturi. "
     "Este una dintre cele mai mari orgi mecanice din sud-estul Europei; vara se țin aici concerte."),
    ((-9.0, 3.2, 4.0), "Covoarele anatoliene",
     "Peste o sută de covoare otomane din secolele XV–XVIII, dăruite bisericii de negustorii brașoveni "
     "care făceau comerț cu Orientul. Este cea mai mare colecție de acest fel din afara Turciei."),
    ((0.0, 2.3, 12.0), "Cristelnița de bronz",
     "Turnată în 1472, este unul dintre cele mai vechi obiecte ale bisericii. A supraviețuit "
     "Marelui Incendiu din 1689."),
    ((0.0, 2.2, -36.0), "Corul",
     "Partea cea mai veche a bisericii: construcția a început în jurul anului 1383, de la cor spre vest. "
     "Biserica-hală gotică, cu trei nave de aceeași înălțime, a fost terminată după aproape un secol."),
    ((8.5, 2.6, -4.0), "Numele bisericii",
     "În incendiul din 1689, care a distrus mare parte din Brașov, zidurile bisericii au fost înnegrite "
     "de fum. De atunci i se spune Biserica Neagră."),
]


def wrap(text, f, width, d):
    words, lines, line = text.split(), [], ""
    for w in words:
        t = (line + " " + w).strip()
        if d.textlength(t, font=f) > width:
            lines.append(line)
            line = w
        else:
            line = t
    lines.append(line)
    return lines


def panels():
    for k, (_, title, text) in enumerate(POINTS):
        img = Image.new("RGB", (768, 384), (34, 26, 20))
        d = ImageDraw.Draw(img)
        d.rectangle([8, 8, 759, 375], outline=(190, 150, 70), width=4)
        d.text((36, 26), title, font=font(46, True), fill=(236, 210, 140))
        d.line([36, 92, 732, 92], fill=(190, 150, 70), width=2)
        y = 112
        f = font(28)
        for line in wrap(text, f, 690, d):
            d.text((36, y), line, font=f, fill=(236, 230, 214))
            y += 38
        img.save(OUT / f"panou_{k}.png")
    lines = ["# x y z titlu - generat de make_assets.py (textele sunt in panou_N.png)"]
    for (x, y, z), title, _ in POINTS:
        lines.append(f"{x:.2f} {y:.2f} {z:.2f} {unicodedata.normalize('NFKD', title).encode('ascii', 'ignore').decode()}")
    (OUT / "puncte.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")


# ---------------------------------------------------------------------------------------------
# Geometrie


def quad(m, a, b, c, dd, n, uvs, region=(0, 0, 1, 1)):
    m._add([(a, n, uvs[0]), (b, n, uvs[1]), (c, n, uvs[2]), (dd, n, uvs[3])], [[0, 1, 2, 3]], (0, 0, 0), (0, 0, 0), region)


def arch_top(dx, half, spring):
    """Arcul frant (echilateral) al unei ferestre: inaltimea deasupra lui dx fata de centru."""
    r = 2 * half
    return spring + math.sqrt(max(r * r - (abs(dx) + half) ** 2, 0.0))


def wall(m, p0, p1, height, inward, windows, uv_scale=1 / 3):
    """Zid drept de la p0 la p1 (xz), gros WALL_T, fata interioara spre 'inward' (normala in xz).
    windows: lista de (pozitia centrului de-a lungul zidului, jumatatea latimii, pervazul, nasterea arcului)."""
    (x0, z0), (x1, z1) = p0, p1
    length = math.hypot(x1 - x0, z1 - z0)
    ux, uz = (x1 - x0) / length, (z1 - z0) / length
    nx, nz = inward
    breaks = {0.0, length}
    s = 0.0
    while s < length:
        breaks.add(s)
        s += 0.25
    for c, hw, _, _ in windows:
        for k in range(-8, 9):
            breaks.add(c + hw * k / 8)
    breaks = sorted(b for b in breaks if 0 <= b <= length)

    def pt(s, y, side):  # side 0 = fata interioara, 1 = exterioara
        off = 0.0 if side == 0 else -WALL_T
        return (x0 + ux * s + nx * off, y, z0 + uz * s + nz * off)

    for a, b in zip(breaks, breaks[1:]):
        mid = (a + b) / 2
        hole = None
        for c, hw, sill, spring in windows:
            if abs(mid - c) < hw:
                hole = (sill, arch_top(mid - c, hw, spring), arch_top(a - c, hw, spring), arch_top(b - c, hw, spring))
        spans = [(0.0, height)] if hole is None else [(0.0, hole[0]), (min(hole[2], hole[3]), height)]
        for side, n in ((0, (nx, 0, nz)), (1, (-nx, 0, -nz))):
            for y0, y1 in spans:
                ya0, yb0 = y0, y0
                if hole is not None and y0 > 0:  # marginea de sus a golului urmeaza arcul
                    ya0, yb0 = hole[2], hole[3]
                pa, pb, pc, pd = pt(a, ya0, side), pt(b, yb0, side), pt(b, y1, side), pt(a, y1, side)
                uvs = [(a * uv_scale, ya0 * uv_scale), (b * uv_scale, yb0 * uv_scale), (b * uv_scale, y1 * uv_scale),
                       (a * uv_scale, y1 * uv_scale)]
                if side == 1:
                    quad(m, pa, pb, pc, pd, n, uvs)
                else:
                    quad(m, pb, pa, pd, pc, n, [uvs[1], uvs[0], uvs[3], uvs[2]])
        if hole is not None:  # glafurile: jos (pervazul) si sus (arcul)
            sill, _, ta, tb = hole
            quad(m, pt(a, sill, 1), pt(b, sill, 1), pt(b, sill, 0), pt(a, sill, 0), (0, 1, 0),
                 [(a * uv_scale, 0), (b * uv_scale, 0), (b * uv_scale, WALL_T * uv_scale), (a * uv_scale, WALL_T * uv_scale)])
            quad(m, pt(a, ta, 0), pt(b, tb, 0), pt(b, tb, 1), pt(a, ta, 1), (0, -1, 0),
                 [(a * uv_scale, 0), (b * uv_scale, 0), (b * uv_scale, WALL_T * uv_scale), (a * uv_scale, WALL_T * uv_scale)])
    for c, hw, sill, spring in windows:  # glafurile laterale
        for side_s, sign in ((c - hw, 1), (c + hw, -1)):
            top = arch_top(hw * 0.999, hw, spring)
            n = (ux * sign, 0, uz * sign)
            a0, a1 = pt(side_s, sill, 0), pt(side_s, sill, 1)
            b0, b1 = pt(side_s, top, 0), pt(side_s, top, 1)
            if sign > 0:
                quad(m, a1, a0, b0, b1, n, [(0, 0), (0.4, 0), (0.4, 1), (0, 1)])
            else:
                quad(m, a0, a1, b1, b0, n, [(0, 0), (0.4, 0), (0.4, 1), (0, 1)])


def window_glass(g, p0, p1, inward, windows):
    (x0, z0), (x1, z1) = p0, p1
    length = math.hypot(x1 - x0, z1 - z0)
    ux, uz = (x1 - x0) / length, (z1 - z0) / length
    nx, nz = inward
    off = -WALL_T * 0.5
    for c, hw, sill, spring in windows:
        top = spring + math.sqrt(3) * hw
        verts, faces = [], []
        steps = 12
        for k in range(steps + 1):
            dx = -hw + 2 * hw * k / steps
            yt = arch_top(dx, hw, spring)
            for y in (sill, yt):
                p = (x0 + ux * (c + dx) + nx * off, y, z0 + uz * (c + dx) + nz * off)
                verts.append((p, (nx, 0, nz), ((dx + hw) / (2 * hw), (y - sill) / (top - sill))))
        for k in range(steps):
            a = 2 * k
            faces.append([a, a + 1, a + 3, a + 2])
        g._add(verts, faces, (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))


def octagon_pillar(m, x, z, r, y0, y1, uv_scale=1 / 1.5):
    verts, faces = [], []
    for k in range(9):
        a = 2 * math.pi * (k + 0.5) / 8
        for y in (y0, y1):
            verts.append(((x + math.cos(a) * r, y, z + math.sin(a) * r), (math.cos(a), 0, math.sin(a)),
                          (k * 2 * math.pi * r / 8 * uv_scale, y * uv_scale)))
    for k in range(8):
        a = 2 * k
        faces.append([a, a + 1, a + 3, a + 2])
    m._add(verts, faces, (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))


def vault_bay(m, cx, cz, ax, az, rise=RISE, n=18, uv_scale=1 / 3):
    """Bolta in cruce peste o travee dreptunghiulara: tavanul = max dintre doua bolti semicilindrice."""
    verts, faces = [], []

    def h(u, v):
        return SPRING + rise * max(math.sqrt(max(1 - u * u, 0)), math.sqrt(max(1 - v * v, 0)))

    for j in range(n + 1):
        v = -1 + 2 * j / n
        for i in range(n + 1):
            u = -1 + 2 * i / n
            x, z = cx + u * ax, cz + v * az
            y = h(u, v)
            e = 1e-3
            dhx = (h(min(u + e, 1), v) - h(max(u - e, -1), v)) / (2 * e * ax)
            dhz = (h(u, min(v + e, 1)) - h(u, max(v - e, -1))) / (2 * e * az)
            verts.append(((x, y, z), (dhx, -1, dhz), (x * uv_scale, z * uv_scale)))
    for j in range(n):
        for i in range(n):
            a = j * (n + 1) + i
            b = a + n + 1
            faces.append([a, a + 1, b + 1, b])
    m._add(verts, faces, (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))
    return h


def rib(m, pts, w=0.28, d=0.32):
    """Nervura: lant de cutii intre punctele date."""
    for a, b in zip(pts, pts[1:]):
        c = tuple((a[i] + b[i]) / 2 for i in range(3))
        dx, dy, dz = (b[i] - a[i] for i in range(3))
        length = math.sqrt(dx * dx + dy * dy + dz * dz)
        yaw = math.degrees(math.atan2(dx, dz))
        pitch = math.degrees(math.atan2(dy, math.hypot(dx, dz)))
        m.box(c, (w, d, length * 1.02), (-pitch, yaw, 0), (0, 0, 1, 1))


def building():
    walls, vault, stone, glass, floor = Model(), Model(), Model(), Model(), Model()

    # pardoseala: hala + cor + absida (uv = lumea / 2)
    def floor_quad(x0, z0, x1, z1):
        quad(floor, (x0, 0, z1), (x1, 0, z1), (x1, 0, z0), (x0, 0, z0), (0, 1, 0),
             [(x0 / 2, z1 / 2), (x1 / 2, z1 / 2), (x1 / 2, z0 / 2), (x0 / 2, z0 / 2)])
    floor_quad(-HALL_X, HALL_Z0, HALL_X, HALL_Z1)
    floor_quad(-CHOIR_X, CHOIR_Z1, CHOIR_X, HALL_Z0)
    apse = apse_points()
    verts = [((0, 0, CHOIR_Z1), (0, 1, 0), (0, CHOIR_Z1 / 2))] + [((x, 0, z), (0, 1, 0), (x / 2, z / 2)) for x, z in apse]
    faces = [[0, k + 2, k + 1] for k in range(len(apse) - 1)]
    floor._add(verts, faces, (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))

    H = 22.0
    bays = [20.0, 12.0, 4.0, -4.0, -12.0, -20.0]
    # zidurile lungi ale halei (cu cate o fereastra pe travee), vestul fara ferestre, estul cu arcul corului
    hall_win = [(HALL_Z1 - z, 1.6, 7.6, 13.0) for z in bays]
    wall(walls, (HALL_X, HALL_Z1), (HALL_X, HALL_Z0), H, (-1, 0), hall_win)
    wall(walls, (-HALL_X, HALL_Z0), (-HALL_X, HALL_Z1), H, (1, 0), [(z - HALL_Z0, 1.6, 7.6, 13.0) for z in bays])
    window_glass(glass, (HALL_X, HALL_Z1), (HALL_X, HALL_Z0), (-1, 0), hall_win)
    window_glass(glass, (-HALL_X, HALL_Z0), (-HALL_X, HALL_Z1), (1, 0), [(z - HALL_Z0, 1.6, 7.6, 13.0) for z in bays])
    wall(walls, (-HALL_X, HALL_Z1), (HALL_X, HALL_Z1), H, (0, -1), [])
    wall(walls, (HALL_X, HALL_Z0), (CHOIR_X, HALL_Z0), H, (0, 1), [])
    wall(walls, (-CHOIR_X, HALL_Z0), (-HALL_X, HALL_Z0), H, (0, 1), [])
    # deasupra arcului de triumf (spre cor)
    quad(walls, (-CHOIR_X, SPRING + RISE, HALL_Z0), (CHOIR_X, SPRING + RISE, HALL_Z0), (CHOIR_X, H, HALL_Z0),
         (-CHOIR_X, H, HALL_Z0), (0, 0, 1), [(0, 0), (4, 0), (4, 0.5), (0, 0.5)])
    # corul
    choir_bays = [-27.0, -33.0, -39.0]
    cw = [(HALL_Z0 - z, 1.2, 5.0, 15.0) for z in choir_bays]
    wall(walls, (CHOIR_X, HALL_Z0), (CHOIR_X, CHOIR_Z1), H, (-1, 0), cw)
    window_glass(glass, (CHOIR_X, HALL_Z0), (CHOIR_X, CHOIR_Z1), (-1, 0), cw)
    cw2 = [(z - CHOIR_Z1, 1.2, 5.0, 15.0) for z in choir_bays]
    wall(walls, (-CHOIR_X, CHOIR_Z1), (-CHOIR_X, HALL_Z0), H, (1, 0), cw2)
    window_glass(glass, (-CHOIR_X, CHOIR_Z1), (-CHOIR_X, HALL_Z0), (1, 0), cw2)
    for a, b in zip(apse, apse[1:]):  # absida: 5 laturi cu ferestre
        length = math.hypot(b[0] - a[0], b[1] - a[1])
        mx, mz = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
        n = (-mx, -(mz - CHOIR_Z1))
        ln = math.hypot(*n)
        n = (n[0] / ln, n[1] / ln)
        win = [(length / 2, 1.0, 5.0, 15.0)]
        wall(walls, b, a, H, n, win)
        window_glass(glass, b, a, n, win)

    # bolțile halei: 3 nave x 6 travee
    for cx, ax in ((-(HALL_X + PILLAR_X) / 2, (HALL_X - PILLAR_X) / 2), (0.0, PILLAR_X), ((HALL_X + PILLAR_X) / 2, (HALL_X - PILLAR_X) / 2)):
        for cz in bays:
            vault_bay(vault, cx, cz, ax, 4.0)
            # nervurile diagonale
            pts1 = [(cx + t * ax, SPRING + RISE * math.sqrt(max(1 - t * t, 0)) - 0.15, cz + t * 4.0) for t in [k / 10 - 1 for k in range(21)]]
            pts2 = [(cx + t * ax, SPRING + RISE * math.sqrt(max(1 - t * t, 0)) - 0.15, cz - t * 4.0) for t in [k / 10 - 1 for k in range(21)]]
            rib(stone, pts1)
            rib(stone, pts2)
    # arcele dintre travee (pe randurile de stalpi) si dintre nave
    for z in [HALL_Z1 - 8 * k for k in range(7)]:
        for cx, ax in ((-(HALL_X + PILLAR_X) / 2, (HALL_X - PILLAR_X) / 2), (0.0, PILLAR_X), ((HALL_X + PILLAR_X) / 2, (HALL_X - PILLAR_X) / 2)):
            pts = [(cx + t * ax, SPRING + RISE * math.sqrt(max(1 - t * t, 0)) - 0.2, z) for t in [k / 12 - 1 for k in range(25)]]
            rib(stone, pts, 0.45, 0.5)
    for x in (-PILLAR_X, PILLAR_X):
        for cz in bays:
            pts = [(x, SPRING + RISE * math.sqrt(max(1 - t * t, 0)) - 0.2, cz + t * 4.0) for t in [k / 12 - 1 for k in range(25)]]
            rib(stone, pts, 0.5, 0.5)
    # corul: 3 travee si semicupola absidei
    for cz in choir_bays:
        vault_bay(vault, 0.0, cz, CHOIR_X, 3.0)
        for sgn in (1, -1):
            rib(stone, [(t * CHOIR_X, SPRING + RISE * math.sqrt(max(1 - t * t, 0)) - 0.15, cz + sgn * t * 3.0) for t in [k / 10 - 1 for k in range(21)]])
    for z in (-24.0, -30.0, -36.0, -42.0):
        rib(stone, [(t * CHOIR_X, SPRING + RISE * math.sqrt(max(1 - t * t, 0)) - 0.2, z) for t in [k / 12 - 1 for k in range(25)]], 0.45, 0.5)
    verts, faces = [], []
    rings = 10
    for k, (x, z) in enumerate(apse):
        for j in range(rings + 1):
            t = j / rings
            px, pz = x * (1 - t), CHOIR_Z1 + (z - CHOIR_Z1) * (1 - t)
            y = SPRING + RISE * math.sqrt(max(1 - (1 - t) ** 2, 0))
            verts.append(((px, y, pz), (-px * 0.1, -1, -(pz - CHOIR_Z1) * 0.1), (px / 3, pz / 3)))
    for k in range(len(apse) - 1):
        for j in range(rings):
            a = k * (rings + 1) + j
            b = a + rings + 1
            faces.append([a, b, b + 1, a + 1])
    vault._add(verts, faces, (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))
    for x, z in apse:
        rib(stone, [(x * (1 - t), SPRING + RISE * math.sqrt(max(1 - (1 - t) ** 2, 0)) - 0.15, CHOIR_Z1 + (z - CHOIR_Z1) * (1 - t)) for t in [k / 12 for k in range(13)]])

    # stalpii octogonali (cu baza si capitel) si semistalpii de pe ziduri
    for z in PILLAR_Z:
        for x in (-PILLAR_X, PILLAR_X):
            octagon_pillar(stone, x, z, 1.15, 0.0, 0.7)
            octagon_pillar(stone, x, z, 0.85, 0.7, SPRING)
            octagon_pillar(stone, x, z, 1.05, SPRING - 0.5, SPRING)
    for z in [HALL_Z1 - 8 * k for k in range(7)]:
        for x in (-HALL_X + 0.35, HALL_X - 0.35):
            octagon_pillar(stone, x, z, 0.45, 0.0, SPRING)
    for z in (-30.0, -36.0, -42.0):
        for x in (-CHOIR_X + 0.3, CHOIR_X - 0.3):
            octagon_pillar(stone, x, z, 0.35, 0.0, SPRING)

    floor.save(OUT / "podea.obj", "pardoseala")
    walls.save(OUT / "pereti.obj", "zidurile cu ferestre")
    vault.save(OUT / "bolta.obj", "boltile")
    stone.save(OUT / "stalpi.obj", "stalpii si nervurile")
    glass.save(OUT / "ferestre.obj", "geamurile")


def apse_points():
    """Absida: semicerc din 5 laturi spre est (-Z), cu centrul la (0, CHOIR_Z1) si raza CHOIR_X."""
    return [(CHOIR_X * math.cos(math.radians(180 - 36 * k)), CHOIR_Z1 - CHOIR_X * math.sin(math.radians(180 - 36 * k)))
            for k in range(6)]


def galleries():
    m = Model()
    for sgn in (-1, 1):
        xi, xo = sgn * GALLERY_X, sgn * HALL_X
        x0, x1 = min(xi, xo), max(xi, xo)
        m.box(((x0 + x1) / 2, GALLERY_Y - 0.2, 0.0), (x1 - x0, 0.4, 46.0), region=DARKWOOD)
        m.box((xi, GALLERY_Y + 0.55, 0.0), (0.12, 1.1, 46.0), region=PAINTED)          # parapetul
        m.box((xi, GALLERY_Y + 1.12, 0.0), (0.25, 0.08, 46.2), region=DARKWOOD)
        for z in range(-22, 23, 4):
            m.cylinder((xi, GALLERY_Y / 2 - 0.2, float(z)), 0.2, GALLERY_Y - 0.4, segments=10, region=DARKWOOD)
    m.box((0.0, WEST_GALLERY_Y - 0.2, (WEST_GALLERY_Z + HALL_Z1) / 2), (2 * HALL_X, 0.4, HALL_Z1 - WEST_GALLERY_Z), region=DARKWOOD)
    m.box((0.0, WEST_GALLERY_Y + 0.55, WEST_GALLERY_Z), (2 * GALLERY_X, 1.1, 0.12), region=PAINTED)
    m.box((0.0, WEST_GALLERY_Y + 1.12, WEST_GALLERY_Z), (2 * GALLERY_X + 0.2, 0.08, 0.25), region=DARKWOOD)
    for x in range(-10, 11, 4):
        m.cylinder((float(x), WEST_GALLERY_Y / 2 - 0.2, WEST_GALLERY_Z), 0.22, WEST_GALLERY_Y - 0.4, segments=10, region=DARKWOOD)
    # scarile spre galerii (doar decor)
    for sgn in (-1, 1):
        for k in range(12):
            m.box((sgn * 13.2, 0.25 + k * 0.5, 23.0 - k * 0.45), (1.6, 0.5, 0.45), region=DARKWOOD)
    m.save(OUT / "galerii.obj", "galeriile")

    # covoarele: pe parapetele laterale (spre nava) si pe cel de vest
    c = Model()
    rng = random.Random(5)
    k = 0
    for sgn in (-1, 1):
        z = 21.0
        while z > -21.0:
            w, h = rng.uniform(1.6, 2.1), rng.uniform(1.0, 1.25)
            i, j = k % 3, k // 3 % 2
            u0, v0, u1, v1 = i / 3, 1 - (j + 1) / 2, (i + 1) / 3, 1 - j / 2
            x = sgn * (GALLERY_X - 0.08)
            top = GALLERY_Y + 1.05
            nx = -sgn
            verts = [((x, top - w, z - h / 2), (nx, 0, 0), (u0, v0)), ((x, top - w, z + h / 2), (nx, 0, 0), (u1, v0)),
                     ((x, top, z + h / 2), (nx, 0, 0), (u1, v1)), ((x, top, z - h / 2), (nx, 0, 0), (u0, v1))]
            c._add(verts, [[0, 1, 2, 3] if sgn > 0 else [3, 2, 1, 0]], (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))
            z -= h + rng.uniform(0.6, 1.4)
            k += 1
    x = -9.5
    while x < 9.5:
        w, h = rng.uniform(1.4, 1.8), rng.uniform(1.0, 1.2)
        i, j = k % 3, k // 3 % 2
        u0, v0, u1, v1 = i / 3, 1 - (j + 1) / 2, (i + 1) / 3, 1 - j / 2
        zc, top = WEST_GALLERY_Z - 0.08, WEST_GALLERY_Y + 1.05
        verts = [((x, top - w, zc), (0, 0, -1), (u0, v0)), ((x + h, top - w, zc), (0, 0, -1), (u1, v0)),
                 ((x + h, top, zc), (0, 0, -1), (u1, v1)), ((x, top, zc), (0, 0, -1), (u0, v1))]
        c._add(verts, [[3, 2, 1, 0]], (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))
        x += h + 1.6
        k += 1
    c.save(OUT / "covoare.obj", "covoarele")


def organ():
    m = Model()
    z0 = 21.0
    m.box((0, WEST_GALLERY_Y + 1.5, z0 + 1.5), (10.0, 3.0, 3.0), region=PAINTED)       # baza dulapului
    m.box((0, WEST_GALLERY_Y + 6.0, z0 + 2.4), (10.0, 6.0, 1.2), region=PAINTED)       # spatele
    for cx, w, top in ((-4.0, 2.0, 9.5), (-1.8, 1.8, 8.0), (0.0, 2.4, 10.5), (1.8, 1.8, 8.0), (4.0, 2.0, 9.5)):
        y_top = WEST_GALLERY_Y + top
        m.box((cx, WEST_GALLERY_Y + 3.2, z0 + 1.2), (w, 0.4, 1.0), region=GOLD)       # consola turnului
        m.box((cx, y_top + 0.25, z0 + 1.3), (w + 0.3, 0.5, 1.2), region=GOLD)          # cornisa
        m.cone((cx, y_top + 0.9, z0 + 1.3), w * 0.45, 0.8, segments=4, region=GOLD)
        n = max(5, int(w / 0.32))
        for k in range(n):
            x = cx - w / 2 + (k + 0.5) * w / n
            length = (top - 3.6) * (0.75 + 0.25 * math.cos((k - n / 2) / n * math.pi))
            m.cylinder((x, WEST_GALLERY_Y + 3.4 + length / 2, z0 + 1.0), w / n * 0.42, length, segments=10, region=TIN)
            m.cone((x, WEST_GALLERY_Y + 3.4 - 0.15, z0 + 1.0), w / n * 0.42, 0.3, segments=10, rot=(180, 0, 0), region=TIN)
    # consola organistului (spre balustrada)
    m.box((0, WEST_GALLERY_Y + 0.6, WEST_GALLERY_Z + 1.2), (2.0, 1.2, 0.8), region=DARKWOOD)
    m.save(OUT / "orga.obj", "orga")


def furniture():
    m = Model()                                                                      # banca: 4 m, spre -Z
    m.box((0, 0.45, 0), (4.0, 0.06, 0.42), region=DARKWOOD)
    m.box((0, 0.85, 0.22), (4.0, 0.7, 0.05), (10, 0, 0), DARKWOOD)
    m.box((0, 0.7, -0.5), (4.0, 0.2, 0.04), region=DARKWOOD)                          # pupitrul bancii din fata
    for x in (-1.98, 0.0, 1.98):
        m.box((x, 0.5, 0.0), (0.06, 1.0, 0.55), region=DARKWOOD)
    m.save(OUT / "banca.obj", "banca")

    m = Model()                                                                      # amvonul, pe un stalp
    m.cylinder((0, 3.0, 0), 0.9, 1.1, segments=6, region=PAINTED)
    m.cylinder((0, 2.35, 0), 0.9, 0.2, segments=6, radius_end=0.92, region=GOLD)
    m.cylinder((0, 1.9, 0), 0.25, 0.8, segments=6, radius_end=0.85, region=PAINTED)
    m.cylinder((0, 3.6, 0), 0.95, 0.1, segments=6, region=GOLD)
    m.cylinder((0, 6.4, 0.3), 1.1, 0.25, segments=6, region=PAINTED)                  # baldachinul
    m.cone((0, 6.9, 0.3), 0.9, 0.8, segments=6, region=GOLD)
    for k in range(7):
        m.box((1.1 + k * 0.32, 0.25 + k * 0.36, 0.9), (0.35, 0.12, 0.8), region=DARKWOOD)
    m.save(OUT / "amvon.obj", "amvonul")

    m = Model()                                                                      # cristelnita de bronz
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2
        m.cylinder((math.cos(a) * 0.35, 0.35, math.sin(a) * 0.35), 0.08, 0.7, segments=8, region=BRONZE)
    m.cylinder((0, 0.78, 0), 0.2, 0.2, segments=16, radius_end=0.45, region=BRONZE)
    m.cylinder((0, 1.05, 0), 0.45, 0.35, segments=20, radius_end=0.55, region=BRONZE)
    m.cylinder((0, 1.24, 0), 0.57, 0.05, segments=20, region=BRONZE)
    m.save(OUT / "cristelnita.obj", "cristelnita")

    m = Model()                                                                      # altarul si retablul
    m.box((0, 0.15, 0), (4.0, 0.3, 2.4), region=STONE)
    m.box((0, 0.8, 0), (3.0, 1.0, 1.4), region=STONE)
    m.box((0, 1.33, 0), (3.2, 0.06, 1.5), region=VELVET)
    m.box((0, 3.6, -0.6), (3.0, 4.2, 0.2), region=GOLD)                             # retablul, in spatele altarului
    m.box((0, 3.4, -0.48), (2.2, 2.8, 0.05), region=PAINTING)
    for x in (-1.4, 1.4):
        m.cylinder((x, 3.5, -0.45), 0.12, 4.0, segments=10, region=GOLD)
    m.cone((0, 6.2, -0.6), 1.2, 1.0, segments=4, region=GOLD)
    m.save(OUT / "altar.obj", "altarul")

    m = Model()                                                                      # candelabru (y = 0 la carlig)
    m.cylinder((0, -1.5, 0), 0.015, 3.0, segments=6, region=IRON)
    m.ellipsoid((0, -3.2, 0), (0.25, 0.35, 0.25), 12, 8, region=BRASS)
    for ring, (r, y) in enumerate(((0.9, -3.4), (0.55, -2.9))):
        n = 8 if ring == 0 else 6
        for k in range(n):
            a = 2 * math.pi * (k + 0.5 * ring) / n
            x, z = math.cos(a) * r, math.sin(a) * r
            m.box((x / 2, y, z / 2), (0.04, 0.04, r), (0, -math.degrees(a) + 90, 0), BRASS)
            m.cylinder((x, y + 0.03, z), 0.07, 0.04, segments=8, region=BRASS)
            m.cylinder((x, y + 0.15, z), 0.022, 0.2, segments=6, region=WAX)
    m.save(OUT / "candelabru.obj", "candelabru")

    m = Model()                                                                      # cartea (apucabila)
    m.box((0, 0.02, 0), (0.17, 0.04, 0.24), region=BOOK)
    m.save(OUT / "carte.obj", "carte")
    m = Model()                                                                      # sfesnicul (apucabil)
    m.cylinder((0, 0.02, 0), 0.09, 0.04, segments=12, region=BRASS)
    m.cylinder((0, 0.2, 0), 0.025, 0.36, segments=8, region=BRASS)
    m.cylinder((0, 0.39, 0), 0.06, 0.03, segments=12, region=BRASS)
    m.cylinder((0, 0.52, 0), 0.025, 0.24, segments=8, region=WAX)
    m.save(OUT / "sfesnic.obj", "sfesnic")


def placements():
    lines = ["# tip x y z rotatie_y - generat de make_assets.py"]
    rng = random.Random(4)
    for z in [13.0 - 1.1 * k for k in range(22)]:
        if abs(z - 0.0) < 0.8 or abs(z - 8.0) < 0.8 or abs(z + 8.0) < 0.8:
            continue  # culoarele dintre stalpi
        for x in (-2.8, 2.8):
            if x < 0 and -3.4 < z < 1.4:
                continue  # amvonul
            lines.append(f"banca {x:.2f} 0 {z:.2f} 0")
        for x in (-9.0, 9.0):
            if z < 11:
                lines.append(f"banca {x:.2f} 0 {z:.2f} 0")
    for z in (12.0, 2.0, -8.0 + 2.0, -14.0):
        lines.append(f"candelabru 0 {SPRING + RISE - 0.3:.2f} {z:.2f} 0")
    lines.append(f"candelabru 0 {SPRING + RISE - 0.3:.2f} -33.0 0")
    for x in (-10.25, 10.25):                                                       # navele laterale
        for z in (4.0, -12.0):
            lines.append(f"candelabru {x:.2f} {SPRING + RISE - 0.3:.2f} {z:.2f} 0")
    lines.append(f"amvon {-PILLAR_X + 1.0:.2f} 0 4.0 90")
    lines.append("cristelnita 0 0 12.0 0")
    lines.append("altar 0 0 -44.5 0")
    # obiectele care se pot apuca: carti pe pupitrele bancilor, sfesnice pe altar
    for k in range(6):
        x = rng.choice((-2.8, 2.8)) + rng.uniform(-1.4, 1.4)
        z = [11.9, 9.7, 6.4, 4.2, -2.4, -4.6][k] - 0.5
        lines.append(f"carte {x:.2f} 0.80 {z:.2f} {rng.uniform(-30, 30):.1f}")
    for x in (-1.1, 1.1):
        lines.append(f"sfesnic {x:.2f} 1.36 -44.5 0")
    (OUT / "plasare.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    carpets()
    panels()
    building()
    galleries()
    organ()
    furniture()
    placements()


if __name__ == "__main__":
    main()
