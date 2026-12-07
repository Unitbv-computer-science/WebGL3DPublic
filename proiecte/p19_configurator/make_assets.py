#!/usr/bin/env python3
"""Genereaza modelele si texturile proiectului 19 in assets/ (rulati din radacina repository-ului).

  python proiecte/p19_configurator/make_assets.py

Masina este un SUV compact generic (fara sigle), modelat din sectiuni transversale (loft): partea de jos a
caroseriei (laterale cu arcade de roata, umeri, capota), habitaclul (geamuri, stalpi, plafon) si fetele din
fata/spate. Coordonatele: metri, originea la sol sub centrul masinii, fata spre -Z, X spre dreapta.
Lungime 4.34 m, latime 1.80 m, inaltime 1.64 m, ampatament 2.67 m (puntea fata la z = -1.32, spate la 1.35).

Piese (fiecare se poate misca separat; cele mobile au originea in balama):
  caroserie.obj      partea fixa: laterale, aripi, plafon, stalpi, parbriz, bara fata/spate, faruri, lampi
  usa_fs/ss/fd/sd    usile (fata/spate, stanga/dreapta); balamaua (originea) la muchia din fata, pe exterior
  capota.obj         balamaua la marginea dinspre parbriz (0, 1.0, -0.80)
  hayon.obj          haionul cu luneta; balamaua la plafon (0, 1.62, 1.80)
  interior.obj       podeaua, bordul, scaunele, consola, captuseala portbagajului; motor.obj (sub capota)
  volan.obj          volanul (centrul in origine, axa pe Z)
  anvelopa.obj, janta1/2/3.obj, frana.obj (disc + etrier): axa rotii pe X, fata exterioara spre +X
  bare.obj           barele longitudinale de pe plafon (optiune)
  sala.obj, podea.obj, platou.obj   showroom-ul (24 x 16 x 6 m) si platoul rotativ (raza 3.2 m)
  piata.obj          pavajul pentru scena de exterior

Texturi:
  masina.png    atlas 4 x 4 (culoarea de baza): vopsea (alba, colorata in shader), plastic negru, crom, geam,
                far, stop, grila, numar, anvelopa, janta, janta inchisa, etrier, tapiterie, bord, mocheta, semnalizare
  material.png  acelasi atlas: R = metalic, G = rugozitate, B = ce culoare aleasa se aplica (255 vopseaua,
                170 janta, 85 etrierul, 40 tapiteria), A = cat lumineaza (farurile, stopurile)
  sala.png (atlasul showroom-ului 2 x 2), podea.png (gresie lustruita), piata.png (pavaj)
Sunetele se genereaza cu: python tools/sound_kit.py p19_configurator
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

# ---------------------------------------------------------------------------------------------
# Atlasul masinii (4 x 4 celule de 128 px)


def cell(i, j, n=4):
    e = 0.012
    return (i / n + e, j / n + e, (i + 1) / n - e, (j + 1) / n - e)


PAINT, BLACK, CHROME, GLASS = cell(0, 3), cell(1, 3), cell(2, 3), cell(3, 3)
HEAD, TAIL, GRILLE, PLATE = cell(0, 2), cell(1, 2), cell(2, 2), cell(3, 2)
TYRE, RIM, RIMDARK, CALIPER = cell(0, 1), cell(1, 1), cell(2, 1), cell(3, 1)
FABRIC, DASH, CARPET, INDIC = cell(0, 0), cell(1, 0), cell(2, 0), cell(3, 0)

# (metalic, rugozitate, selector culoare, emisie) pentru fiecare celula
MATERIALS = {
    (0, 3): (0, 90, 255, 0),     # vopsea (parametrii reali vin din shader)
    (1, 3): (0, 120, 0, 0),      # plastic negru lucios (stalpi, ornamente)
    (2, 3): (255, 40, 0, 0),     # crom
    (3, 3): (0, 10, 0, 0),       # geam
    (0, 2): (180, 30, 0, 255),   # far
    (1, 2): (0, 40, 0, 255),     # stop
    (2, 2): (60, 110, 0, 0),     # grila
    (3, 2): (0, 160, 0, 0),      # numar
    (0, 1): (0, 220, 0, 0),      # anvelopa
    (1, 1): (255, 70, 170, 0),   # janta (colorata)
    (2, 1): (220, 60, 0, 0),     # janta inchisa / disc
    (3, 1): (40, 90, 85, 0),     # etrier (colorat)
    (0, 0): (0, 235, 40, 0),     # tapiterie (colorata)
    (1, 0): (0, 200, 0, 0),      # bord, plastic interior
    (2, 0): (0, 250, 0, 0),      # mocheta
    (3, 0): (0, 40, 0, 255),     # semnalizare
}


def box_px(i, j, size=128, n=4):
    return (i * size, (n - 1 - j) * size, i * size + size, (n - 1 - j) * size + size)


def noise_fill(d, box, base, amount, rng, step=2):
    x0, y0, x1, y1 = box
    for y in range(y0, y1, step):
        for x in range(x0, x1, step):
            c = rng.randint(-amount, amount)
            d.rectangle([x, y, x + step - 1, y + step - 1], fill=tuple(max(0, min(255, v + c)) for v in base))


def font(size):
    for name in ("DejaVuSans-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def car_textures():
    rng = random.Random(19)
    img = Image.new("RGB", (512, 512))
    d = ImageDraw.Draw(img)
    d.rectangle(box_px(0, 3), fill=(245, 245, 245))
    noise_fill(d, box_px(1, 3), (18, 18, 20), 3, rng)
    x0, y0, x1, y1 = box_px(2, 3)                          # crom: gradient vertical
    for y in range(y0, y1):
        v = int(200 + 40 * math.sin((y - y0) / 128 * math.pi))
        d.line([x0, y, x1, y], fill=(v, v, v + 4))
    d.rectangle(box_px(3, 3), fill=(40, 52, 58))           # geam (alfa in shader)
    # far: reflector cu lentile si banda de lumini de zi
    x0, y0, x1, y1 = box_px(0, 2)
    d.rectangle([x0, y0, x1, y1], fill=(30, 32, 36))
    for k, cx in enumerate((x0 + 34, x0 + 84)):
        d.ellipse([cx - 22, y0 + 36, cx + 22, y0 + 80], fill=(150, 155, 165))
        d.ellipse([cx - 14, y0 + 44, cx + 14, y0 + 72], fill=(235, 240, 250))
    d.rectangle([x0 + 6, y0 + 12, x1 - 6, y0 + 24], fill=(250, 252, 255))   # lumina de zi (sus)
    d.rectangle([x0 + 6, y0 + 96, x1 - 50, y0 + 112], fill=(255, 170, 30))  # semnalizarea
    # stop: rosu cu segmente
    x0, y0, x1, y1 = box_px(1, 2)
    d.rectangle([x0, y0, x1, y1], fill=(90, 8, 10))
    for k in range(6):
        d.rectangle([x0 + 6 + k * 20, y0 + 14, x0 + 20 + k * 20, y0 + 70], fill=(220, 20, 25))
    d.rectangle([x0 + 6, y0 + 84, x1 - 6, y0 + 112], fill=(200, 200, 200))  # mers inapoi
    # grila: fagure
    x0, y0, x1, y1 = box_px(2, 2)
    d.rectangle([x0, y0, x1, y1], fill=(12, 12, 14))
    for row in range(10):
        for col in range(9):
            cx = x0 + 8 + col * 14 + (7 if row % 2 else 0)
            cy = y0 + 7 + row * 12.5
            d.polygon([(cx - 5, cy), (cx, cy - 5), (cx + 5, cy), (cx, cy + 5)], fill=(48, 48, 52))
    # numarul de inmatriculare (generic)
    x0, y0, x1, y1 = box_px(3, 2)
    d.rectangle([x0, y0, x1, y1], fill=(250, 250, 250))
    d.rectangle([x0, y0, x1, y1], outline=(0, 0, 0), width=4)
    d.rectangle([x0 + 4, y0 + 4, x0 + 22, y1 - 4], fill=(20, 60, 170))
    d.text((x0 + 8, y0 + 50), "RO", fill=(255, 255, 255), font=font(9))
    d.text((x0 + 26, y0 + 36), "BV19", fill=(0, 0, 0), font=font(30))
    d.text((x0 + 40, y0 + 72), "WEB", fill=(0, 0, 0), font=font(26))
    # anvelopa: profilul (benzile pe circumferinta = u, latimea = v)
    x0, y0, x1, y1 = box_px(0, 1)
    d.rectangle([x0, y0, x1, y1], fill=(20, 20, 21))
    for k in range(32):
        x = x0 + k * 4
        d.line([x, y0 + 30, x + 2, y0 + 60], fill=(8, 8, 8), width=2)
        d.line([x, y1 - 30, x + 2, y1 - 60], fill=(8, 8, 8), width=2)
    d.rectangle([x0, y0 + 62, x1, y0 + 66], fill=(8, 8, 8))
    d.rectangle([x0, y0, x1, y0 + 20], fill=(32, 32, 33))  # flancul
    d.rectangle([x0, y1 - 20, x1, y1], fill=(32, 32, 33))
    noise_fill(d, box_px(1, 1), (225, 228, 232), 5, rng)   # janta (colorata in shader)
    noise_fill(d, box_px(2, 1), (70, 72, 76), 6, rng)      # disc de frana, janta inchisa
    d.rectangle(box_px(3, 1), fill=(240, 240, 240))        # etrier (colorat)
    x0, y0, x1, y1 = box_px(0, 0)                          # tapiterie: material textil cu cusaturi
    noise_fill(d, (x0, y0, x1, y1), (205, 205, 205), 10, rng)
    for x in range(x0 + 16, x1, 32):
        d.line([x, y0, x, y1], fill=(150, 150, 150), width=2)
    noise_fill(d, box_px(1, 0), (34, 34, 37), 4, rng)
    noise_fill(d, box_px(2, 0), (40, 40, 42), 10, rng, 1)
    x0, y0, x1, y1 = box_px(3, 0)
    d.rectangle([x0, y0, x1, y1], fill=(255, 150, 20))
    img = img.filter(ImageFilter.SMOOTH)
    img.save(OUT / "masina.png")

    mat = Image.new("RGBA", (512, 512))
    md = ImageDraw.Draw(mat)
    for (i, j), v in MATERIALS.items():
        md.rectangle(box_px(i, j), fill=v)
    # in far, doar becurile si banda de zi lumineaza
    x0, y0, x1, y1 = box_px(0, 2)
    md.rectangle([x0, y0, x1, y1], fill=(180, 30, 0, 0))
    md.rectangle([x0 + 6, y0 + 12, x1 - 6, y0 + 24], fill=(0, 30, 0, 255))
    for cx in (x0 + 34, x0 + 84):
        md.ellipse([cx - 14, y0 + 44, cx + 14, y0 + 72], fill=(0, 20, 0, 255))
    x0, y0, x1, y1 = box_px(1, 2)
    md.rectangle([x0, y0, x1, y1], fill=(0, 40, 0, 40))
    for k in range(6):
        md.rectangle([x0 + 6 + k * 20, y0 + 14, x0 + 20 + k * 20, y0 + 70], fill=(0, 40, 0, 255))
    mat.save(OUT / "material.png")


# ---------------------------------------------------------------------------------------------
# Unelte de geometrie


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def norm(a):
    length = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / length, a[1] / length, a[2] / length)


def lerp(a, b, t):
    return a + (b - a) * t


class Builder:
    """Triunghiuri cu UV-uri direct in atlas; orienteaza fetele dupa normalele varfurilor."""

    def __init__(self, origin=(0.0, 0.0, 0.0)):
        self.m = Model()
        self.origin = origin

    def quad(self, vs, region=None, uvs=None):
        """vs: 4 tuple (p, n); uvs: 4 tuple (u, v) in [0,1] in celula (implicit: centrul celulei)."""
        pts = [p for p, _ in vs]
        # sar peste patrulaterele degenerate (randurile prinse la aceeasi inaltime)
        area = norm(cross(sub(pts[2], pts[0]), sub(pts[3], pts[1])))
        if dot(cross(sub(pts[2], pts[0]), sub(pts[3], pts[1])), cross(sub(pts[2], pts[0]), sub(pts[3], pts[1]))) < 1e-12:
            return
        u0, v0, u1, v1 = region
        if uvs is None:
            uvs = [(0.5, 0.5)] * 4
        verts = []
        for (p, n), (u, v) in zip(vs, uvs):
            q = sub(p, self.origin)
            verts.append((q, n, (u0 + (u1 - u0) * u, v0 + (v1 - v0) * v)))
        navg = (sum(n[0] for _, n in vs), sum(n[1] for _, n in vs), sum(n[2] for _, n in vs))
        face = [0, 1, 2, 3] if dot(area, navg) >= 0 else [3, 2, 1, 0]
        self.m._add(verts, [face], (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))

    def tri(self, vs, region, uvs=None):
        a, b, c = vs
        self.quad([a, b, c, c], region, None if uvs is None else [uvs[0], uvs[1], uvs[2], uvs[2]])

    def grid(self, f, us, vs, region, hint, mat=None, uvmap=None, eps=1e-4):
        """Suprafata parametrica f(u, v) -> punct; normala din derivatele numerice, orientata dupa hint(u, v).
        mat(u0, u1, v0, v1) -> regiunea patrulaterului (sau None = sare); uvmap(u, v) -> uv in celula."""
        def normal(u, v):
            du = sub(f(u + eps, v), f(u - eps, v))
            dv = sub(f(u, v + eps), f(u, v - eps))
            n = cross(du, dv)
            if dot(n, n) < 1e-20:
                du = sub(f(u + 10 * eps, v), f(u - 10 * eps, v))
                dv = sub(f(u, v + 10 * eps), f(u, v - 10 * eps))
                n = cross(du, dv)
            n = norm(n)
            if dot(n, hint(u, v)) < 0:
                n = (-n[0], -n[1], -n[2])
            return n
        cache = {}
        for i in range(len(us) - 1):
            for j in range(len(vs) - 1):
                r = region if mat is None else mat(us[i], us[i + 1], vs[j], vs[j + 1])
                if r is None:
                    continue
                corners = [(us[i], vs[j]), (us[i + 1], vs[j]), (us[i + 1], vs[j + 1]), (us[i], vs[j + 1])]
                vv = []
                for c in corners:
                    if c not in cache:
                        cache[c] = (f(*c), normal(*c))
                    vv.append(cache[c])
                self.quad(vv, r, None if uvmap is None else [uvmap(*c) for c in corners])

    def box(self, center, size, region, rot=(0, 0, 0)):
        c = sub(center, self.origin)
        self.m.box(c, size, rot, region)

    def cylinder(self, center, radius, length, axis, region, segments=20, **kw):
        c = sub(center, self.origin)
        self.m.cylinder(c, radius, length, axis, segments, region=region, **kw)

    def save(self, name, comment):
        self.m.save(OUT / name, comment)
        print(f"  {name}: {len(self.m.v)} varfuri, {len(self.m.faces)} fete")


def linspace(a, b, n):
    return [a + (b - a) * i / n for i in range(n + 1)]


def merge(*lists, tol=1e-4):
    vals = sorted(v for lst in lists for v in lst)
    out = []
    for v in vals:
        if not out or v - out[-1] > tol:
            out.append(v)
    return out


def within(vals, a, b):
    return [v for v in vals if a - 1e-9 <= v <= b + 1e-9]


# ---------------------------------------------------------------------------------------------
# Forma caroseriei

L0, L1 = -2.17, 2.17
FA, RA = -1.32, 1.35          # puntile
WR, AR = 0.35, 0.44           # raza rotii, raza arcadei
SH = 0.10                     # raza umarului
CROWN = 0.025                 # bombarea capotei / plafonului
WS0, WS1 = -0.70, -0.02       # baza si varful parbrizului
RG0, RG1 = 1.80, 2.06         # varful si baza lunetei
ROOF_Y, ROOF_X = 1.60, 0.70   # muchia plafonului
FD = (-0.70, 0.35)            # usa din fata (z)
RD = (0.35, 1.06)             # usa din spate
GAP = 0.004
HOOD = (-2.02, -0.80)
BUMPER_Y = 0.52               # sub aceasta inaltime, bara (plastic negru) la fata si la spate
CLAD_Y = 0.45                 # pragurile negre


def half_w(z):
    w = 0.90
    rf = 0.28
    zf = L0 + rf
    if z < zf:
        d = zf - z
        w = 0.90 - rf + math.sqrt(max(rf * rf - d * d, 0.0))
    rr = 0.24
    zr = L1 - rr
    if z > zr:
        d = z - zr
        w = 0.90 - rr + math.sqrt(max(rr * rr - d * d, 0.0))
    return w


def bottom(z):
    b = 0.30
    if z < FA - AR:
        b = 0.30 + 0.10 * ((FA - AR - z) / (FA - AR - L0)) ** 1.5
    if z > RA + AR:
        b = 0.30 + 0.12 * ((z - RA - AR) / (L1 - RA - AR)) ** 1.5
    for zc in (FA, RA):
        d = z - zc
        if abs(d) < AR:
            b = max(b, WR + math.sqrt(AR * AR - d * d))
    return b


def top_edge(z):
    """Inaltimea la care umarul devine orizontal (linia centurii / marginea capotei)."""
    if z < WS0:
        u = (z - L0) / (WS0 - L0)
        return 0.91 + 0.10 * (1 - (1 - u) ** 2.6)
    return 1.01 + 0.04 * (z - WS0) / (L1 - WS0)


def side_top(z):
    return top_edge(z) - SH


def side_x(z, y):
    """Semi-latimea lateralei la inaltimea y (usor bombata, maxima la 0.62 m)."""
    u = (y - 0.62) / 0.36
    return half_w(z) * (1.0 - 0.035 * u * u)


def shoulder_c(z):
    return side_x(z, side_top(z)) - SH


def side_pt(z, y, s):
    return (s * side_x(z, y), y, z)


def shoulder_pt(z, a, s):
    c = shoulder_c(z)
    return (s * (c + SH * math.cos(a)), side_top(z) + SH * math.sin(a), z)


def top_pt(z, u):
    c = shoulder_c(z)
    return (u * c, top_edge(z) + CROWN * (1 - u * u), z)


SIDE_Y = [0.30, 0.34, 0.38, 0.42, CLAD_Y, 0.49, BUMPER_Y, 0.56, 0.60, 0.64, 0.68, 0.72, 0.76, 0.80, 0.84, 0.88,
          0.92, 0.96, 1.0]
SHOULDER_A = linspace(0.0, math.pi / 2, 6)
TOP_U = linspace(-1.0, 1.0, 12)


def side_rows(z):
    b, t = bottom(z), side_top(z)
    return [min(max(y, b), t) for y in SIDE_Y]


def stations(a, b, step=0.03):
    zs = linspace(a, b, max(1, int(round((b - a) / step))))
    for zc in (FA, RA):  # esantionare deasa pe arcade
        zs += [zc + AR * math.cos(math.pi * k / 24) for k in range(25)]
    zs += [L0 + 0.28 * (1 - math.cos(math.pi / 2 * k / 8)) for k in range(9)]
    zs += [L1 - 0.24 * (1 - math.cos(math.pi / 2 * k / 8)) for k in range(9)]
    return within(merge(zs, [a, b]), a, b)


def lower_side(bld, z0, z1, s, clad=True):
    """Laterala si umarul (partea de jos a caroseriei) intre z0 si z1, pe partea s (-1 stanga, 1 dreapta)."""
    zs = stations(z0, z1)
    # laterala: grila (z, indexul randului); randurile sunt prinse intre prag/arcada si umar
    rows = list(range(len(SIDE_Y)))

    def f(z, r):
        k = int(math.floor(r))
        k = min(max(k, 0), len(SIDE_Y) - 2)
        t = r - k
        ys = side_rows(z)
        y = ys[k] + (ys[k + 1] - ys[k]) * t
        return side_pt(z, y, s)

    def mat(za, zb, ra, rb):
        y = SIDE_Y[int(round(ra))]
        if clad and y < CLAD_Y - 1e-6:
            return BLACK
        if (za + zb) / 2 < FA - AR or (za + zb) / 2 > RA + AR:
            if y < BUMPER_Y - 1e-6:
                return BLACK
        return PAINT

    # normala: din functia analitica (nu din randurile prinse)
    def fs(z, y):
        return side_pt(z, y, s)

    def hint(z, y):
        return (s, 0.0, 0.0)

    cacheN = {}

    def normal(z, y):
        key = (z, y)
        if key not in cacheN:
            e = 1e-4
            n = norm(cross(sub(fs(z + e, y), fs(z - e, y)), sub(fs(z, y + e), fs(z, y - e))))
            if n[0] * s < 0:
                n = (-n[0], -n[1], -n[2])
            cacheN[key] = n
        return cacheN[key]

    for i in range(len(zs) - 1):
        za, zb = zs[i], zs[i + 1]
        ya, yb = side_rows(za), side_rows(zb)
        for k in range(len(SIDE_Y) - 1):
            r = mat(za, zb, k, k + 1)
            q = [(za, ya[k]), (zb, yb[k]), (zb, yb[k + 1]), (za, ya[k + 1])]
            bld.quad([(fs(z, y), normal(z, y)) for z, y in q], r)
    # umarul
    bld.grid(lambda z, a: shoulder_pt(z, a, s), zs, SHOULDER_A, PAINT,
             lambda z, a: (s * math.cos(a), math.sin(a), 0.0))
    # muchia de jos (pragul): o fasie orizontala spre interior, ca sa nu se vada prin caroserie
    for i in range(len(zs) - 1):
        za, zb = zs[i], zs[i + 1]
        pa, pb = side_pt(za, bottom(za), s), side_pt(zb, bottom(zb), s)
        ia = (s * (side_x(za, bottom(za)) - 0.08), bottom(za), za)
        ib = (s * (side_x(zb, bottom(zb)) - 0.08), bottom(zb), zb)
        n = (0.0, -1.0, 0.0)
        bld.quad([(pa, n), (pb, n), (ib, n), (ia, n)], BLACK)


def top_surface(bld, z0, z1, region):
    bld.grid(top_pt, stations(z0, z1), TOP_U, region, lambda z, u: (0.0, 1.0, 0.0))


def cap_outline(z):
    """Conturul sectiunii la capat (jumatatea stanga, de jos in sus): lista (x, y), x pozitiv."""
    pts = [(side_x(z, y), y) for y in side_rows(z)]
    pts += [(shoulder_c(z) + SH * math.cos(a), side_top(z) + SH * math.sin(a)) for a in SHOULDER_A[1:]]
    pts += [(u * shoulder_c(z), top_edge(z) + CROWN * (1 - u * u)) for u in TOP_U if u > 0][::-1][1:]
    pts.append((0.0, top_edge(z) + CROWN))
    clean = []
    for p in pts:
        if not clean or abs(p[1] - clean[-1][1]) > 1e-5 or abs(p[0] - clean[-1][0]) > 1e-5:
            clean.append(p)
    return clean


def cap(bld, z, nz, y_min=-1.0, y_max=9.0, rule=None):
    """Fata de la capat (z = L0 sau L1): randuri orizontale intre conturul stang si cel drept."""
    pts = cap_outline(z)
    n = (0.0, 0.0, nz)
    cols = linspace(-1.0, 1.0, 10)
    for k in range(len(pts) - 1):
        (xa, ya), (xb, yb) = pts[k], pts[k + 1]
        if ya < y_min - 1e-6 or yb > y_max + 1e-6:
            continue
        if yb - ya < 1e-6:
            continue
        r = rule(ya, yb) if rule else PAINT
        for c in range(len(cols) - 1):
            u0, u1 = cols[c], cols[c + 1]
            bld.quad([((u0 * xa, ya, z), n), ((u1 * xa, ya, z), n), ((u1 * xb, yb, z), n), ((u0 * xb, yb, z), n)], r)


# Habitaclul (geamuri si stalpi)

def gh_base(z):
    return top_edge(z), shoulder_c(z)


def ws_line(z):
    return lerp(top_edge(WS0), ROOF_Y, (z - WS0) / (WS1 - WS0))


def rg_line(z):
    return lerp(ROOF_Y, top_edge(RG1), (z - RG0) / (RG1 - RG0))


def gh_top(z):
    if z < WS1:
        return ws_line(z)
    if z > RG0:
        return rg_line(z)
    return ROOF_Y


def gh_x(z, y):
    yb, xb = gh_base(z)
    t = (y - yb) / max(ROOF_Y - yb, 1e-6)
    return lerp(xb, ROOF_X, t)


GH_ROWS = 7


def gh_rows(z):
    yb, yt = top_edge(z), gh_top(z)
    a = min(yb + 0.03, yt)
    c = max(yt - 0.06, a)
    return [yb] + [lerp(a, c, k / (GH_ROWS - 1)) for k in range(GH_ROWS)] + [yt]


WINDOWS = [(WS0, 0.28), (0.43, 0.99), (1.13, 1.74)]


def greenhouse_side(bld, z0, z1, s, part):
    """part: 'door' (geamul si rama de jos), 'body' (stalpii si rama de sus) sau 'all'."""
    zs = merge(stations(z0, z1, 0.03), within([w for ab in WINDOWS for w in ab], z0, z1), [z0, z1])
    zs = within(zs, z0, z1)
    nrow = GH_ROWS + 2

    def pt(z, k):
        return (s * gh_x(z, gh_rows(z)[k]), gh_rows(z)[k], z)

    def normal(z, y):
        e = 1e-4
        f = lambda zz, yy: (s * gh_x(zz, yy), yy, zz)  # noqa: E731
        n = norm(cross(sub(f(z + e, y), f(z - e, y)), sub(f(z, y + e), f(z, y - e))))
        return n if n[0] * s > 0 else (-n[0], -n[1], -n[2])

    for i in range(len(zs) - 1):
        za, zb = zs[i], zs[i + 1]
        zm = (za + zb) / 2
        in_window = any(a <= zm <= b for a, b in WINDOWS)
        for k in range(nrow - 1):
            upper = k == nrow - 2
            if part == "door" and upper:
                continue
            if part == "body" and not upper and any(a <= zm <= b for a, b in (FD, RD)):
                continue
            glass = in_window and 1 <= k < nrow - 2
            r = GLASS if glass else BLACK
            if upper and ROOF_Y - 0.02 < gh_rows(zm)[k + 1] and WS1 <= zm <= RG0:
                r = PAINT
            ra, rb = gh_rows(za), gh_rows(zb)
            q = [(za, k, ra), (zb, k, rb), (zb, k + 1, rb), (za, k + 1, ra)]
            bld.quad([((s * gh_x(z, rr[kk]), rr[kk], z), normal(z, rr[kk])) for z, kk, rr in q], r)


def windshield(bld):
    def f(v, u):
        z = lerp(WS0, WS1, v)
        y = ws_line(z)
        x = gh_x(z, y)
        return (u * x, y, z - 0.05 * (1 - u * u) * math.sin(math.pi * v) * 0.6 - 0.02 * (1 - u * u))

    def mat(v0, v1, u0, u1):
        return BLACK if v0 < 0.06 - 1e-6 or v1 > 0.96 + 1e-6 or abs(u0) > 0.97 or abs(u1) > 0.97 else GLASS

    bld.grid(f, merge(linspace(0, 1, 10), [0.06, 0.96]), merge(linspace(-1, 1, 16), [-0.97, 0.97]), GLASS,
             lambda v, u: (0.0, 0.7, -0.7), mat)


def roof(bld, inner=False):
    def f(z, u):
        return (u * ROOF_X, ROOF_Y + 0.04 * (1 - u * u) - (0.012 if inner else 0.0), z)

    zs = linspace(WS1, RG0, 30)
    if inner:
        bld.grid(f, zs, linspace(-1, 1, 8), FABRIC, lambda z, u: (0.0, -1.0, 0.0))
    else:
        bld.grid(f, zs, linspace(-1, 1, 16), PAINT, lambda z, u: (0.0, 1.0, 0.0))


def rear_glass(bld):
    def f(v, u):
        z = lerp(RG0, RG1, v)
        y = rg_line(z)
        x = gh_x(z, y)
        return (u * x, y, z + 0.015 * (1 - u * u))

    def mat(v0, v1, u0, u1):
        return BLACK if v0 < 0.08 - 1e-6 or v1 > 0.9 + 1e-6 or abs(u0) > 0.9 or abs(u1) > 0.9 else GLASS

    bld.grid(f, merge(linspace(0, 1, 6), [0.08, 0.9]), merge(linspace(-1, 1, 12), [-0.9, 0.9]), GLASS,
             lambda v, u: (0.0, 0.6, 0.8), mat)


def decal_side(bld, s, z0, z1, y0, y1, region, off=0.004):
    """Un 'abtibild' care urmareste laterala (stopurile de pe colturi, ornamentele)."""
    def f(z, y):
        return (s * (side_x(z, y) + off), y, z)

    bld.grid(f, linspace(z0, z1, 6), linspace(y0, y1, 2), region, lambda z, y: (s, 0.0, 0.0),
             uvmap=lambda z, y: ((z - z0) / (z1 - z0) if s > 0 else (z1 - z) / (z1 - z0), (y - y0) / (y1 - y0)))


def decal_cap(bld, z, nz, x0, x1, y0, y1, region, off=0.004, flip=False):
    zz = z + nz * off
    n = (0.0, 0.0, nz)
    if nz < 0:  # privita din fata, axa X e spre stanga
        flip = not flip
    uv = [(0, 0), (1, 0), (1, 1), (0, 1)]
    if flip:
        uv = [(1, 0), (0, 0), (0, 1), (1, 1)]
    bld.quad([((x0, y0, zz), n), ((x1, y0, zz), n), ((x1, y1, zz), n), ((x0, y1, zz), n)], region, uv)


def arch_flare(bld, s, zc):
    """Bordura neagra a arcadei: un inel care urmareste laterala, de la raza AR la AR + 0.07."""
    angles = linspace(0.0, math.pi, 24)

    def f(a, r):
        z = zc + r * math.cos(a)
        y = WR + r * math.sin(a)
        y = max(y, 0.30)
        return (s * (side_x(z, y) + 0.012), y, z)

    bld.grid(f, angles, [AR - 0.001, AR + 0.07], BLACK, lambda a, r: (s, 0.0, 0.0))

    # muchia exterioara a bordurii si captuseala arcadei
    def g(a, d):
        z = zc + AR * math.cos(a)
        y = max(WR + AR * math.sin(a), 0.30)
        x = side_x(z, y) + 0.012 - d
        return (s * x, y, z)

    bld.grid(g, angles, [0.0, 0.30], BLACK, lambda a, d: (0.0, -math.sin(a), -math.cos(a)))


# ---------------------------------------------------------------------------------------------
# Piesele masinii

HINGE_FD = (0.88, 0.0, FD[0])
HINGE_RD = (0.88, 0.0, RD[0])
HINGE_HOOD = (0.0, 1.0, HOOD[1])
HINGE_TAIL = (0.0, 1.62, RG0)


def body():
    b = Builder()
    for s in (-1, 1):
        lower_side(b, L0, FD[0] - GAP, s)
        lower_side(b, RD[1] + GAP, L1, s)
        greenhouse_side(b, WS0, FD[1] - GAP, s, "body")
        greenhouse_side(b, FD[1] - GAP, FD[1] + GAP, s, "all")
        greenhouse_side(b, FD[1] + GAP, RD[1] - GAP, s, "body")
        greenhouse_side(b, RD[1] - GAP, RG1, s, "all")
        arch_flare(b, s, FA)
        arch_flare(b, s, RA)
        # stopurile de pe colturi si semnalizarea de pe aripa
        decal_side(b, s, 1.93, 2.15, 0.82, 0.98, TAIL)
        decal_side(b, s, -1.80, -1.66, 0.80, 0.83, INDIC)
        # ornament cromat pe prag
        decal_side(b, s, -0.80, 0.90, 0.40, 0.415, CHROME, 0.01)
    # nasul, gura de aerisire de sub parbriz, capatul din fata
    top_surface(b, L0, HOOD[0] - GAP, PAINT)
    top_surface(b, HOOD[1] + GAP, WS0, BLACK)
    cap(b, L0, -1.0, rule=lambda ya, yb: BLACK if yb <= BUMPER_Y + 1e-6 else PAINT)
    cap(b, L1, 1.0, y_max=0.62, rule=lambda ya, yb: BLACK if yb <= BUMPER_Y + 1e-6 else PAINT)
    windshield(b)
    roof(b)
    roof(b, inner=True)
    # fata: faruri, grila, numar, scut
    for s in (-1, 1):
        decal_cap(b, L0, -1.0, s * 0.25, s * 0.58, 0.72, 0.87, HEAD, flip=s < 0)
        decal_cap(b, L0, -1.0, s * 0.40, s * 0.56, 0.38, 0.44, HEAD, flip=s < 0)  # proiectoare de ceata
    decal_cap(b, L0, -1.0, -0.23, 0.23, 0.55, 0.84, GRILLE)
    decal_cap(b, L0, -1.0, -0.26, 0.26, 0.45, 0.53, PLATE)
    decal_cap(b, L0, -1.0, -0.34, 0.34, 0.36, 0.42, CHROME)
    decal_cap(b, L1, 1.0, -0.36, 0.36, 0.38, 0.44, CHROME)
    # stalpul B (ramane cand se deschid usile; usile il acopera cand sunt inchise)
    for s in (-1, 1):
        def bpillar(z, y, s=s):
            return (s * (gh_x(z, y) - 0.008), y, z)
        b.grid(bpillar, linspace(0.30, 0.40, 2), linspace(top_edge(0.35), ROOF_Y - 0.005, 4), BLACK,
               lambda z, y, s=s: (s, 0.0, 0.0))
        b.box((s * 0.82, 0.70, 0.35), (0.06, 0.62, 0.09), DASH)
    # dedesubt (negru)
    b.box((0, 0.30, 0), (1.6, 0.02, 4.0), DASH)
    b.save("caroserie.obj", "SUV compact - caroseria (partea fixa)")


def door(name, zr, s, front):
    hinge = (s * HINGE_FD[0], 0.0, zr[0])
    b = Builder(hinge)
    z0, z1 = zr[0] + GAP, zr[1] - GAP
    lower_side(b, z0, z1, s)
    greenhouse_side(b, z0, z1, s, "door")
    # captuseala interioara (tapiterie) si cotiera
    b.box((s * 0.80, 0.68, (z0 + z1) / 2), (0.03, 0.62, z1 - z0 - 0.06), FABRIC)
    b.box((s * 0.77, 0.88, (z0 + z1) / 2), (0.06, 0.05, z1 - z0 - 0.2), DASH)
    # maner
    zh = z1 - 0.18
    b.box((s * (side_x(zh, 0.90) + 0.012), 0.90, zh), (0.02, 0.03, 0.14), CHROME)
    if front:
        # oglinda (pe usa, langa stalpul A)
        zm = WS0 + 0.16
        y = top_edge(zm) + 0.06
        x = shoulder_c(zm) + 0.04
        b.box((s * (x + 0.02), y - 0.01, zm), (0.08, 0.05, 0.08), BLACK)
        b.m.ellipsoid(sub((s * (x + 0.11), y + 0.03, zm + 0.01), hinge), (0.10, 0.065, 0.05), 14, 8,
                      region=PAINT)
        b.box((s * (x + 0.11), y + 0.03, zm + 0.052), (0.17, 0.10, 0.006), GLASS)
    b.save(name, f"usa {'fata' if front else 'spate'} {'stanga' if s < 0 else 'dreapta'}; originea = balamaua")


def hood():
    b = Builder(HINGE_HOOD)
    top_surface(b, HOOD[0] + GAP, HOOD[1], PAINT)
    # fata interioara a capotei (izolatia)
    b.grid(lambda z, u: (u * shoulder_c(z) * 0.95, top_edge(z) - 0.03, z), stations(HOOD[0] + 0.05, HOOD[1] - 0.03),
           linspace(-1, 1, 6), DASH, lambda z, u: (0.0, -1.0, 0.0))
    b.save("capota.obj", "capota; originea = balamaua (marginea dinspre parbriz)")


def tailgate():
    b = Builder(HINGE_TAIL)
    rear_glass(b)
    top_surface(b, RG1, L1, PAINT)
    cap(b, L1, 1.0, y_min=0.62, rule=lambda ya, yb: PAINT)
    decal_cap(b, L1, 1.0, -0.40, 0.40, 0.90, 0.935, TAIL)
    decal_cap(b, L1, 1.0, -0.21, 0.21, 0.66, 0.76, PLATE)
    for s in (-1, 1):
        decal_cap(b, L1, 1.0, s * 0.42, s * 0.62, 0.82, 0.98, TAIL, flip=s < 0)
    # eleronul de pe plafon
    b.box((0, 1.63, RG0 + 0.06), (1.30, 0.035, 0.16), BLACK)
    # captuseala interioara
    b.grid(lambda v, u: (u * 0.62, lerp(ROOF_Y - 0.06, 0.66, v), lerp(RG0 + 0.06, L1 - 0.04, max(v, 0.0) ** 0.6)),
           linspace(0, 1, 6), linspace(-1, 1, 4), DASH, lambda v, u: (0.0, 0.0, -1.0))
    b.save("hayon.obj", "haionul; originea = balamaua de la plafon")


def seat(b, x, z, w=0.50, bench=False):
    h = 0.62
    b.box((x, 0.50, z), (w, 0.12, 0.50), FABRIC)                                 # sezut
    b.box((x, 0.52, z + 0.03), (w + 0.04, 0.06, 0.54), DASH)                     # cadrul
    b.box((x, 0.85, z + 0.27), (w, h, 0.12), FABRIC, rot=(-12, 0, 0))            # spatar
    hx = [x] if not bench else [x - 0.45, x, x + 0.45]
    for xx in hx:
        b.box((xx, 1.26, z + 0.34), (0.24, 0.16, 0.09), FABRIC, rot=(-12, 0, 0))  # tetiera


def interior():
    b = Builder()
    b.box((0, 0.40, 0.55), (1.62, 0.04, 2.6), CARPET)              # podeaua
    b.box((0, 0.48, 0.10), (0.20, 0.12, 0.90), DASH)               # tunelul
    b.box((0, 0.60, -0.38), (0.22, 0.40, 0.40), DASH)              # consola centrala
    b.box((0, 0.92, -0.62), (1.60, 0.24, 0.40), DASH)              # bordul
    b.box((0, 1.02, -0.72), (1.56, 0.06, 0.30), DASH)
    b.box((0, 0.80, -0.75), (1.58, 0.30, 0.24), DASH)
    b.box((-0.36, 1.01, -0.52), (0.40, 0.14, 0.10), BLACK)         # cadranele
    b.box((0.02, 0.98, -0.47), (0.26, 0.16, 0.02), GLASS)          # ecranul
    b.box((0, 0.82, -0.45), (0.24, 0.10, 0.02), CHROME)            # gurile de aerisire
    b.box((-0.36, 0.86, -0.42), (0.06, 0.06, 0.22), DASH, rot=(-30, 0, 0))  # coloana volanului
    seat(b, -0.38, 0.05)
    seat(b, 0.38, 0.05)
    seat(b, 0.0, 0.95, w=1.36, bench=True)
    b.box((0, 0.62, 1.72), (1.50, 0.04, 0.80), CARPET)             # portbagajul
    b.box((0, 0.52, 1.72), (1.50, 0.20, 0.80), DASH)
    for s in (-1, 1):
        b.box((s * 0.76, 0.86, 1.60), (0.04, 0.50, 1.00), DASH)     # laterale portbagaj
        b.box((s * 0.80, 0.39, 0.18), (0.10, 0.18, 1.80), BLACK)    # pragurile (vizibile cu usa deschisa)
        b.box((s * 0.80, 0.68, 1.30), (0.03, 0.60, 0.40), FABRIC)   # captuseala dintre usa si portbagaj
    b.save("interior.obj", "interiorul (bord, scaune, podea, portbagaj)")

    w = Builder()
    tor = []
    R, r = 0.19, 0.018
    for i in range(33):
        a = 2 * math.pi * i / 32
        row = []
        for j in range(9):
            c = 2 * math.pi * j / 8
            n = (math.cos(a) * math.cos(c), math.sin(a) * math.cos(c), math.sin(c))
            p = ((R + r * math.cos(c)) * math.cos(a), (R + r * math.cos(c)) * math.sin(a), r * math.sin(c))
            row.append((p, n))
        tor.append(row)
    for i in range(32):
        for j in range(8):
            w.quad([tor[i][j], tor[i + 1][j], tor[i + 1][j + 1], tor[i][j + 1]], DASH)
    w.cylinder((0, 0, 0.02), 0.06, 0.05, "z", DASH, 16)
    for a in (0, 180, 270):
        w.box((0.10 * math.cos(math.radians(a)), 0.10 * math.sin(math.radians(a)), 0.01), (0.16, 0.035, 0.015),
              DASH, rot=(0, 0, a))
    w.save("volan.obj", "volanul: centrul in origine, axa pe Z (spre sofer = +Z)")

    e = Builder()
    e.box((0, 0.55, -1.42), (1.50, 0.30, 1.10), DASH)              # compartimentul motorului
    e.box((-0.05, 0.78, -1.45), (0.60, 0.20, 0.45), RIMDARK)       # motorul
    e.box((-0.05, 0.89, -1.45), (0.50, 0.04, 0.38), BLACK)         # capacul motorului
    e.box((0.45, 0.80, -1.75), (0.22, 0.18, 0.18), BLACK)          # bateria
    e.cylinder((-0.50, 0.86, -1.70), 0.07, 0.10, "y", GLASS, 12)   # vasul de expansiune
    e.box((0, 0.62, -1.95), (1.30, 0.40, 0.05), RIMDARK)           # radiatorul
    e.box((-0.40, 0.80, -1.10), (0.40, 0.14, 0.18), BLACK)         # filtrul de aer
    e.save("motor.obj", "compartimentul motorului (vizibil cu capota deschisa)")


# Rotile (axa pe X, fata exterioara spre +X)

def lathe(b, profile, region, segments=36, u_rep=1.0):
    """profile: lista (r, x) de la interior spre exterior; suprafata de revolutie in jurul axei X."""
    def f(a, k):
        k0 = int(min(max(math.floor(k), 0), len(profile) - 2))
        t = k - k0
        r = lerp(profile[k0][0], profile[k0 + 1][0], t)
        x = lerp(profile[k0][1], profile[k0 + 1][1], t)
        return (x, r * math.cos(a), r * math.sin(a))

    # normala din profil (perpendiculara pe segment), nu numerica (k e discret)
    for i in range(segments):
        a0, a1 = 2 * math.pi * i / segments, 2 * math.pi * (i + 1) / segments
        for k in range(len(profile) - 1):
            (r0, x0), (r1, x1) = profile[k], profile[k + 1]
            dr, dx = r1 - r0, x1 - x0
            nr, nx = dx, -dr          # perpendiculara in planul (r, x)
            ln = math.hypot(nr, nx) or 1.0
            nr, nx = nr / ln, nx / ln
            vs = []
            for a, (r, x) in ((a0, (r0, x0)), (a1, (r0, x0)), (a1, (r1, x1)), (a0, (r1, x1))):
                vs.append(((x, r * math.cos(a), r * math.sin(a)), (nx, nr * math.cos(a), nr * math.sin(a))))
            uv = [(i / segments * u_rep % 1.0, k / (len(profile) - 1)), ((i + 1) / segments * u_rep % 1.0 or 1.0,
                  k / (len(profile) - 1)), ((i + 1) / segments * u_rep % 1.0 or 1.0, (k + 1) / (len(profile) - 1)),
                  (i / segments * u_rep % 1.0, (k + 1) / (len(profile) - 1))]
            b.quad(vs, region, uv)


def tyre():
    b = Builder()
    # profilul anvelopei 215/65 R16: de la talonul interior, peste banda de rulare, la talonul exterior
    prof = [(0.205, -0.095), (0.25, -0.106), (0.31, -0.108), (0.338, -0.100), (0.350, -0.080), (0.352, -0.03),
            (0.352, 0.03), (0.350, 0.080), (0.338, 0.100), (0.31, 0.108), (0.25, 0.106), (0.205, 0.095)]
    lathe(b, prof, TYRE, 48)
    b.save("anvelopa.obj", "anvelopa 215/65 R16; axa pe X")


def rim(index):
    b = Builder()
    R = 0.203
    # butoiul jantei (interior) si buza
    barrel = [(R - 0.004, -0.085), (R, -0.09), (R - 0.01, -0.07), (R - 0.03, -0.05), (R - 0.03, 0.04), (R - 0.01, 0.06),
              (R, 0.075), (R - 0.006, 0.08)]
    lathe(b, [(r, x) for r, x in barrel], RIMDARK if index == 3 else RIM, 40)
    if index == 1:
        # 5 spite duble in V
        lathe(b, [(0.0, 0.072), (0.05, 0.072), (0.065, 0.066), (0.065, 0.04)], RIM, 30)
        for k in range(5):
            a = 72 * k
            for da in (-7, 7):
                b.box((0.058, 0.12 * math.cos(math.radians(a + da)), 0.12 * math.sin(math.radians(a + da))),
                      (0.028, 0.14, 0.03), RIM, rot=(a + da - 90, 0, 0))
        b.cylinder((0.075, 0, 0), 0.03, 0.01, "x", CHROME, 16)
    elif index == 2:
        # "turbina": 10 spite subtiri, rasucite, fata diamantata
        lathe(b, [(0.0, 0.07), (0.045, 0.07), (0.055, 0.064), (0.055, 0.04)], CHROME, 30)
        for k in range(10):
            a = 36 * k
            b.box((0.055, 0.125 * math.cos(math.radians(a)), 0.125 * math.sin(math.radians(a))), (0.02, 0.15, 0.018),
                  RIMDARK, rot=(a - 90 + 8, 18, 0))
            b.box((0.067, 0.125 * math.cos(math.radians(a)), 0.125 * math.sin(math.radians(a))), (0.004, 0.15, 0.014),
                  CHROME, rot=(a - 90 + 8, 18, 0))
        b.cylinder((0.072, 0, 0), 0.028, 0.01, "x", RIM, 16)
    else:
        # janta de otel cu capac (ornament din plastic argintiu cu 8 fante)
        lathe(b, [(0.0, 0.08), (0.06, 0.078), (0.15, 0.074), (0.19, 0.066), (0.196, 0.05), (0.19, 0.03)], RIM, 40)
        for k in range(8):
            a = 45 * k + 22.5
            b.box((0.076, 0.12 * math.cos(math.radians(a)), 0.12 * math.sin(math.radians(a))), (0.004, 0.06, 0.025),
                  BLACK, rot=(a - 90, 0, 0))
        b.cylinder((0.083, 0, 0), 0.035, 0.008, "x", BLACK, 16)
    # piulitele
    if index != 3:
        for k in range(5):
            a = 2 * math.pi * k / 5 + 0.3
            b.cylinder((0.07, 0.045 * math.cos(a), 0.045 * math.sin(a)), 0.009, 0.02, "x", CHROME, 8)
    b.save(f"janta{index}.obj", f"janta {index} (16 inch); axa pe X, fata exterioara spre +X")


def brake():
    b = Builder()
    b.cylinder((0.0, 0, 0), 0.165, 0.025, "x", RIMDARK, 32)
    b.cylinder((0.014, 0, 0), 0.06, 0.008, "x", RIMDARK, 16)
    # etrierul (sus, spre spatele rotii)
    for k in range(5):
        a = math.radians(70 + 8 * k)
        b.box((0.0, 0.15 * math.sin(a), 0.15 * math.cos(a)), (0.075, 0.06, 0.045), CALIPER, rot=(-math.degrees(a) + 90, 0, 0))
    b.save("frana.obj", "discul de frana si etrierul (etrierul colorat); axa pe X")


def roof_rails():
    b = Builder()
    for s in (-1, 1):
        x = s * 0.60
        b.box((x, 1.66, 0.88), (0.035, 0.03, 1.70), CHROME)
        for z in (0.06, 0.88, 1.70):
            b.box((x, 1.635, z), (0.05, 0.05, 0.12), BLACK)
    b.save("bare.obj", "barele de pe plafon (optiune)")


# ---------------------------------------------------------------------------------------------
# Showroom-ul si exteriorul

SW, SD, SHT = 24.0, 16.0, 6.0


def hall_textures():
    rng = random.Random(191)
    img = Image.new("RGB", (512, 512))
    d = ImageDraw.Draw(img)
    # (0,1) perete: panouri albe
    x0, y0 = 0, 0
    noise_fill(d, (0, 0, 256, 256), (232, 232, 228), 3, rng, 4)
    for x in range(0, 256, 64):
        d.line([x, 0, x, 255], fill=(200, 200, 196), width=2)
    # (1,1) panou luminos
    d.rectangle([256, 0, 511, 255], fill=(250, 250, 255))
    for x in range(256, 512, 32):
        d.line([x, 0, x, 255], fill=(225, 228, 235))
    # (0,0) metal inchis (platou, plinte)
    noise_fill(d, (0, 256, 256, 512), (52, 54, 58), 4, rng, 2)
    # (1,0) fereastra: cer si dealuri vazute prin geam
    for y in range(256, 512):
        t = (y - 256) / 256
        d.line([256, y, 511, y], fill=(int(150 + 80 * t), int(190 + 50 * t), int(235 + 10 * t)))
    d.polygon([(256, 470), (300, 430), (360, 445), (420, 410), (480, 440), (511, 425), (511, 511), (256, 511)],
              fill=(110, 140, 105))
    for x in range(256, 512, 64):
        d.rectangle([x, 256, x + 4, 511], fill=(60, 62, 66))
    img.save(OUT / "sala.png")

    tiles = Image.new("RGB", (512, 512))
    td = ImageDraw.Draw(tiles)
    for ty in range(2):
        for tx in range(2):
            base = 212 + rng.randint(-6, 6)
            noise_fill(td, (tx * 256, ty * 256, tx * 256 + 256, ty * 256 + 256), (base, base, base - 3), 4, rng, 4)
    for k in (0, 255, 256, 511):
        td.line([k, 0, k, 511], fill=(150, 150, 150), width=2)
        td.line([0, k, 511, k], fill=(150, 150, 150), width=2)
    tiles = tiles.filter(ImageFilter.SMOOTH)
    tiles.save(OUT / "podea.png")

    pav = Image.new("RGB", (512, 512))
    pd = ImageDraw.Draw(pav)
    for y in range(0, 512, 64):
        for x in range(-64, 512, 128):
            ox = x + (64 if (y // 64) % 2 else 0)
            v = 150 + rng.randint(-15, 15)
            pd.rectangle([ox + 2, y + 2, ox + 125, y + 61], fill=(v, v - 4, v - 10))
    pav = pav.filter(ImageFilter.SMOOTH)
    pav.save(OUT / "piata.png")

    tree = Image.new("RGB", (256, 256))
    trd = ImageDraw.Draw(tree)
    noise_fill(trd, (0, 128, 128, 256), (92, 70, 50), 14, rng, 3)
    noise_fill(trd, (128, 128, 256, 256), (70, 110, 50), 26, rng, 3)
    tree.save(OUT / "copac.png")


def hall():
    def r2(i, j):
        e = 0.01
        return (i / 2 + e, j / 2 + e, (i + 1) / 2 - e, (j + 1) / 2 - e)

    WALL, LIGHT, METAL, WINDOW = r2(0, 1), r2(1, 1), r2(0, 0), r2(1, 0)
    b = Builder()
    hw, hd = SW / 2, SD / 2

    def wall(p0, p1, h, region, inward, tiles=(1, 1)):
        n = inward
        x0, z0 = p0
        x1, z1 = p1
        nx, nz = tiles
        for i in range(nx):
            for j in range(nz):
                a = (lerp(x0, x1, i / nx), j * h / nz, lerp(z0, z1, i / nx))
                c = (lerp(x0, x1, (i + 1) / nx), (j + 1) * h / nz, lerp(z0, z1, (i + 1) / nx))
                b.quad([((a[0], a[1], a[2]), n), ((c[0], a[1], c[2]), n), ((c[0], c[1], c[2]), n),
                        ((a[0], c[1], a[2]), n)], region, [(0, 0), (1, 0), (1, 1), (0, 1)])

    wall((-hw, -hd), (hw, -hd), SHT, WALL, (0, 0, 1), (8, 2))              # fundal (nord)
    wall((hw, hd), (-hw, hd), SHT, WINDOW, (0, 0, -1), (6, 1))             # vitrina (sud)
    wall((-hw, hd), (-hw, -hd), SHT, WALL, (1, 0, 0), (6, 2))              # vest
    wall((hw, -hd), (hw, hd), SHT, WALL, (-1, 0, 0), (6, 2))               # est
    # tavanul; panourile luminoase sunt in lumini.obj (desenate fara iluminare, foarte luminoase)
    lights = Builder()
    n = (0, -1, 0)
    for i in range(6):
        for j in range(4):
            x0, x1 = -hw + i * SW / 6, -hw + (i + 1) * SW / 6
            z0, z1 = -hd + j * SD / 4, -hd + (j + 1) * SD / 4
            b.quad([((x0, SHT, z0), n), ((x1, SHT, z0), n), ((x1, SHT, z1), n), ((x0, SHT, z1), n)], WALL)
            cx, cz = (x0 + x1) / 2, (z0 + z1) / 2
            lights.quad([((cx - 1.2, SHT - 0.02, cz - 0.6), n), ((cx + 1.2, SHT - 0.02, cz - 0.6), n),
                         ((cx + 1.2, SHT - 0.02, cz + 0.6), n), ((cx - 1.2, SHT - 0.02, cz + 0.6), n)], LIGHT)
    # plinta si panoul luminos din fundal
    b.box((0, 0.05, -hd + 0.05), (SW, 0.10, 0.10), METAL)
    b.box((0, 3.2, -hd + 0.06), (8.0, 2.4, 0.08), METAL)
    nb = (0, 0, 1)
    lights.quad([((-3.8, 2.2, -hd + 0.105), nb), ((3.8, 2.2, -hd + 0.105), nb), ((3.8, 4.2, -hd + 0.105), nb),
                 ((-3.8, 4.2, -hd + 0.105), nb)], LIGHT)
    # ghivece
    for x, z in ((-9, -6), (9, -6), (-9, 5), (9, 5)):
        b.cylinder((x, 0.3, z), 0.35, 0.6, "y", METAL, 16)
    b.save("sala.obj", "showroom-ul (pereti, vitrina, tavan)")
    lights.save("lumini.obj", "panourile luminoase din tavan si din fundal")

    # podeaua, cu o gaura sub platou (sub platou se vede reflexia masinii)
    p = Builder()
    n = (0, 1, 0)
    RH = 3.22
    angles = linspace(0, 2 * math.pi, 64)
    for k in range(64):
        a0, a1 = angles[k], angles[k + 1]
        ring = []
        for a in (a0, a1):
            c, s_ = math.cos(a), math.sin(a)
            # punctul de pe dreptunghiul exterior, pe aceeasi raza
            t = min(hw / abs(c) if abs(c) > 1e-9 else 1e9, hd / abs(s_) if abs(s_) > 1e-9 else 1e9)
            ring.append(((RH * c, 0, RH * s_), (t * c, 0, t * s_)))
        (i0, o0), (i1, o1) = ring
        p.quad([(i0, n), (i1, n), (o1, n), (o0, n)], (0, 0, 1, 1),
               [(i0[0] / 2, i0[2] / 2), (i1[0] / 2, i1[2] / 2), (o1[0] / 2, o1[2] / 2), (o0[0] / 2, o0[2] / 2)])
    p.save("podea.obj", "podeaua showroom-ului, cu gaura sub platou (UV repetat, 1 placa = 1 m)")

    t = Builder()
    t.cylinder((0, 0.04, 0), 3.2, 0.08, "y", METAL, 64, caps=False)
    t.save("platou.obj", "platoul rotativ: marginea (raza 3.2 m, inalt 0.08 m)")
    top = Builder()
    for k in range(64):
        a0, a1 = angles[k], angles[k + 1]
        top.tri([((0, 0.08, 0), n), ((3.2 * math.cos(a1), 0.08, 3.2 * math.sin(a1)), n),
                 ((3.2 * math.cos(a0), 0.08, 3.2 * math.sin(a0)), n)], METAL)
    top.save("platou_sus.obj", "fata de sus a platoului (semitransparenta, deasupra reflexiei)")
    led = Builder()
    led.cylinder((0, 0.081, 0), 3.205, 0.004, "y", LIGHT, 64, caps=False)
    led.save("platou_led.obj", "banda luminoasa a platoului")

    q = Builder()
    R = 80.0
    q.quad([((-R, 0, -R), n), ((R, 0, -R), n), ((R, 0, R), n), ((-R, 0, R), n)], (0, 0, 1, 1),
           [(0, 0), (R / 2, 0), (R / 2, R / 2), (0, R / 2)])
    q.save("piata.obj", "pavajul pentru exterior (UV repetat la 2 m)")

    tree = Builder()
    TRUNK, LEAVES = r2(0, 0), r2(1, 0)
    tree.cylinder((0, 1.2, 0), 0.16, 2.4, "y", TRUNK, 10, radius_end=0.10)
    for (x, y, z, r) in ((0, 3.4, 0, 1.5), (0.6, 2.9, 0.3, 1.0), (-0.5, 3.0, -0.4, 1.1), (0.1, 4.2, 0.1, 0.9)):
        tree.m.ellipsoid((x, y, z), (r, r * 0.85, r), 12, 8, region=LEAVES)
    tree.save("copac.obj", "copac (pentru scena de exterior); textura copac.png")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    car_textures()
    hall_textures()
    body()
    door("usa_fs.obj", FD, -1, True)
    door("usa_fd.obj", FD, 1, True)
    door("usa_ss.obj", RD, -1, False)
    door("usa_sd.obj", RD, 1, False)
    hood()
    tailgate()
    interior()
    tyre()
    for k in (1, 2, 3):
        rim(k)
    brake()
    roof_rails()
    hall()
    print("gata:", OUT)


if __name__ == "__main__":
    main()
