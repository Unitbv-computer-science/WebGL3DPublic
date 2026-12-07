#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 22 in assets/ (rulati din radacina repository-ului).

  python proiecte/p22_fluid/make_assets.py

Scena: o gradina japoneza cu un iaz pe care se picura cerneala (suminagashi). Coordonatele: metri, Y in sus,
iazul centrat in origine, nivelul apei la y = 0. Conturul iazului e dat in coordonate polare (aceeasi formula
ca PondRadius() din main.cpp):

  R(theta) = 6.0 + 0.8 sin(2 theta + 0.5) + 0.45 sin(3 theta + 1.7) + 0.25 sin(5 theta + 0.3),  theta = atan2(z, x)

Simularea fluidului acopera patratul [-8, 8] x [-8, 8] (vezi kDomain din main.cpp).

Modele:
  teren.obj        pajistea din jurul iazului (inel de la R + 0.35 la 60 m), cu dealuri line departe
  bazin.obj        malul si fundul iazului (pietris)
  margine.obj      pietrele de pe marginea iazului
  piatra.obj       o piatra (raza ~1, se scaleaza pe instanta): pietrele de trecere si cele puse de utilizator
  pod.obj          podul arcuit (taiko-bashi), rosu, peste iaz
  felinar.obj      felinarul de piatra (toro); fereastra lui foloseste celula "hartie" (lumineaza noaptea)
  vas_tamaie.obj   vasul de bronz pentru tamaie (jokoro), de unde iese fumul 3D
  artar.obj, pin.obj   copacii (artar japonez rosu, pin taiat in "nori")
  foisor.obj       foisorul de lemn (azumaya)
  gard.obj         un panou de gard din bambus (4 m), instantiat pe marginea gradinii
  frunza.obj       frunza de artar care pluteste pe apa (instantiata, colorata pe instanta)
  bambus_cadru.obj, bambus_teava.obj   sperietoarea de bambus (shishi-odoshi): cadrul si teava care se
                   inclina (originea in pivot, teava pe axa Z, capatul deschis spre -Z, spre iaz)
Texturi:
  atlas.png   4 x 4 celule (piatra, piatra cu muschi, lemn inchis, lac rosu, scoarta, frunze de artar, ace de
              pin, bambus, bronz, tigla, hartie, scanduri, frunzis inchis, nisip greblat, funie, lemn gri)
  iarba.png   iarba si muschi (se repeta), pietris.png fundul iazului (se repeta)
  plasare.txt pozitiile obiectelor: tip x y z rotatie_y scara
Sunetele se genereaza cu: python tools/sound_kit.py p22_fluid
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


def pond_radius(theta):
    return 6.0 + 0.8 * math.sin(2 * theta + 0.5) + 0.45 * math.sin(3 * theta + 1.7) + 0.25 * math.sin(5 * theta + 0.3)


def pond_point(theta, extra=0.0, scale=1.0):
    r = pond_radius(theta) * scale + extra
    return (math.cos(theta) * r, math.sin(theta) * r)


def inside_pond(x, z, margin=0.0):
    return math.hypot(x, z) < pond_radius(math.atan2(z, x)) + margin


GROUND_Y = 0.30


def ground_height(x, z):
    """Inaltimea pajistii: plata langa iaz, dealuri line spre margini (aceeasi in main.cpp: GroundHeight)."""
    d = math.hypot(x, z)
    t = min(max((d - 11.0) / 14.0, 0.0), 1.0)
    t = t * t * (3 - 2 * t)
    hills = 1.6 * math.sin(x * 0.11 + 0.7) * math.cos(z * 0.09 - 0.4) + 0.9 * math.sin(x * 0.23 - z * 0.17) + 1.2
    return GROUND_Y + t * hills * 1.6


# ---------------------------------------------------------------------------------------------
# Atlasul (4 x 4 celule de 128 px)


def cell(i, j, n=4):
    e = 0.012
    return (i / n + e, j / n + e, (i + 1) / n - e, (j + 1) / n - e)


STONE, MOSS, DARKWOOD, LACQUER = cell(0, 3), cell(1, 3), cell(2, 3), cell(3, 3)
BARK, MAPLE, PINE, BAMBOO = cell(0, 2), cell(1, 2), cell(2, 2), cell(3, 2)
BRONZE, TILE, PAPER, PLANK = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
FOLIAGE, SAND, ROPE, GREYWOOD = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)


def box_px(i, j, size=128, n=4):
    return (i * size, (n - 1 - j) * size, i * size + size, (n - 1 - j) * size + size)


def speckle(d, box, base, amount, rng, count=900, size=2):
    x0, y0, x1, y1 = box
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=base)
    for _ in range(count):
        x, y = rng.randrange(x0, x1 - size), rng.randrange(y0, y1 - size)
        k = rng.uniform(-amount, amount)
        c = tuple(int(max(0, min(255, v + k * (0.8 + 0.4 * rng.random())))) for v in base)
        d.rectangle([x, y, x + size, y + size], fill=c)


def atlas():
    rng = random.Random(22)
    img = Image.new("RGB", (512, 512))
    d = ImageDraw.Draw(img)
    speckle(d, box_px(0, 3), (104, 102, 96), 26, rng, 1400)                  # piatra
    speckle(d, box_px(1, 3), (104, 110, 92), 26, rng, 900)                   # piatra cu muschi
    x0, y0, x1, y1 = box_px(1, 3)
    for _ in range(40):
        x, y = rng.randrange(x0, x1 - 20), rng.randrange(y0, y1 - 14)
        d.ellipse([x, y, x + rng.randrange(8, 22), y + rng.randrange(5, 14)], fill=(70, 98, 46))
    # lemn inchis si scanduri: fibre orizontale
    for (i, j), base in (((2, 3), (74, 52, 36)), ((3, 1), (150, 116, 80)), ((3, 0), (120, 116, 108))):
        x0, y0, x1, y1 = box_px(i, j)
        d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=base)
        for y in range(y0, y1):
            k = 14 * math.sin(y * 0.9 + 3 * math.sin(y * 0.13)) + rng.uniform(-6, 6)
            d.line([x0, y, x1 - 1, y], fill=tuple(int(max(0, min(255, c + k))) for c in base))
        if (i, j) == (3, 1):
            for y in range(y0, y1, 32):
                d.line([x0, y, x1 - 1, y], fill=(96, 72, 48), width=2)
    speckle(d, box_px(3, 3), (176, 36, 26), 10, rng, 300)                    # lac rosu (vermilion)
    # scoarta: dungi verticale
    x0, y0, x1, y1 = box_px(0, 2)
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=(78, 64, 52))
    for _ in range(60):
        x = rng.randrange(x0, x1)
        d.line([x, y0, x + rng.randrange(-4, 5), y1 - 1], fill=(52, 42, 34), width=rng.randrange(1, 4))
    # frunze de artar (rosu-portocaliu, nuante) si ace de pin
    for (i, j), cols in (((1, 2), [(176, 40, 24), (206, 70, 30), (150, 28, 22), (222, 110, 40)]),
                         ((2, 2), [(46, 78, 44), (60, 96, 52), (36, 62, 38), (78, 108, 60)]),
                         ((0, 0), [(54, 84, 40), (70, 104, 48), (40, 66, 34), (88, 118, 56)])):
        x0, y0, x1, y1 = box_px(i, j)
        d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=cols[2])
        for _ in range(700):
            x, y = rng.randrange(x0, x1 - 6), rng.randrange(y0, y1 - 6)
            s = rng.randrange(3, 8)
            d.ellipse([x, y, x + s, y + s], fill=rng.choice(cols))
    # bambus: verde-galbui cu noduri
    x0, y0, x1, y1 = box_px(3, 2)
    for x in range(x0, x1):
        k = 20 * math.sin((x - x0) / 128 * math.pi)
        d.line([x, y0, x, y1 - 1], fill=(int(150 + k), int(160 + k), int(84 + k * 0.5)))
    for y in range(y0 + 30, y1, 64):
        d.rectangle([x0, y, x1 - 1, y + 4], fill=(112, 118, 60))
    speckle(d, box_px(0, 1), (88, 74, 44), 22, rng, 700)                     # bronz patinat
    x0, y0, x1, y1 = box_px(0, 1)
    for _ in range(30):
        x, y = rng.randrange(x0, x1 - 16), rng.randrange(y0, y1 - 16)
        d.ellipse([x, y, x + 16, y + 10], fill=(70, 104, 84))                # cocleala verde
    # tigla: randuri
    x0, y0, x1, y1 = box_px(1, 1)
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=(64, 66, 70))
    for y in range(y0, y1, 16):
        d.line([x0, y, x1 - 1, y], fill=(40, 42, 46), width=3)
        for x in range(x0 + (8 if (y // 16) % 2 else 0), x1, 16):
            d.line([x, y, x, y + 16], fill=(50, 52, 56), width=2)
    # hartia (shoji): alb cald cu reteaua de sipci
    x0, y0, x1, y1 = box_px(2, 1)
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=(240, 226, 190))
    for k in range(0, 129, 32):
        d.line([x0 + k, y0, x0 + k, y1], fill=(110, 80, 50), width=3)
        d.line([x0, y0 + k, x1, y0 + k], fill=(110, 80, 50), width=3)
    # nisip greblat: valuri paralele
    x0, y0, x1, y1 = box_px(1, 0)
    for y in range(y0, y1):
        v = 196 + int(18 * math.sin((y - y0) / 128 * 2 * math.pi * 8))
        d.line([x0, y, x1 - 1, y], fill=(v, v - 6, v - 22))
    speckle(d, box_px(2, 0), (40, 34, 28), 12, rng, 300)                     # funie
    img.save(OUT / "atlas.png")


def ground_textures():
    rng = random.Random(23)
    img = Image.new("RGB", (256, 256), (70, 104, 48))
    d = ImageDraw.Draw(img)
    for _ in range(9000):
        x, y = rng.randrange(256), rng.randrange(256)
        g = rng.randrange(-30, 30)
        c = (70 + g // 2, 108 + g, 46 + g // 3) if rng.random() < 0.8 else (92 + g, 112 + g, 54)
        d.line([x, y, x + rng.randrange(-2, 3), y - rng.randrange(2, 6)], fill=c)
        # se repeta: desenam si copia de pe marginea opusa
        if x < 4 or y < 8:
            d.line([x + 256, y + 256, x + 256, y + 250], fill=c)
    img = img.filter(ImageFilter.SMOOTH)
    img.save(OUT / "iarba.png")

    img = Image.new("RGB", (256, 256), (96, 88, 74))
    d = ImageDraw.Draw(img)
    for _ in range(1400):
        x, y = rng.randrange(256), rng.randrange(256)
        r = rng.randrange(3, 10)
        g = rng.randrange(70, 170)
        c = (g, int(g * 0.94), int(g * 0.84))
        for dx in (-256, 0, 256):
            for dy in (-256, 0, 256):
                d.ellipse([x + dx - r, y + dy - r * 0.8, x + dx + r, y + dy + r * 0.8], fill=c, outline=(60, 54, 46))
    img.save(OUT / "pietris.png")


# ---------------------------------------------------------------------------------------------
# Modele


def ring_mesh(m, rings, region, segments=160, uv_scale=0.25):
    """rings: lista de (functie theta -> (x, z), y(x, z)); fetele intre inele consecutive."""
    verts, faces = [], []
    cols = segments + 1
    for k, (fxz, fy) in enumerate(rings):
        for i in range(cols):
            th = 2 * math.pi * i / segments
            x, z = fxz(th)
            verts.append([(x, fy(x, z), z), (0, 1, 0), (x * uv_scale, z * uv_scale)])
    for k in range(len(rings) - 1):
        for i in range(segments):
            a = k * cols + i
            b = a + cols
            faces.append([a, a + 1, b + 1, b])
    # normalele din vecini (suprafata neteda)
    for k in range(len(rings)):
        for i in range(cols):
            p = verts[k * cols + i][0]
            pi = verts[k * cols + (i + 1 if i < segments else 1)][0]
            pk = verts[(k + 1 if k + 1 < len(rings) else k - 1) * cols + i][0]
            a = [pi[j] - p[j] for j in range(3)]
            b = [pk[j] - p[j] for j in range(3)]
            if k + 1 >= len(rings):
                b = [-c for c in b]
            n = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
            if n[1] < 0:
                n = tuple(-c for c in n)
            verts[k * cols + i][1] = n
    # uv-urile sunt in coordonatele lumii: regiunea (0, 0, 1, 1) + scara, textura se repeta
    m._add([tuple(v) for v in verts], faces, (0, 0, 0), (0, 0, 0), region)


def terrain():
    m = Model()
    extras = [0.35, 0.8, 1.6, 2.8, 4.5, 7.0, 10.0, 14.0, 19.0, 26.0, 34.0, 44.0, 56.0]
    rings = [(lambda th, e=e: pond_point(th, e), ground_height) for e in extras]
    ring_mesh(m, rings, (0, 0, 1, 1), 192, 0.25)
    m.save(OUT / "teren.obj", "pajistea")

    m = Model()
    flat = lambda y: (lambda x, z: y)  # noqa: E731
    rings = [
        (lambda th: pond_point(th, 0.35), flat(GROUND_Y)),
        (lambda th: pond_point(th, 0.05), flat(0.05)),
        (lambda th: pond_point(th, -0.25), flat(-0.35)),
        (lambda th: pond_point(th, 0.0, 0.85), flat(-0.72)),
        (lambda th: pond_point(th, 0.0, 0.55), flat(-0.86)),
        (lambda th: pond_point(th, 0.0, 0.2), flat(-0.92)),
        (lambda th: (0.0, 0.0), flat(-0.93)),
    ]
    ring_mesh(m, rings, (0, 0, 1, 1), 160, 0.5)
    m.save(OUT / "bazin.obj", "malul si fundul iazului")


def rock(m, center, radii, rot, region, seed, slices=14, stacks=8):
    """Piatra: elipsoid deformat (normale aproximative din elipsoid)."""
    rng = random.Random(seed)
    bumps = [(rng.uniform(0, 6.28), rng.uniform(0, 6.28), rng.uniform(0.05, 0.14), rng.randrange(2, 5)) for _ in range(4)]
    verts, faces = [], []
    for j in range(stacks + 1):
        phi = math.pi * j / stacks
        for i in range(slices + 1):
            th = 2 * math.pi * i / slices
            n = (math.sin(phi) * math.cos(th), math.cos(phi), math.sin(phi) * math.sin(th))
            k = 1.0
            for a, b, amp, f in bumps:
                k += amp * math.sin(f * th + a) * math.sin(f * 0.7 * phi + b)
            if n[1] < -0.2:
                k *= 0.9  # baza mai plata
            p = (n[0] * radii[0] * k, n[1] * radii[1] * k, n[2] * radii[2] * k)
            nn = (n[0] / radii[0], n[1] / radii[1], n[2] / radii[2])
            verts.append((p, nn, (i / slices, 1 - j / stacks)))
    for j in range(stacks):
        for i in range(slices):
            a = j * (slices + 1) + i
            b = a + slices + 1
            faces.append([a, a + 1, b + 1, b])
    m._add(verts, faces, center, rot, region)


def stones():
    m = Model()
    rock(m, (0, 0, 0), (1.0, 0.55, 0.85), (0, 0, 0), MOSS, 5)
    m.save(OUT / "piatra.obj", "piatra")

    m = Model()
    rng = random.Random(7)
    th = 0.0
    while th < 2 * math.pi:
        r = pond_radius(th)
        x, z = pond_point(th, 0.12)
        s = rng.uniform(0.75, 1.15)
        rock(m, (x, 0.16, z), (0.42 * s, 0.26 * s, 0.32 * s), (0, -math.degrees(th) + rng.uniform(-20, 20), 0),
             STONE if rng.random() < 0.6 else MOSS, rng.randrange(1000))
        th += rng.uniform(0.6, 0.85) / r
    m.save(OUT / "margine.obj", "pietrele de pe margine")


BRIDGE_X = -3.6


def bridge_span():
    """Capetele podului: unde linia x = BRIDGE_X intersecteaza conturul iazului."""
    zs = [z / 100.0 for z in range(-900, 900)]
    inside = [z for z in zs if inside_pond(BRIDGE_X, z)]
    return min(inside), max(inside)


def bridge():
    z0, z1 = bridge_span()
    z0 -= 0.9
    z1 += 0.9
    length = z1 - z0
    mid = (z0 + z1) / 2
    rise = 1.1
    width = 1.6
    m = Model()

    def arc(t):
        z = z0 + length * t
        y = GROUND_Y + 0.05 + rise * math.sin(math.pi * t)
        return z, y

    planks = 34
    for k in range(planks):
        t0, t1 = k / planks, (k + 1) / planks
        za, ya = arc(t0)
        zb, yb = arc(t1)
        ang = math.degrees(math.atan2(yb - ya, zb - za))
        m.box((BRIDGE_X, (ya + yb) / 2, (za + zb) / 2), (width, 0.08, math.hypot(zb - za, yb - ya) * 0.96),
              (-ang, 0, 0), PLANK)
    # grinzile de sub punte si balustradele (rosii)
    for side in (-1, 1):
        x = BRIDGE_X + side * (width / 2 + 0.04)
        for k in range(planks):
            t0, t1 = k / planks, (k + 1) / planks
            za, ya = arc(t0)
            zb, yb = arc(t1)
            ang = math.degrees(math.atan2(yb - ya, zb - za))
            seg = math.hypot(zb - za, yb - ya)
            m.box((x, (ya + yb) / 2 - 0.12, (za + zb) / 2), (0.1, 0.22, seg), (-ang, 0, 0), LACQUER)
            m.box((x, (ya + yb) / 2 + 0.78, (za + zb) / 2), (0.09, 0.08, seg), (-ang, 0, 0), LACQUER)
            m.box((x, (ya + yb) / 2 + 0.42, (za + zb) / 2), (0.05, 0.05, seg), (-ang, 0, 0), LACQUER)
        for k in range(0, planks + 1, 4):
            z, y = arc(k / planks)
            m.box((x, y + 0.4, z), (0.12, 0.84, 0.12), region=LACQUER)
            m.cylinder((x, y + 0.86, z), 0.08, 0.1, region=BRONZE)        # capacele de bronz (giboshi)
            m.ellipsoid((x, y + 0.95, z), (0.07, 0.1, 0.07), 10, 6, region=BRONZE)
    # pilonii din apa (sunt si obstacole pentru fluid: PIERS in main.cpp)
    piers = []
    for t in (0.25, 0.75):
        z, y = arc(t)
        for side in (-1, 1):
            x = BRIDGE_X + side * 0.55
            m.cylinder((x, (y - 1.0) / 2, z), 0.13, y + 1.0, segments=12, region=LACQUER)
            piers.append((x, z))
    m.save(OUT / "pod.obj", "podul arcuit")
    return piers, (z0, z1, mid, rise)


def lantern():
    m = Model()
    m.cylinder((0, 0.08, 0), 0.42, 0.16, segments=6, region=STONE)
    m.cylinder((0, 0.22, 0), 0.30, 0.12, segments=6, radius_end=0.2, region=STONE)
    m.cylinder((0, 0.65, 0), 0.13, 0.8, segments=12, region=STONE)
    m.cylinder((0, 1.1, 0), 0.22, 0.1, segments=6, radius_end=0.36, region=STONE)
    m.cylinder((0, 1.2, 0), 0.36, 0.1, segments=6, region=STONE)
    # camera focului: 6 stalpi si ferestre de hartie
    for k in range(6):
        a = 2 * math.pi * (k + 0.5) / 6
        m.box((math.cos(a) * 0.27, 1.45, math.sin(a) * 0.27), (0.08, 0.4, 0.08), region=STONE)
    m.cylinder((0, 1.45, 0), 0.24, 0.38, segments=6, caps=False, region=PAPER)
    m.cylinder((0, 1.72, 0), 0.32, 0.14, segments=6, radius_end=0.6, region=STONE)
    m.cylinder((0, 1.86, 0), 0.62, 0.32, segments=6, radius_end=0.08, region=STONE)
    m.ellipsoid((0, 2.08, 0), (0.1, 0.14, 0.1), 10, 6, region=STONE)
    m.save(OUT / "felinar.obj", "felinarul de piatra")


def incense():
    m = Model()
    m.box((0, 0.25, 0), (1.3, 0.5, 1.3), region=STONE)
    m.box((0, 0.56, 0), (1.1, 0.12, 1.1), region=STONE)
    for k in range(3):
        a = 2 * math.pi * k / 3 + 0.3
        m.cylinder((math.cos(a) * 0.32, 0.75, math.sin(a) * 0.32), 0.06, 0.3, segments=8, radius_end=0.09, region=BRONZE)
    m.ellipsoid((0, 1.05, 0), (0.5, 0.34, 0.5), 20, 10, region=BRONZE)
    m.cylinder((0, 1.36, 0), 0.4, 0.1, segments=20, region=BRONZE)
    for side in (-1, 1):                                                       # torti
        m.cylinder((side * 0.52, 1.25, 0), 0.08, 0.22, segments=10, axis="z", region=BRONZE)
    # capacul cu acoperis (fumul iese pe sub acoperis)
    for k in range(4):
        a = 2 * math.pi * k / 4 + math.pi / 4
        m.box((math.cos(a) * 0.3, 1.55, math.sin(a) * 0.3), (0.06, 0.3, 0.06), region=BRONZE)
    m.cylinder((0, 1.78, 0), 0.62, 0.22, segments=4, radius_end=0.12, rot=(0, 45, 0), region=BRONZE)
    m.ellipsoid((0, 1.95, 0), (0.08, 0.12, 0.08), 10, 6, region=BRONZE)
    m.save(OUT / "vas_tamaie.obj", "vasul cu tamaie")


def limb(m, a, b, r0, r1, region, segments=10):
    """Cilindru (trunchi de con) intre punctele a si b."""
    c = tuple((a[i] + b[i]) / 2 for i in range(3))
    dx, dy, dz = (b[i] - a[i] for i in range(3))
    length = math.sqrt(dx * dx + dy * dy + dz * dz)
    h = math.hypot(dx, dz)
    # rotatia X inclina axa Y in planul YZ; rotatia Z o duce apoi spre X (ordinea din model_kit: X, Y, Z)
    rx = math.degrees(math.atan2(dz, dy)) if h > 1e-6 else 0.0
    yz = math.hypot(dy, dz)
    rz = -math.degrees(math.atan2(dx, yz))
    m.cylinder(c, r0, length * 1.04, segments=segments, radius_end=r1, rot=(rx, 0, rz), region=region)


def maple():
    m = Model()
    rng = random.Random(31)
    # trunchi usor aplecat, din 3 segmente, si crengi
    pts = [(0, 0, 0), (0.15, 1.0, 0.05), (0.35, 1.9, -0.1), (0.3, 2.6, 0.0)]
    for idx, (a, b) in enumerate(zip(pts, pts[1:])):
        limb(m, a, b, 0.17 - 0.03 * idx, 0.14 - 0.03 * idx, BARK)
    clusters = []
    for k in range(7):
        a = 2 * math.pi * k / 7 + rng.uniform(-0.3, 0.3)
        r = rng.uniform(0.8, 1.5)
        y = rng.uniform(2.2, 3.2)
        clusters.append((math.cos(a) * r + 0.3, y, math.sin(a) * r))
        limb(m, (0.3, y - 0.9, 0.0), clusters[-1], 0.07, 0.04, BARK, 6)
    clusters.append((0.3, 3.4, 0.0))
    for c in clusters:
        s = rng.uniform(0.85, 1.15)
        m.ellipsoid(c, (1.0 * s, 0.55 * s, 0.95 * s), 14, 8, region=MAPLE)
    m.save(OUT / "artar.obj", "artar japonez")


def pine():
    m = Model()
    rng = random.Random(41)
    pts = [(0, 0, 0), (0.4, 1.2, 0.1), (0.2, 2.4, -0.2), (0.6, 3.4, 0.0), (0.4, 4.2, 0.1)]
    for idx, (a, b) in enumerate(zip(pts, pts[1:])):
        limb(m, a, b, 0.22 - 0.04 * idx, 0.18 - 0.04 * idx, BARK)
    for k, y in enumerate((1.6, 2.4, 3.1, 3.8, 4.4)):
        a = k * 2.3
        r = 1.3 - k * 0.18
        cx, cz = math.cos(a) * r * 0.6 + 0.4, math.sin(a) * r * 0.6
        limb(m, (0.4, y - 0.3, 0.0), (cx, y, cz), 0.07, 0.04, BARK, 6)
        m.ellipsoid((cx, y, cz), (r * 0.95, 0.3, r * 0.8), 14, 6, region=PINE)
    m.ellipsoid((0.4, 4.75, 0.1), (0.6, 0.35, 0.55), 12, 6, region=PINE)
    m.save(OUT / "pin.obj", "pin taiat in nori")


def pavilion():
    m = Model()
    m.box((0, 0.25, 0), (3.6, 0.5, 3.6), region=STONE)
    m.box((0, 0.54, 0), (3.4, 0.08, 3.4), region=PLANK)
    for sx in (-1, 1):
        for sz in (-1, 1):
            m.box((sx * 1.5, 1.75, sz * 1.5), (0.16, 2.4, 0.16), region=DARKWOOD)
    for k in range(4):                                                         # grinzile de sus
        a = k * math.pi / 2
        c, s = math.cos(a), math.sin(a)
        m.box((c * 1.5, 2.9, s * 1.5), (0.14 if s else 3.2, 0.16, 3.2 if s else 0.14), region=DARKWOOD)
    m.box((0, 0.9, 1.0), (2.6, 0.08, 0.5), region=PLANK)                      # banca
    m.cylinder((0, 3.55, 0), 2.9, 1.3, segments=4, radius_end=0.1, rot=(0, 45, 0), region=TILE)
    m.cylinder((0, 3.0, 0), 2.95, 0.08, segments=4, rot=(0, 45, 0), region=DARKWOOD)
    m.ellipsoid((0, 4.25, 0), (0.18, 0.22, 0.18), 10, 6, region=BRONZE)
    m.save(OUT / "foisor.obj", "foisorul")


def fence():
    m = Model()
    for k in range(27):
        x = -2.0 + k * 0.15
        m.cylinder((x, 0.9, 0), 0.06, 1.8, segments=8, region=BAMBOO)
    for y in (0.4, 1.0, 1.55):
        for side in (-1, 1):
            m.cylinder((0, y, side * 0.08), 0.045, 4.05, axis="x", segments=8, region=BAMBOO)
    for x in (-2.0, 2.0):
        m.cylinder((x, 0.95, 0), 0.09, 1.9, segments=10, region=DARKWOOD)
    m.save(OUT / "gard.obj", "gard de bambus")


def deer_scarer():
    """Shishi-odoshi: originea la pivot (0.7 m deasupra solului); teava pe Z, capatul deschis spre -Z."""
    m = Model()
    for side in (-1, 1):
        m.cylinder((side * 0.13, 0.35, 0.0), 0.05, 0.9, segments=10, region=BAMBOO)
        m.cylinder((side * 0.13, 0.81, 0.0), 0.055, 0.03, segments=10, region=BAMBOO)
    m.cylinder((0, 0.72, 0), 0.02, 0.3, axis="x", segments=6, region=BAMBOO)  # axul
    # tubul care aduce apa (kakei), de pe stalpul din spate
    m.cylinder((0, 0.6, 0.95), 0.06, 1.2, segments=10, region=BAMBOO)
    m.cylinder((0, 1.18, 0.55), 0.035, 0.85, axis="z", segments=10, region=BAMBOO)
    # piatra pe care loveste capatul din spate
    rock(m, (0, 0.08, 0.5), (0.18, 0.12, 0.16), (0, 0, 0), STONE, 77)
    m.save(OUT / "bambus_cadru.obj", "cadrul sperietorii de bambus")

    t = Model()
    t.cylinder((0, 0, -0.15), 0.065, 1.0, axis="z", segments=14, region=BAMBOO)
    t.cylinder((0, 0, 0.12), 0.07, 0.03, axis="z", segments=14, region=BAMBOO)  # nodul
    t.save(OUT / "bambus_teava.obj", "teava sperietorii de bambus")


def leaf():
    """Frunza de artar (5 lobi), plata, in planul XZ, raza ~0.1 m; culoarea vine din instanta."""
    m = Model()
    pts = []
    for k in range(40):
        a = 2 * math.pi * k / 40
        lobe = abs(math.sin(2.5 * a))  # 5 lobi
        r = 0.035 + 0.075 * lobe ** 0.6
        if math.cos(a) < -0.9:
            r *= 0.5  # codita
        pts.append((math.cos(a) * r, 0.0, math.sin(a) * r))
    u0, v0, u1, v1 = SAND
    verts = [((0, 0.004, 0), (0, 1, 0), (0.5, 0.5))]
    verts += [((x, 0, z), (0, 1, 0), (0.5 + x * 4, 0.5 + z * 4)) for x, _, z in pts]
    faces = [[0, 1 + k, 1 + (k + 1) % len(pts)][::-1] for k in range(len(pts))]
    m._add(verts, faces, (0, 0, 0), (0, 0, 0), (u0 + 0.05, v0 + 0.05, u1 - 0.05, v1 - 0.05))
    m.save(OUT / "frunza.obj", "frunza de artar")


def placements(piers, span):
    rng = random.Random(9)
    lines = ["# tip x y z rotatie_y(grade) scara - generat de make_assets.py"]

    def add(kind, x, z, rot=0.0, scale=1.0, y=None):
        if y is None:
            y = ground_height(x, z)
        lines.append(f"{kind} {x:.3f} {y:.3f} {z:.3f} {rot:.1f} {scale:.3f}")

    # felinarele si vasul cu tamaie, pe mal
    for th, kind, extra in ((0.35, "felinar", 1.3), (2.45, "felinar", 1.2), (3.55, "vas_tamaie", 2.4)):
        x, z = pond_point(th, extra)
        add(kind, x, z, rng.uniform(0, 60))
    x, z = pond_point(5.35, 3.2)
    add("foisor", x, z, math.degrees(-5.35) + 90)
    # sperietoarea de bambus: pe mal, cu teava spre iaz
    th = 1.25
    x, z = pond_point(th, 0.55)
    add("bambus", x, z, 90 - math.degrees(th))
    # copacii: artari langa iaz, pini mai departe
    for k in range(7):
        th = 2 * math.pi * k / 7 + rng.uniform(-0.2, 0.2)
        x, z = pond_point(th, rng.uniform(3.5, 6.0))
        add("artar" if k % 2 == 0 else "pin", x, z, rng.uniform(0, 360), rng.uniform(0.9, 1.2))
    for k in range(16):
        a = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(15, 30)
        add("pin" if rng.random() < 0.6 else "artar", math.cos(a) * r, math.sin(a) * r, rng.uniform(0, 360),
            rng.uniform(1.0, 1.6))
    # gardul de bambus pe un arc in spatele gradinii
    r = 13.5
    a = math.radians(200)
    while a < math.radians(340):
        x, z = math.cos(a) * r, math.sin(a) * r
        add("gard", x, z, -math.degrees(a) - 90)
        a += 4.0 / r
    # pietre decorative pe pajiste
    for k in range(14):
        a = rng.uniform(0, 2 * math.pi)
        x, z = pond_point(a, rng.uniform(1.2, 8.0))
        s = rng.uniform(0.25, 0.6)
        add("piatra", x, z, rng.uniform(0, 360), s, ground_height(x, z) + s * 0.15)
    # pietrele de trecere din iaz (obstacole pentru fluid)
    for x, z, s in ((2.6, -1.4, 0.45), (3.4, -0.6, 0.38), (4.1, 0.3, 0.42), (0.6, 2.8, 0.55)):
        add("treapta", x, z, rng.uniform(0, 360), s, -0.05)
    for x, z in piers:
        lines.append(f"pilon {x:.3f} 0 {z:.3f} 0 0.13")
    z0, z1, mid, rise = span
    lines.append(f"# podul: x = {BRIDGE_X}, z de la {z0:.2f} la {z1:.2f}, inaltimea arcului {rise}")
    (OUT / "plasare.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"plasare.txt: {len(lines) - 1} obiecte")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    atlas()
    ground_textures()
    terrain()
    stones()
    piers, span = bridge()
    lantern()
    incense()
    maple()
    pine()
    pavilion()
    fence()
    deer_scarer()
    leaf()
    placements(piers, span)


if __name__ == "__main__":
    main()
