#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 16 in assets/ (rulati din radacina repository-ului).

  python proiecte/p16_pompei/make_assets.py

Modele proprii, low-poly (originea la baza; fata spre -Z = nord):
  coloana.obj (coloana dorica, 6 m), coloana_cazuta.obj (tamburi cazuti), templu.obj (podiumul, scara, cella,
  frontonul; coloanele porticului sunt instante), templu_acoperis.obj, casa.obj + casa_acoperis.obj (domus
  12 x 16 m cu atrium), taberna.obj + taberna_acoperis.obj (sir de pravalii 10 x 8 m), bazilica.obj +
  bazilica_acoperis.obj, arc.obj (arcul de triumf), fantana.obj, taraba.obj (rama tarabei; panza e o grila
  animata in cod), cadran.obj (ceasul solar: soclul si cadranul) + gnomon.obj, statuie.obj, amfora.obj
Texturi: pompei79.png si pompei_azi.png (acelasi atlas 4 x 4, proaspat in anul 79 / ruina azi), pavaj.png
(bazalt), travertin.png (dalele forumului), panza.png (dungi), cadran.png (liniile orelor pentru 40.75 N).
Sunetele se genereaza cu: python tools/sound_kit.py p16_pompei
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
LATITUDE = 40.75  # Pompei


def cell(i: int, j: int):
    e = 0.01
    return (i / 4 + e, j / 4 + e, (i + 1) / 4 - e, (j + 1) / 4 - e)


RED, YELLOW, WHITE, ROOF = cell(0, 3), cell(1, 3), cell(2, 3), cell(3, 3)
TUFF, MARBLE, BRICK, WOOD = cell(0, 2), cell(1, 2), cell(2, 2), cell(3, 2)
DARK, BRONZE, MOSAIC, FRESCO = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
BASALT, TERRACOTTA, PLASTER, STEP = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)


def noise_fill(d, box, base, amount, rng, step=2):
    x0, y0, x1, y1 = box
    for y in range(y0, y1, step):
        for x in range(x0, x1, step):
            c = rng.randint(-amount, amount)
            d.rectangle([x, y, x + step - 1, y + step - 1], fill=tuple(max(0, min(255, v + c)) for v in base))


def atlas(ruin: bool) -> Image.Image:
    """Atlasul 4 x 4 (64 px pe celula). ruin=True: culorile sterse, tencuiala cazuta, pete de muschi."""
    rng = random.Random(16)
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)

    def box(i, j):
        return (i * 64, (3 - j) * 64, i * 64 + 64, (3 - j) * 64 + 64)

    def wall(b, color, dado):
        x0, y0, x1, y1 = b
        noise_fill(d, b, color, 8, rng, 4)
        d.rectangle([x0, y1 - 18, x1, y1], fill=dado)          # soclul inchis (partea de jos a peretelui)
        d.line([x0, y1 - 19, x1, y1 - 19], fill=(240, 230, 200), width=2)
        for x in range(x0 + 8, x1, 20):                          # panourile pictate
            d.rectangle([x, y0 + 10, x + 12, y1 - 26], outline=(250, 240, 210))

    wall(box(0, 3), (150, 38, 30), (40, 30, 28))      # rosu pompeian
    wall(box(1, 3), (205, 160, 60), (90, 40, 30))     # galben
    wall(box(2, 3), (232, 226, 210), (150, 40, 30))   # alb
    x0, y0, x1, y1 = box(3, 3)
    for y in range(y0, y1, 8):                         # tigle (tegulae si imbrices)
        d.rectangle([x0, y, x1, y + 7], fill=(176, 84, 50))
        for x in range(x0 + (y // 8 % 2) * 5, x1, 10):
            d.line([x, y, x, y + 7], fill=(130, 58, 36), width=2)
    noise_fill(d, box(0, 2), (186, 168, 128), 14, rng, 4)   # tuf
    x0, y0, x1, y1 = box(0, 2)
    for y in range(y0, y1, 16):
        d.line([x0, y, x1, y], fill=(140, 124, 92))
        for x in range(x0 + (y // 16 % 2) * 12, x1, 24):
            d.line([x, y, x, y + 16], fill=(140, 124, 92))
    noise_fill(d, box(1, 2), (236, 232, 222), 6, rng, 4)    # marmura
    x0, y0, x1, y1 = box(1, 2)
    for k in range(5):
        d.line([x0 + rng.randint(0, 64), y0, x0 + rng.randint(0, 64), y1], fill=(205, 200, 196))
    x0, y0, x1, y1 = box(2, 2)                               # caramida (opus latericium)
    for y in range(y0, y1, 6):
        d.rectangle([x0, y, x1, y + 5], fill=(160, 80, 54))
        d.line([x0, y + 5, x1, y + 5], fill=(200, 190, 170))
        for x in range(x0 + (y // 6 % 2) * 8, x1, 16):
            d.line([x, y, x, y + 5], fill=(200, 190, 170))
    noise_fill(d, box(3, 2), (122, 86, 52), 8, rng)          # lemn
    d.rectangle(box(0, 1), fill=(30, 26, 24))                # intunecat (usi)
    noise_fill(d, box(1, 1), (150, 110, 50), 10, rng)        # bronz
    x0, y0, x1, y1 = box(2, 1)                               # mozaic alb-negru
    for y in range(y0, y1, 4):
        for x in range(x0, x1, 4):
            dark = ((x - x0) // 16 + (y - y0) // 16) % 2 == 0 and (x - x0) % 16 < 12 and (y - y0) % 16 < 12
            c = (40, 40, 40) if dark else (226, 222, 210)
            d.rectangle([x, y, x + 2, y + 2], fill=c)
    x0, y0, x1, y1 = box(3, 1)                               # fresca: banda cu motive
    d.rectangle(box(3, 1), fill=(40, 30, 30))
    for x in range(x0, x1, 16):
        d.ellipse([x + 2, y0 + 20, x + 14, y0 + 32], fill=(180, 140, 60))
        d.line([x, y0 + 46, x + 16, y0 + 46], fill=(150, 38, 30), width=3)
    noise_fill(d, box(0, 0), (70, 70, 74), 12, rng, 4)       # bazalt
    noise_fill(d, box(1, 0), (190, 100, 60), 10, rng)        # teracota
    noise_fill(d, box(2, 0), (220, 210, 190), 8, rng, 4)     # tencuiala simpla
    noise_fill(d, box(3, 0), (200, 192, 176), 8, rng, 4)     # treptele
    if not ruin:
        return img
    # azi: decolorat, tencuiala cazuta (se vede caramida), muschi si pete
    img = Image.blend(img, Image.new("RGB", img.size, (170, 160, 140)), 0.35)
    d = ImageDraw.Draw(img)
    brick = img.crop(box(2, 2))
    for i, j in ((0, 3), (1, 3), (2, 3), (2, 0)):
        x0, y0, x1, y1 = box(i, j)
        for k in range(5):
            w, h = rng.randint(10, 30), rng.randint(8, 24)
            x, y = rng.randint(x0, x1 - w), rng.randint(y0, y1 - h)
            img.paste(brick.crop((0, 0, w, h)), (x, y))
    stains = Image.new("RGB", img.size, (118, 122, 96))  # pete de muschi si de umezeala, estompate
    mask = Image.new("L", img.size, 0)
    dm = ImageDraw.Draw(mask)
    for k in range(140):
        x, y = rng.randint(0, 255), rng.randint(0, 255)
        r = rng.randint(1, 3)
        dm.ellipse([x - r, y - r, x + r, y + r], fill=rng.randint(60, 120))
    img = Image.composite(stains, img, mask.filter(ImageFilter.GaussianBlur(1.2)))
    return img.filter(ImageFilter.GaussianBlur(0.4))


def textures() -> None:
    atlas(False).save(OUT / "pompei79.png")
    atlas(True).save(OUT / "pompei_azi.png")
    rng = random.Random(7)
    # bazalt: pietre poligonale (diagrama Voronoi aproximata pe o grila)
    img = Image.new("RGB", (256, 256))
    pts = [(rng.randint(0, 255), rng.randint(0, 255)) for _ in range(70)]
    px = img.load()
    for y in range(256):
        for x in range(256):
            best, second, bi = 1e9, 1e9, 0
            for i, (a, b) in enumerate(pts):
                dx = min(abs(x - a), 256 - abs(x - a))
                dy = min(abs(y - b), 256 - abs(y - b))
                dd = dx * dx + dy * dy
                if dd < best:
                    second, best, bi = best, dd, i
                elif dd < second:
                    second = dd
            edge = math.sqrt(second) - math.sqrt(best) < 2.0
            shade = 62 + (bi * 37) % 30
            px[x, y] = (30, 30, 32) if edge else (shade, shade, shade + 4)
    img.save(OUT / "pavaj.png")
    img = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(img)
    noise_fill(d, (0, 0, 256, 256), (214, 204, 180), 10, rng, 2)
    for k in range(0, 256, 64):
        d.line([0, k, 256, k], fill=(170, 160, 140), width=2)
        d.line([k, 0, k, 256], fill=(170, 160, 140), width=2)
    img.save(OUT / "travertin.png")
    img = Image.new("RGB", (128, 128))
    d = ImageDraw.Draw(img)
    for x in range(0, 128, 16):
        d.rectangle([x, 0, x + 7, 128], fill=(200, 60, 40))
        d.rectangle([x + 8, 0, x + 15, 128], fill=(236, 226, 200))
    img.save(OUT / "panza.png")
    sundial_face()


def sundial_face() -> None:
    """Cadran solar orizontal pentru latitudinea Pompeiului: unghiul liniei orei h (fata de linia amiezii) este
    atan(sin(lat) * tan(15 * (h - 12) grade)). Centrul (piciorul gnomonului) e la sud, liniile se deschid spre nord.
    Imaginea: nordul sus; u = x / 512 -> X (est la dreapta), v -> -Z."""
    size = 512
    img = Image.new("RGB", (size, size), (226, 220, 204))
    d = ImageDraw.Draw(img)
    cx, cy = size // 2, int(size * 0.82)  # piciorul gnomonului
    d.ellipse([8, 8, size - 8, size - 8], outline=(120, 110, 96), width=6)
    for h in range(6, 19):
        a = math.atan(math.sin(math.radians(LATITUDE)) * math.tan(math.radians(15 * (h - 12))))
        if h < 6 or h > 18:
            continue
        if abs(h - 12) == 6:
            a = math.copysign(math.pi / 2, h - 12)
        L = size * 0.7
        x = cx + math.sin(a) * L
        y = cy - math.cos(a) * L
        d.line([cx, cy, x, y], fill=(60, 50, 40), width=4 if h % 3 == 0 else 2)
        tx, ty = cx + math.sin(a) * size * 0.42, cy - math.cos(a) * size * 0.42
        roman = ["VI", "VII", "VIII", "IX", "X", "XI", "XII", "I", "II", "III", "IV", "V", "VI"][h - 6]
        d.text((tx - 8, ty - 6), roman, fill=(40, 30, 24))
    img.save(OUT / "cadran.png")


def gable(m: Model, center, width, depth, height, region, steps=8, axis="x"):
    """Fronton triunghiular din trepte (latimea 'width' pe axa data, grosimea 'depth')."""
    for k in range(steps):
        w = width * (1 - (k + 0.5) / steps)
        y = center[1] + height * (k + 0.5) / steps
        size = (w, height / steps, depth) if axis == "x" else (depth, height / steps, w)
        m.box((center[0], y, center[2]), size, region=region)


def roof(m: Model, cx, cz, w, d, y, pitch, region, overhang=0.6, axis="x"):
    """Acoperis in doua ape; coama pe axa 'axis'."""
    if axis == "x":
        half = d / 2 + overhang
        L = half / math.cos(math.radians(pitch))
        for s in (-1, 1):
            m.box((cx, y + half * math.tan(math.radians(pitch)) / 2, cz + s * half / 2), (w + 2 * overhang, 0.15, L), rot=(s * pitch, 0, 0), region=region)
    else:
        half = w / 2 + overhang
        L = half / math.cos(math.radians(pitch))
        for s in (-1, 1):
            m.box((cx + s * half / 2, y + half * math.tan(math.radians(pitch)) / 2, cz), (L, 0.15, d + 2 * overhang), rot=(0, 0, -s * pitch), region=region)


def walls(m: Model, w, d, h, t, region, doors=(), base_region=None):
    """Patru pereti (coaja) w x d, inaltimea h, grosimea t; doors = [(latura 'n'/'s'/'e'/'v', pozitia, latimea, inaltimea)]."""
    sides = {"n": (0, -d / 2, w, True), "s": (0, d / 2, w, True), "v": (-w / 2, 0, d, False), "e": (w / 2, 0, d, False)}
    for name, (x, z, length, along_x) in sides.items():
        gaps = sorted((p, gw, gh) for s, p, gw, gh in doors if s == name)
        a = -length / 2
        for p, gw, gh in gaps + [(length / 2 + 10, 0, 0)]:
            b = min(p - gw / 2, length / 2)
            if b > a + 0.01:
                c = (a + b) / 2
                if along_x:
                    m.box((c, h / 2, z), (b - a, h, t), region=region)
                else:
                    m.box((x, h / 2, c), (t, h, b - a), region=region)
            if gw > 0:  # buiandrugul de deasupra usii
                c = p
                if along_x:
                    m.box((c, (gh + h) / 2, z), (gw, h - gh, t), region=region)
                else:
                    m.box((x, (gh + h) / 2, c), (t, h - gh, gw), region=region)
                a = p + gw / 2
    if base_region:
        m.box((0, 0.05, 0), (w - 2 * t, 0.1, d - 2 * t), region=base_region)


def models() -> None:
    m = Model()  # coloana dorica: baza, fusul cu entaza, echina, abacul (6 m)
    m.cylinder((0, 0.15, 0), 0.55, 0.3, segments=16, region=MARBLE)
    m.cylinder((0, 2.75, 0), 0.45, 4.9, segments=16, radius_end=0.38, region=MARBLE)
    m.cylinder((0, 5.35, 0), 0.4, 0.3, segments=16, radius_end=0.58, region=MARBLE)
    m.box((0, 5.75, 0), (1.25, 0.5, 1.25), region=MARBLE)
    m.save(OUT / "coloana.obj", "coloana")
    m = Model()  # tamburi cazuti, intinsi pe sol
    for k, (x, z, a) in enumerate(((0, 0, 10), (1.3, 0.4, 25), (2.5, -0.3, 5))):
        m.cylinder((x, 0.42, z), 0.42, 1.2, axis="x", segments=14, rot=(0, a, 0), region=MARBLE)
    m.box((3.6, 0.25, 0.6), (1.2, 0.5, 1.2), rot=(0, 20, 0), region=MARBLE)
    m.save(OUT / "coloana_cazuta.obj", "coloana cazuta")

    r = Model()  # templul lui Jupiter: podium 17 x 3 x 28, scara spre sud (+Z), cella pe podium
    cella = Model()
    walls(cella, 12, 18, 9, 0.6, PLASTER, doors=[("s", 0, 4, 7)])
    m = Model()
    m.box((0, 1.5, -3), (17, 3, 28), region=TUFF)
    for k in range(10):  # scara pe toata latimea
        m.box((0, 0.15 + k * 0.3, 16.7 - k * 0.6), (14, 0.3, 0.6), region=STEP)
    for (x, y, z) in cella.v:
        m.v.append((x, y + 3.0, z - 6.0))
    m.vt.extend(cella.vt)
    m.vn.extend(cella.vn)
    off = len(m.v) - len(cella.v)
    for f in cella.faces:
        m.faces.append([(a + off, b + off, c + off) for a, b, c in f])
    m.box((0, 9.4, 1.0), (16, 0.8, 26), region=MARBLE)        # antablamentul (peste coloane si cella)
    m.box((0, 10.1, 1.0), (16.4, 0.6, 26.4), region=FRESCO)
    gable(m, (0, 10.4, 13.9), 16.4, 0.5, 3.4, MARBLE)
    gable(m, (0, 10.4, -11.9), 16.4, 0.5, 3.4, MARBLE)
    m.save(OUT / "templu.obj", "templu")
    roof(r, 0, 1.0, 16.4, 26.4, 10.4, 22, ROOF, overhang=0.3, axis="z")
    r.save(OUT / "templu_acoperis.obj", "acoperisul templului")

    m, r = Model(), Model()  # domus: 12 x 16 m, atrium deschis in mijloc
    walls(m, 12, 16, 5.5, 0.5, RED, doors=[("s", 0, 2.2, 3.4)])
    walls_inner = [((-3.2, -2.0), (0.4, 5.0, 6.0)), ((3.2, -2.0), (0.4, 5.0, 6.0)), ((0, 3.6), (6.0, 5.0, 0.4))]
    for (x, z), size in walls_inner:
        m.box((x, size[1] / 2, z), size, region=YELLOW)
    m.box((0, 0.05, -1.0), (5.6, 0.1, 6.0), region=MOSAIC)       # pardoseala atriumului
    m.box((0, 0.12, -1.0), (2.4, 0.12, 2.0), region=MARBLE)      # impluvium
    m.box((0, 5.6, 7.9), (12.2, 0.6, 0.3), region=FRESCO)
    m.save(OUT / "casa.obj", "domus")
    for s in (-1, 1):  # acoperisul in jurul compluviului (deschiderea atriumului)
        r.box((s * 4.4, 6.0, 0), (4.2, 0.15, 16.8), rot=(0, 0, s * 14), region=ROOF)
        r.box((0, 6.0, s * 5.6), (4.6, 0.15, 5.4), rot=(-s * 14, 0, 0), region=ROOF)
    r.save(OUT / "casa_acoperis.obj", "acoperisul casei")

    m, r = Model(), Model()  # taberna: sir de pravalii, deschideri largi spre strada (sud)
    walls(m, 10, 8, 4.5, 0.45, YELLOW, doors=[("s", -2.6, 3.0, 3.2), ("s", 2.6, 3.0, 3.2)])
    m.box((0, 2.25, 0), (0.4, 4.5, 8), region=YELLOW)
    for x in (-2.6, 2.6):  # tejghelele de zidarie
        m.box((x, 0.5, 3.0), (2.6, 1.0, 0.6), region=MARBLE)
    m.save(OUT / "taberna.obj", "taberna")
    roof(r, 0, 0, 10, 8, 4.5, 18, ROOF)
    r.save(OUT / "taberna_acoperis.obj", "acoperisul tabernei")

    m, r = Model(), Model()  # bazilica: sala lunga 24 x 50 cu coloane interioare (simplificate ca pilastri)
    walls(m, 24, 50, 10, 0.8, TUFF, doors=[("e", -10, 4, 7), ("e", 0, 4, 7), ("e", 10, 4, 7)])
    for z in range(-20, 21, 5):
        for x in (-6, 6):
            m.cylinder((x, 4.5, z), 0.7, 9.0, segments=12, region=BRICK)
    m.save(OUT / "bazilica.obj", "bazilica")
    roof(r, 0, 0, 24, 50, 10, 18, ROOF, axis="z")
    r.save(OUT / "bazilica_acoperis.obj", "acoperisul bazilicii")

    m = Model()  # arcul de triumf (de caramida, placat)
    for s in (-1, 1):
        m.box((s * 3.0, 5.0, 0), (2.4, 10.0, 3.0), region=BRICK)
    m.box((0, 11.0, 0), (8.4, 2.0, 3.0), region=MARBLE)
    m.box((0, 8.5, 0), (3.6, 3.0, 3.0), region=BRICK)
    m.save(OUT / "arc.obj", "arc")

    m = Model()  # fantana de strada: bazin si stalpul cu gura de apa
    w, dd = 2.2, 1.6
    m.box((0, 0.1, 0), (w, 0.2, dd), region=BASALT)
    for s in (-1, 1):
        m.box((s * (w / 2 - 0.1), 0.5, 0), (0.2, 0.8, dd), region=BASALT)
        m.box((0, 0.5, s * (dd / 2 - 0.1)), (w, 0.8, 0.2), region=BASALT)
    m.box((0, 0.9, -0.9), (0.5, 1.4, 0.3), region=TUFF)
    m.save(OUT / "fantana.obj", "fantana")

    m = Model()  # taraba: patru stalpi si tejgheaua (panza e separata)
    for x in (-1.5, 1.5):
        for z in (-1.0, 1.0):
            m.box((x, 1.2, z), (0.12, 2.4, 0.12), region=WOOD)
    m.box((0, 0.9, 0.6), (3.0, 0.1, 0.9), region=WOOD)
    for k in range(4):
        m.cylinder((-1.0 + k * 0.6, 1.2, 0.6), 0.18, 0.5, segments=10, radius_end=0.1, region=TERRACOTTA)
    m.save(OUT / "taraba.obj", "taraba")

    m = Model()  # ceasul solar: soclul si cadranul (cadran.png pe fata de sus)
    m.box((0, 0.5, 0), (1.0, 1.0, 1.0), region=MARBLE)
    m.box((0, 1.05, 0), (1.4, 0.1, 1.4), region=MARBLE)
    m.save(OUT / "cadran.obj", "cadran")
    m = Model()  # gnomonul: placa triunghiulara in planul N-S, muchia inclinata cu latitudinea spre nord
    rise = math.tan(math.radians(LATITUDE))
    L = 0.5
    for k in range(10):
        z0 = -L * (k + 0.5) / 10
        hgt = -z0 * rise
        m.box((0, hgt / 2, z0), (0.02, hgt, L / 10), region=BRONZE)
    m.save(OUT / "gnomon.obj", "gnomon")

    m = Model()  # statuie pe soclu (figura stilizata)
    m.box((0, 1.0, 0), (1.4, 2.0, 1.4), region=MARBLE)
    m.cylinder((0, 2.9, 0), 0.32, 1.8, segments=10, radius_end=0.22, region=BRONZE)
    m.ellipsoid((0, 4.0, 0), (0.18, 0.22, 0.18), slices=10, stacks=6, region=BRONZE)
    m.box((0.35, 3.3, 0), (0.12, 0.9, 0.12), rot=(0, 0, 30), region=BRONZE)
    m.save(OUT / "statuie.obj", "statuie")
    m = Model()
    m.ellipsoid((0, 0.45, 0), (0.25, 0.4, 0.25), slices=12, stacks=8, region=TERRACOTTA)
    m.cylinder((0, 0.95, 0), 0.07, 0.3, segments=8, region=TERRACOTTA)
    m.cone((0, 0.02, 0), 0.08, 0.15, segments=8, rot=(180, 0, 0), region=TERRACOTTA)
    m.save(OUT / "amfora.obj", "amfora")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    models()
