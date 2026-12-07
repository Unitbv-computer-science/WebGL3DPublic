#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 11 in assets/ (rulati din radacina repository-ului).

  python proiecte/p11_muzeu/make_assets.py

Totul e generat din cod (fara modele de terti): scheletele (Deinotherium, un dinozaur carnivor, un
stegozaur, un pterozaur), amonitul, sase pasari, placutele cu text, parchetul, peretii si cele trei
straturi pictate ale dioramei (cer, munti, arbori), cu transparenta. Modelele sunt simplificate: forma
generala si proportiile, nu o reconstructie stiintifica.
"""

import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"
TL, TR, BL, BR = (0, 0.5, 0.5, 1), (0.5, 0.5, 1, 1), (0, 0, 0.5, 0.5), (0.5, 0, 1, 0.5)

# Exponatele: fisier, titlu, subtitlu, descriere (pe placuta si in panoul de detalii).
EXHIBITS = [
    ("deinotherium", "Deinotherium", "Miocen, acum ~10 milioane de ani",
     "Rudă îndepărtată a elefanților, cu colții curbați în jos. Un schelet aproape complet a fost găsit în 1890 la Mânzați (Vaslui)."),
    ("carnivor", "Dinozaur carnivor", "Cretacic târziu, ~68 milioane de ani",
     "Prădător biped de ~12 m, cu craniu masiv și membre anterioare foarte scurte."),
    ("stegozaur", "Stegozaur", "Jurasic târziu, ~150 milioane de ani",
     "Ierbivor cu plăci osoase pe spate și țepi pe coadă, folosiți pentru apărare."),
    ("pterozaur", "Pterozaur", "Cretacic, ~70 milioane de ani",
     "Reptilă zburătoare, nu dinozaur. Aripa era o membrană întinsă pe al patrulea deget."),
    ("amonit", "Amonit", "Jurasic, ~180 milioane de ani",
     "Moluscă marină cu cochilie spiralată, înrudită cu sepiile. Fosilă foarte comună."),
    ("pelican", "Pelican comun", "Delta Dunării",
     "Cea mai mare colonie de pelicani din Europa e în Delta Dunării. Sacul de sub cioc ține peștii."),
    ("flamingo", "Flamingo", "Africa, sudul Europei",
     "Culoarea roz vine din pigmenții algelor și crustaceilor pe care îi mănâncă."),
    ("vultur", "Acvilă de munte", "Carpați",
     "Răpitoare cu anvergura de peste 2 m; cuibărește pe stânci greu accesibile."),
    ("bufnita", "Bufniță", "Păduri din toată țara",
     "Vânează noaptea; zborul ei e aproape fără zgomot datorită penelor cu margini moi."),
    ("barza", "Barză albă", "Câmpie, sate",
     "Migrează iarna în Africa, peste Bosfor; revine primăvara în același cuib."),
    ("pescarus", "Pescăraș albastru", "Râuri și lacuri",
     "Se aruncă în apă după pești mici; are penaj albastru-turcoaz strălucitor."),
    ("crocodil", "Diorama savanei africane", "Crocodil de Nil, flamingi, salcâmi",
     "Fundalul e pictat pe trei straturi aflate la adâncimi diferite: când te miști, ele se deplasează diferit (paralaxă)."),
]


def speckle(img, box, base, spread, count, seed, size=1):
    random.seed(seed)
    d = ImageDraw.Draw(img)
    d.rectangle(box, fill=base)
    x0, y0, x1, y1 = box
    for _ in range(count):
        x, y = random.randint(x0, x1), random.randint(y0, y1)
        c = random.randint(-spread, spread)
        d.ellipse([x, y, x + size, y + size], fill=tuple(max(0, min(255, v + c)) for v in base))


def font(size, bold=False):
    try:
        return ImageFont.truetype("DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf", size)
    except OSError:
        return ImageFont.load_default(size)


def wrap(d, text, f, width):
    words, lines, line = text.split(), [], ""
    for w in words:
        test = (line + " " + w).strip()
        if d.textlength(test, font=f) > width and line:
            lines.append(line)
            line = w
        else:
            line = test
    return lines + [line]


def textures() -> None:
    # Parchetul (u, v pe 2 x 2 m): scanduri de 10 cm in "brad" simplificat.
    img = Image.new("RGB", (256, 256))
    speckle(img, (0, 0, 255, 255), (150, 105, 65), 20, 3000, 1)
    d = ImageDraw.Draw(img)
    for y in range(0, 256, 13):
        d.line([0, y, 255, y], fill=(110, 75, 45), width=1)
        off = (y * 37) % 128
        for x in range(off, 256 + 128, 128):
            d.line([x % 256, y, x % 256, y + 12], fill=(110, 75, 45), width=1)
    img.filter(ImageFilter.GaussianBlur(0.4)).save(OUT / "parchet.png")
    # Peretele: vopsea, cu un brau de lemn jos (v = 0 jos, 1 la ~4 m).
    img = Image.new("RGB", (64, 256))
    speckle(img, (0, 0, 63, 255), (214, 206, 188), 6, 800, 2)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 200, 63, 255], fill=(96, 62, 40))
    d.rectangle([0, 196, 63, 200], fill=(70, 45, 30))
    img.save(OUT / "perete.png")
    # Osul (ivoriu patat) pentru schelete.
    img = Image.new("RGB", (128, 128))
    speckle(img, (0, 0, 127, 127), (205, 190, 160), 25, 1500, 3, 2)
    img.filter(ImageFilter.GaussianBlur(0.8)).save(OUT / "os.png")

    # Placutele: 512 x 256, titlul, subtitlul si descrierea.
    for key, title, sub, text in EXHIBITS:
        img = Image.new("RGB", (512, 256), (40, 36, 34))
        d = ImageDraw.Draw(img)
        d.rectangle([6, 6, 505, 249], outline=(190, 160, 100), width=3)
        d.text((22, 16), title, fill=(240, 225, 190), font=font(34, True))
        d.text((22, 60), sub, fill=(200, 180, 140), font=font(20))
        y = 100
        for line in wrap(d, text, font(19), 466):
            d.text((22, y), line, fill=(230, 230, 225), font=font(19))
            y += 26
        img.save(OUT / f"placuta_{key}.png")

    # Lista exponatelor pentru aplicatie: cheie|titlu|subtitlu|descriere (UTF-8).
    with (OUT / "exponate.txt").open("w", encoding="utf-8") as f:
        for row in EXHIBITS:
            f.write("|".join(row) + "\n")

    # Diorama: trei straturi pictate (1024 x 512), de la fundal spre fata; cele din fata au alfa.
    W, H = 1024, 512
    sky = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(sky)
    for y in range(H):
        t = y / H
        d.line([0, y, W, y], fill=(int(250 - 60 * (1 - t)), int(190 + 30 * t), int(120 + 60 * (1 - t)), 255))
    d.ellipse([700, 150, 800, 250], fill=(255, 236, 180, 255))
    sky.save(OUT / "diorama_cer.png")
    random.seed(5)
    hills = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(hills)
    pts = [(0, H)]
    for x in range(0, W + 1, 16):
        pts.append((x, 300 - 60 * math.sin(x / 140.0) - 30 * math.sin(x / 47.0 + 1) - random.randint(0, 8)))
    pts.append((W, H))
    d.polygon(pts, fill=(150, 120, 110, 255))
    d.polygon([(p[0], p[1] + 40 if 0 < i < len(pts) - 1 else p[1]) for i, p in enumerate(pts)], fill=(170, 140, 90, 255))
    hills.save(OUT / "diorama_munti.png")
    trees = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(trees)
    d.rectangle([0, 420, W, H], fill=(190, 160, 80, 255))
    for x in (90, 330, 610, 880):                     # salcami: trunchi si coroana plata
        d.line([x, 440, x + 8, 330], fill=(70, 50, 35, 255), width=8)
        d.line([x + 6, 360, x - 30, 320], fill=(70, 50, 35, 255), width=5)
        d.ellipse([x - 90, 285, x + 100, 335], fill=(70, 100, 45, 255))
        d.ellipse([x - 60, 270, x + 70, 315], fill=(85, 115, 50, 255))
    for i in range(400):                               # iarba
        x = random.randint(0, W)
        d.line([x, H, x + random.randint(-6, 6), 420 - random.randint(0, 25)], fill=(160, 140, 60, 255), width=2)
    trees.save(OUT / "diorama_arbori.png")


def bone(m, a, b, r, region, r2=None, segments=8):
    """Cilindru intre punctele a si b (oase, coaste)."""
    dx, dy, dz = (b[i] - a[i] for i in range(3))
    length = math.sqrt(dx * dx + dy * dy + dz * dz)
    dx, dy, dz = dx / length, dy / length, dz / length
    rx = math.degrees(math.asin(max(-1.0, min(1.0, dz))))
    rz = math.degrees(math.atan2(-dx, dy))
    c = tuple((a[i] + b[i]) / 2 for i in range(3))
    m.cylinder(c, r, length, segments=segments, radius_end=r2, rot=(rx, 0, rz), region=region)


def spine(m, points, r0, r1, region, ribs=None):
    """Vertebre (elipsoide mici) de-a lungul unei linii poligonale; optional coaste (lungime, pe vertebra)."""
    n = len(points)
    for i, p in enumerate(points):
        r = r0 + (r1 - r0) * i / max(n - 1, 1)
        m.ellipsoid(p, (r * 1.3, r * 1.6, r), slices=8, stacks=4, region=region)
        if ribs and ribs[i] > 0:
            for s in (-1, 1):
                tip = (p[0] + s * ribs[i] * 0.55, p[1] - ribs[i], p[2] + 0.05)
                mid = (p[0] + s * ribs[i] * 0.62, p[1] - ribs[i] * 0.35, p[2])
                bone(m, p, mid, r * 0.25, region, segments=5)
                bone(m, mid, tip, r * 0.22, region, segments=5)


def arc(a, b, n, sag):
    """n puncte intre a si b, cu o curbura (sag > 0 = in sus) pe mijloc."""
    pts = []
    for i in range(n):
        t = i / (n - 1)
        pts.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t + sag * 4 * t * (1 - t), a[2] + (b[2] - a[2]) * t))
    return pts


def skeletons() -> None:
    R = (0, 0, 1, 1)  # textura os.png, toata
    # Deinotherium: ~4.5 m la umar, cap spre -Z, colti curbati in jos.
    m = Model()
    back = arc((0, 3.9, -2.2), (0, 3.3, 2.3), 16, 0.35)
    spine(m, back, 0.16, 0.12, R, ribs=[0, 0] + [1.2 + 0.4 * math.sin(i / 11 * math.pi) for i in range(11)] + [0, 0, 0])
    spine(m, arc((0, 3.3, 2.4), (0, 1.6, 3.6), 7, 0.0), 0.1, 0.05, R)          # coada
    m.ellipsoid((0, 4.0, -3.1), (0.55, 0.65, 0.8), slices=12, stacks=8, region=R)  # craniul
    bone(m, (0, 3.6, -3.6), (0, 2.6, -3.7), 0.22, R, 0.16)                    # maxilarul
    for s in (-1, 1):
        bone(m, (s * 0.2, 2.8, -3.6), (s * 0.25, 2.0, -3.3), 0.09, R, 0.06)    # coltii, curbati spre spate
        bone(m, (s * 0.25, 2.0, -3.3), (s * 0.27, 1.6, -2.9), 0.06, R, 0.03)
        for z, k in ((-1.6, 1), (1.7, -1)):                                     # picioarele (coloane)
            m.ellipsoid((s * 0.75, 3.3, z), (0.35, 0.5, 0.4), slices=8, stacks=5, region=R)
            bone(m, (s * 0.8, 3.1, z), (s * 0.8, 1.6, z + k * 0.1), 0.16, R, 0.12)
            bone(m, (s * 0.8, 1.6, z + k * 0.1), (s * 0.8, 0.25, z), 0.12, R, 0.1)
            m.box((s * 0.8, 0.12, z - 0.1), (0.4, 0.24, 0.5), region=R)
    m.save(OUT / "deinotherium.obj", "Deinotherium (schelet simplificat)")

    # Dinozaur carnivor biped (~12 m lungime): corpul orizontal, coada lunga, capul mare.
    m = Model()
    back = arc((0, 3.4, -1.6), (0, 3.6, 1.6), 10, 0.25)
    spine(m, back, 0.14, 0.12, R, ribs=[0] + [0.9 + 0.3 * math.sin(i / 7 * math.pi) for i in range(8)] + [0])
    spine(m, arc((0, 3.7, -1.7), (0, 4.4, -2.8), 5, 0.1), 0.11, 0.1, R)        # gatul
    spine(m, arc((0, 3.6, 1.7), (0, 2.2, 6.5), 18, 0.5), 0.12, 0.03, R)        # coada
    m.ellipsoid((0, 4.5, -3.6), (0.35, 0.55, 0.85), slices=12, stacks=8, region=R)  # craniul
    bone(m, (0, 4.1, -3.1), (0, 3.95, -4.35), 0.12, R, 0.08)                  # mandibula
    for i in range(7):
        m.cone((0.18, 4.1, -4.2 + i * 0.13), 0.03, 0.14, segments=5, rot=(180, 0, 0), region=R)  # dinti
        m.cone((-0.18, 4.1, -4.2 + i * 0.13), 0.03, 0.14, segments=5, rot=(180, 0, 0), region=R)
    for s in (-1, 1):
        m.ellipsoid((s * 0.35, 3.3, 1.2), (0.2, 0.55, 0.5), slices=8, stacks=5, region=R)  # bazinul
        bone(m, (s * 0.4, 3.2, 1.1), (s * 0.45, 1.9, 0.6), 0.14, R, 0.11)       # femurul
        bone(m, (s * 0.45, 1.9, 0.6), (s * 0.45, 0.6, 1.1), 0.11, R, 0.08)       # tibia
        bone(m, (s * 0.45, 0.6, 1.1), (s * 0.45, 0.1, 0.6), 0.07, R, 0.05)       # laba
        bone(m, (s * 0.25, 3.0, -1.3), (s * 0.35, 2.7, -1.6), 0.05, R, 0.04)     # bratele mici
    m.save(OUT / "carnivor.obj", "dinozaur carnivor (schelet simplificat)")

    # Stegozaur (~8 m): spatele arcuit, placi pe doua randuri, tepi pe coada.
    m = Model()
    back = arc((0, 2.0, -1.8), (0, 2.1, 2.0), 12, 0.7)
    spine(m, back, 0.12, 0.12, R, ribs=[0] + [0.8 + 0.3 * math.sin(i / 9 * math.pi) for i in range(10)] + [0])
    tail = arc((0, 2.1, 2.1), (0, 0.9, 4.6), 10, 0.1)
    spine(m, tail, 0.1, 0.04, R)
    spine(m, arc((0, 1.9, -1.9), (0, 1.3, -2.8), 4, 0.0), 0.08, 0.07, R)
    m.ellipsoid((0, 1.2, -3.1), (0.18, 0.2, 0.4), slices=10, stacks=6, region=R)
    for i, p in enumerate(back[1:-1] + tail[:3]):
        h = 0.35 + 0.35 * math.sin((i + 1) / 13 * math.pi)
        for s in (-1, 1):
            m.box((s * 0.12, p[1] + h * 0.6, p[2] + s * 0.12), (0.05, h * 1.2, h * 1.0), rot=(0, 0, s * 12), region=R)
    for s in (-1, 1):
        for z, k in ((-1.2, 1), (1.4, -1)):
            hip = 2.0 if z > 0 else 1.8
            bone(m, (s * 0.35, hip, z), (s * 0.4, hip / 2, z + k * 0.15), 0.1, R, 0.08)
            bone(m, (s * 0.4, hip / 2, z + k * 0.15), (s * 0.4, 0.08, z), 0.08, R, 0.06)
        bone(m, tail[-2], (s * 0.5, tail[-2][1] + 0.35, tail[-2][2] + 0.3), 0.04, R, 0.005, 5)   # tepii
        bone(m, tail[-3], (s * 0.55, tail[-3][1] + 0.3, tail[-3][2] + 0.1), 0.04, R, 0.005, 5)
    m.save(OUT / "stegozaur.obj", "stegozaur (schelet simplificat)")

    # Pterozaur cu aripile deschise (anvergura ~7 m), atarnat de tavan; capul spre -Z.
    m = Model()
    spine(m, arc((0, 0, -0.5), (0, 0, 0.6), 6, 0.05), 0.09, 0.06, R, ribs=[0, 0.25, 0.3, 0.3, 0.25, 0])
    m.ellipsoid((0, 0.15, -1.1), (0.15, 0.2, 0.45), slices=10, stacks=6, region=R)
    m.cone((0, 0.12, -1.85), 0.08, 0.9, segments=6, rot=(-90, 0, 0), region=R)  # ciocul
    m.cone((0, 0.5, -0.9), 0.06, 0.8, segments=6, rot=(-35, 0, 0), region=R)    # creasta
    for s in (-1, 1):
        bone(m, (s * 0.15, 0, -0.3), (s * 1.0, 0.15, -0.5), 0.06, R, 0.05)     # humerusul
        bone(m, (s * 1.0, 0.15, -0.5), (s * 1.8, 0.1, -0.3), 0.05, R, 0.04)
        bone(m, (s * 1.8, 0.1, -0.3), (s * 3.5, -0.05, 0.3), 0.035, R, 0.015)   # degetul aripii
        bone(m, (s * 0.1, -0.1, 0.4), (s * 0.5, -0.4, 0.9), 0.04, R, 0.03)     # picioarele
    m.save(OUT / "pterozaur.obj", "pterozaur (schelet simplificat)")

    # Amonitul (~0.6 m): camere pe o spirala logaritmica, in planul XY.
    m = Model()
    for i in range(70):
        a = i * 0.28
        r = 0.03 * math.exp(0.11 * a)
        m.ellipsoid((r * math.cos(a), 0.32 + r * math.sin(a), 0), (r * 0.42, r * 0.42, r * 0.5), slices=8, stacks=5, region=R)
    m.save(OUT / "amonit.obj", "amonit")


def birds() -> None:
    # Pasarile: corp, gat, cap, cioc, aripi stranse, coada, picioare. Atlas 2x2 culori: TL corp,
    # TR aripi, BL cioc, BR picioare. Fata spre -Z, picioarele pe y = 0.
    specs = {  # culori, inaltimea picioarelor, lungimea gatului, lungimea ciocului, marimea corpului
        "pelican": ((235, 235, 230), (40, 40, 45), (240, 170, 60), (230, 150, 120), 0.45, 0.35, 0.45, 0.55),
        "flamingo": ((240, 140, 160), (210, 70, 90), (40, 30, 30), (230, 120, 140), 0.9, 0.7, 0.14, 0.35),
        "vultur": ((90, 60, 35), (60, 40, 25), (230, 200, 60), (220, 190, 60), 0.25, 0.12, 0.12, 0.45),
        "bufnita": ((150, 120, 90), (110, 85, 60), (50, 45, 40), (150, 130, 100), 0.12, 0.05, 0.06, 0.32),
        "barza": ((245, 245, 245), (20, 20, 22), (220, 60, 40), (220, 70, 50), 0.75, 0.35, 0.25, 0.4),
        "pescarus": ((30, 140, 190), (20, 100, 160), (30, 30, 30), (230, 110, 60), 0.05, 0.04, 0.09, 0.12),
    }
    for name, (body, wing, beak, legs, leg_h, neck, beak_l, size) in specs.items():
        img = Image.new("RGB", (64, 64))
        speckle(img, (0, 0, 31, 31), body, 12, 200, 7)
        speckle(img, (32, 0, 63, 31), wing, 12, 200, 8)
        speckle(img, (0, 32, 31, 63), beak, 4, 50, 9)
        speckle(img, (32, 32, 63, 63), legs, 4, 50, 10)
        img.save(OUT / f"{name}.png")
        m = Model()
        y = leg_h + size * 0.7
        m.ellipsoid((0, y, 0), (size * 0.55, size * 0.6, size), slices=12, stacks=8, region=TL)
        head = (0, y + size * 0.4 + neck, -size * 0.75)
        if neck > 0.1:
            bone(m, (0, y + size * 0.2, -size * 0.6), head, size * 0.12, TL, size * 0.09)
        m.ellipsoid(head, (size * 0.25, size * 0.27, size * 0.3), slices=10, stacks=6, region=TL)
        m.cone((0, head[1] - 0.02, head[2] - size * 0.25 - beak_l / 2), size * 0.08, beak_l, segments=6, rot=(-90, 0, 0), region=BL)
        if name == "pelican":
            m.ellipsoid((0, head[1] - size * 0.15, head[2] - beak_l * 0.55), (size * 0.08, size * 0.12, beak_l * 0.4), slices=8, stacks=5, region=BL)
        if name == "bufnita":
            for s in (-1, 1):
                m.ellipsoid((s * size * 0.1, head[1] + 0.02, head[2] - size * 0.25), (0.035, 0.035, 0.02), slices=8, stacks=4, region=BL)
        for s in (-1, 1):
            m.ellipsoid((s * size * 0.45, y + size * 0.08, size * 0.15), (size * 0.15, size * 0.45, size * 0.85), slices=8, stacks=5, region=TR)
            if leg_h > 0.06:
                bone(m, (s * size * 0.2, y - size * 0.4, 0.02), (s * size * 0.2, 0.0, 0.0), 0.02 + size * 0.03, BR)
            m.box((s * size * 0.2, 0.01, -0.04), (0.06 + size * 0.1, 0.02, 0.12 + size * 0.1), region=BR)
        m.cone((0, y + size * 0.1, size * 1.1), size * 0.3, size * 0.6, segments=6, rot=(80, 0, 0), region=TR)  # coada
        m.save(OUT / f"{name}.obj", name)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    textures()
    skeletons()
    birds()
