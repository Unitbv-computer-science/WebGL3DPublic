#!/usr/bin/env python3
"""Genereaza datele si texturile proiectului 24 in assets/ (rulati din radacina repository-ului).

  python proiecte/p24_planetariu/make_assets.py

Surse (descarcate o singura data intr-un director temporar):
  - Catalogul stelelor stralucitoare Yale (Bright Star Catalogue, editia 5, Hoffleit & Warren 1991, distribuit liber
    de Harvard-Smithsonian CfA si NASA ADC), varianta JSON din github.com/brettonw/YaleBrightStarCatalog: ~9100 de
    stele pana la magnitudinea 6,5 (tot ce se vede cu ochiul liber), pozitii J2000, temperatura de culoare, nume.
  - Relieful din jurul Brasovului (linia orizontului): SRTM 1" (N45E025), Terrain Tiles pe AWS, domeniu public.
  - Pamantul (zi, noapte, nori): texturile proiectului 18 (generate din Natural Earth si ETOPO, domeniu public),
    micsorate; daca lipsesc, se genereaza o planeta "oceanica" din zgomot.
Celelalte planete, Luna, inelele lui Saturn: texturi generate din zgomot 3D pe sfera (fara cusatura la longitudinea
180 si fara deformare la poli). Pentru texturile reale ale NASA (domeniu public), vezi README.

  stele.txt        ra_grade dec_grade magnitudine kelvin (sortate dupa magnitudine)
  nume_stele.txt   indice nume (stelele cu nume proprii, pana la magnitudinea 2,6)
  constelatii.txt  abreviere numele_romanesc perechi de indici (liniile figurii)
  mercur.jpg, venus.jpg, pamant.jpg, noapte.jpg, nori.png, luna.jpg, marte.jpg, jupiter.jpg, saturn.jpg, uranus.jpg,
  neptun.jpg (1024 x 512, echirectangulare: u = longitudinea de la -180, v = latitudinea de la -90)
  inele.png        profilul radial al inelelor lui Saturn (RGBA, alfa = opacitatea), de la 66 900 la 140 300 km
  orizont.obj      linia muntilor vazuta din Piata Sfatului (din SRTM), la 2 km; orizont.png textura ei
Sunetele se genereaza cu: python tools/sound_kit.py p24_planetariu
"""

import gzip
import json
import math
import sys
import tempfile
import urllib.request
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"
CACHE = Path(tempfile.gettempdir()) / "webgl3d_p24"
BSC_URL = "https://raw.githubusercontent.com/brettonw/YaleBrightStarCatalog/master/bsc5-short.json"
SRTM_URL = "https://s3.amazonaws.com/elevation-tiles-prod/skadi/N45/N45E025.hgt.gz"
W, H = 1024, 512


def download(url: str, name: str) -> Path:
    CACHE.mkdir(parents=True, exist_ok=True)
    path = CACHE / name
    if not path.exists():
        print("descarc", url)
        with urllib.request.urlopen(url, timeout=120) as r:
            path.write_bytes(r.read())
    return path


# ---------------------------------------------------------------------------------------------
# Stelele si constelatiile

GREEK = "αβγδεζηθικλμνξοπρστυφχψω"

# Figurile constelatiilor (desenate de noi, pe literele Bayer): lanturi de stele separate prin virgula.
CONSTELLATIONS = [
    ("UMa", "Ursa Mare", "η ζ ε δ α β γ δ"),
    ("UMi", "Ursa Mica", "α δ ε ζ β γ η ζ"),
    ("Cas", "Cassiopeia", "ε δ γ α β"),
    ("Ori", "Orion", "α λ γ, α ζ ε δ γ, ζ κ, δ β"),
    ("Cyg", "Lebada", "α γ η β, δ γ ε"),
    ("Lyr", "Lira", "α ε ζ α, ζ δ γ β ζ"),
    ("Leo", "Leul", "α η γ δ β θ α, γ ζ μ ε"),
    ("Sco", "Scorpionul", "β δ π, δ σ α τ ε μ ζ η θ ι κ λ"),
    ("Gem", "Gemenii", "α β, β δ ζ γ, α τ ε μ"),
    ("Tau", "Taurul", "β ζ, α θ γ δ ε β, γ λ"),
    ("Peg", "Pegasus", "α β, α γ, β μ λ, α ζ θ ε"),
    ("And", "Andromeda", "α δ β γ"),
    ("Boo", "Bootes", "α ε δ β γ ρ α, α ζ"),
    ("Aql", "Vulturul", "β α γ, α δ λ, δ ζ"),
    ("CMa", "Cainele Mare", "α β, α ο δ ε, δ η"),
    ("Aur", "Vizitiul", "α β θ ι η α"),
    ("Cru", "Crucea Sudului", "α γ, β δ"),
    ("Per", "Perseu", "γ α δ ε ζ, α β ρ"),
    ("Vir", "Fecioara", "α γ η β, γ δ ε, α ζ δ"),
    ("Sgr", "Sagetatorul", "γ δ ε η, δ λ φ σ ζ τ, ζ ε, φ δ"),
]


def stars():
    data = json.loads(download(BSC_URL, "bsc5-short.json").read_text(encoding="utf-8"))

    def angle(text, hours):
        parts = text.replace("h", " ").replace("m", " ").replace("s", " ").replace("°", " ").replace("′", " ")
        parts = parts.replace("″", " ").split()
        sign = -1.0 if parts[0].startswith("-") else 1.0
        a, b, c = abs(float(parts[0])), float(parts[1]), float(parts[2])
        value = a + b / 60 + c / 3600
        return sign * value * (15.0 if hours else 1.0)

    rows = []
    for s in data:
        if "RA" not in s or "V" not in s:
            continue
        rows.append({"ra": angle(s["RA"], True), "dec": angle(s["Dec"], False), "v": float(s["V"]),
                     "k": float(s.get("K", 6000) or 6000), "c": s.get("C", ""), "b": s.get("B", ""), "n": s.get("N", "")})
    rows.sort(key=lambda r: r["v"])
    lines = ["# ra dec magnitudine kelvin - Yale Bright Star Catalogue (BSC5), J2000"]
    lines += [f"{r['ra']:.4f} {r['dec']:.4f} {r['v']:.2f} {r['k']:.0f}" for r in rows]
    (OUT / "stele.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    names = ["# indice nume"]
    for i, r in enumerate(rows):
        if r["n"] and r["v"] < 2.6:
            names.append(f"{i} {r['n']}")
    (OUT / "nume_stele.txt").write_text("\n".join(names) + "\n", encoding="utf-8")

    # litera Bayer (prima, fara indicele de sus) + constelatia -> cea mai stralucitoare stea
    bayer = {}
    for i, r in enumerate(rows):
        if r["b"] and r["b"][0] in GREEK:
            key = (r["c"], r["b"][0])
            if key not in bayer:
                bayer[key] = i
    out = ["# abreviere nume perechi_de_indici (in stele.txt)"]
    for abbr, name, figure in CONSTELLATIONS:
        pairs = []
        for chain in figure.split(","):
            letters = chain.split()
            for a, b in zip(letters, letters[1:]):
                if (abbr, a) in bayer and (abbr, b) in bayer:
                    pairs.append(f"{bayer[(abbr, a)]}-{bayer[(abbr, b)]}")
                else:
                    print("  lipseste", abbr, a, b)
        out.append(f"{abbr} {name.replace(' ', '_')} " + " ".join(pairs))
    (OUT / "constelatii.txt").write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"stele: {len(rows)}, cu nume: {len(names) - 1}")


# ---------------------------------------------------------------------------------------------
# Zgomot 3D pe sfera


def sphere_grid(w=W, h=H):
    lon = (np.arange(w) + 0.5) / w * 2 * np.pi - np.pi
    lat = np.pi / 2 - (np.arange(h) + 0.5) / h * np.pi  # randul 0 = nord
    lon, lat = np.meshgrid(lon, lat)
    return np.cos(lat) * np.cos(lon), np.sin(lat), -np.cos(lat) * np.sin(lon), lat, lon


class Noise:
    def __init__(self, seed, size=64):
        self.rng = np.random.default_rng(seed)
        self.table = self.rng.random((size, size, size)).astype(np.float32)
        self.size = size

    def __call__(self, x, y, z):
        n = self.size
        xi, yi, zi = np.floor(x), np.floor(y), np.floor(z)
        fx, fy, fz = x - xi, y - yi, z - zi
        fx, fy, fz = (f * f * (3 - 2 * f) for f in (fx, fy, fz))
        xi, yi, zi = (v.astype(np.int64) % n for v in (xi, yi, zi))
        x1, y1, z1 = (xi + 1) % n, (yi + 1) % n, (zi + 1) % n
        t = self.table

        def lerp(a, b, f):
            return a + (b - a) * f

        c00 = lerp(t[xi, yi, zi], t[x1, yi, zi], fx)
        c10 = lerp(t[xi, y1, zi], t[x1, y1, zi], fx)
        c01 = lerp(t[xi, yi, z1], t[x1, yi, z1], fx)
        c11 = lerp(t[xi, y1, z1], t[x1, y1, z1], fx)
        return lerp(lerp(c00, c10, fy), lerp(c01, c11, fy), fz)

    def fbm(self, x, y, z, octaves=6, freq=2.0, gain=0.5):
        total, amp, norm = 0.0, 1.0, 0.0
        for o in range(octaves):
            total = total + amp * self(x * freq + 17.3 * o, y * freq + 5.1 * o, z * freq + 9.7 * o)
            norm += amp
            amp *= gain
            freq *= 2.0
        return total / norm


def save(img, name, quality=90):
    arr = np.clip(img, 0, 1)
    im = Image.fromarray((arr * 255).astype(np.uint8))
    if name.endswith(".jpg"):
        im.save(OUT / name, quality=quality)
    else:
        im.save(OUT / name)


def palette(t, stops):
    """t in [0,1] -> culoare interpolata intre opririle (pozitie, (r, g, b))."""
    out = np.zeros(t.shape + (3,), np.float32)
    for (p0, c0), (p1, c1) in zip(stops, stops[1:]):
        m = (t >= p0) & (t <= p1)
        f = ((t - p0) / max(p1 - p0, 1e-6))[m][:, None]
        out[m] = np.array(c0) * (1 - f) + np.array(c1) * f
    return out


def craters(img, rng, count, rmin, rmax, depth=0.25, lat_weight=True):
    """Cratere: discuri mai intunecate, cu marginea mai deschisa (pe harta echirectangulara, latite cu 1/cos(lat))."""
    h, w = img.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w]
    for _ in range(count):
        cy = math.asin(rng.uniform(-0.97, 0.97))
        cx = rng.uniform(-math.pi, math.pi)
        r = math.exp(rng.uniform(math.log(rmin), math.log(rmax)))
        py = (math.pi / 2 - cy) / math.pi * h
        px = (cx + math.pi) / (2 * math.pi) * w
        sx = r / (2 * math.pi) * w / max(math.cos(cy), 0.2)
        sy = r / math.pi * h
        box = int(sx * 1.5) + 2, int(sy * 1.5) + 2
        y0, y1 = max(int(py - box[1]), 0), min(int(py + box[1]), h)
        dx = (xx[y0:y1] - px + w / 2) % w - w / 2
        d = np.sqrt((dx / sx) ** 2 + ((yy[y0:y1] - py) / sy) ** 2)
        floor = np.clip(1 - d, 0, 1) ** 0.5 * depth
        rim = np.exp(-((d - 1.0) / 0.12) ** 2) * depth * 0.8
        img[y0:y1] *= (1 - floor[..., None] + rim[..., None])
    return img


def planets():
    x, y, z, lat, lon = sphere_grid()
    rng = np.random.default_rng(24)

    # Mercur: gri-maroniu, cratere
    n = Noise(1).fbm(x, y, z, 6, 3.0)
    img = palette(n, [(0, (0.30, 0.28, 0.26)), (0.5, (0.52, 0.50, 0.47)), (1, (0.70, 0.67, 0.62))])
    save(craters(img, rng, 500, 0.01, 0.12, 0.3), "mercur.jpg")

    # Venus: nori galbui, in benzi rasucite
    nz = Noise(2)
    warp = nz.fbm(x, y, z, 4, 2.0)
    t = 0.5 + 0.5 * np.sin(lat * 6 + warp * 6) * 0.5 + 0.5 * (nz.fbm(x * 2, y * 6, z * 2, 5, 1.5) - 0.5)
    save(palette(np.clip(t, 0, 1), [(0, (0.78, 0.62, 0.38)), (0.5, (0.90, 0.80, 0.58)), (1, (0.98, 0.93, 0.78))]), "venus.jpg")

    # Marte: rosu-ruginiu, regiuni intunecate, calote polare
    nm = Noise(3)
    n = nm.fbm(x, y, z, 7, 2.2)
    img = palette(n, [(0, (0.35, 0.16, 0.08)), (0.45, (0.55, 0.26, 0.12)), (0.6, (0.74, 0.40, 0.20)), (1, (0.86, 0.58, 0.36))])
    img = craters(img, rng, 180, 0.01, 0.08, 0.15)
    cap = np.clip((np.abs(lat) - np.radians(76) + 0.06 * (nm(x * 8, y * 8, z * 8) - 0.5)) / np.radians(3), 0, 1)[..., None]
    save(img * (1 - cap) + np.array([0.95, 0.94, 0.92]) * cap, "marte.jpg")

    # Jupiter: benzi (zone deschise, centuri inchise) cu turbulenta, Marea Pata Rosie la -22 grade
    nj = Noise(4)
    turb = nj.fbm(x * 1.5, y * 6, z * 1.5, 6, 2.0) - 0.5
    phase = lat * 9.0 + turb * 2.2 + 0.4 * np.sin(lon * 3 + lat * 20) * (nj.fbm(x * 4, y * 4, z * 4, 3) - 0.5)
    band = 0.5 + 0.5 * np.sin(phase)
    img = palette(band, [(0, (0.55, 0.36, 0.22)), (0.4, (0.74, 0.58, 0.42)), (0.75, (0.88, 0.80, 0.68)), (1, (0.95, 0.92, 0.86))])
    spot_lat, spot_lon = math.radians(-22), math.radians(40)
    d = np.sqrt(((lon - spot_lon) / 0.22) ** 2 + ((lat - spot_lat) / 0.10) ** 2)
    swirl = np.clip((1 - d) * 2.5, 0, 1) * (0.85 + 0.15 * np.sin(d * 12))
    img = img * (1 - swirl[..., None] * 0.8) + np.array([0.75, 0.32, 0.18]) * swirl[..., None] * 0.8
    save(np.clip(img * (0.92 + 0.16 * (nj.fbm(x * 6, y * 6, z * 6, 4) - 0.5)[..., None]), 0, 1), "jupiter.jpg")

    # Saturn: benzi palide
    ns = Noise(5)
    band = 0.5 + 0.5 * np.sin(lat * 14 + (ns.fbm(x * 1.5, y * 5, z * 1.5, 5) - 0.5) * 1.5)
    save(palette(band, [(0, (0.72, 0.60, 0.40)), (0.5, (0.86, 0.76, 0.56)), (1, (0.94, 0.88, 0.70))]), "saturn.jpg")

    # Uranus si Neptun
    nu = Noise(6)
    band = 0.5 + 0.08 * np.sin(lat * 10 + (nu.fbm(x, y * 4, z, 4) - 0.5))
    save(palette(band, [(0, (0.52, 0.76, 0.80)), (1, (0.70, 0.90, 0.92))]), "uranus.jpg")
    nn = Noise(7)
    band = 0.5 + 0.5 * np.sin(lat * 8 + (nn.fbm(x * 1.5, y * 5, z * 1.5, 5) - 0.5) * 3)
    img = palette(band, [(0, (0.14, 0.24, 0.62)), (0.6, (0.22, 0.38, 0.82)), (1, (0.50, 0.66, 0.95))])
    d = np.sqrt(((lon - 1.0) / 0.16) ** 2 + ((lat + 0.35) / 0.08) ** 2)
    img *= (1 - 0.5 * np.clip(1 - d, 0, 1))[..., None]
    save(img, "neptun.jpg")

    # Luna: gri, "marile" (zone intunecate, mai multe pe fata vazuta de pe Pamant: longitudinea in [-90, 90]), cratere
    nl = Noise(8)
    near = np.clip(np.cos(lon) * np.cos(lat) * 1.4, 0, 1)
    maria = (nl.fbm(x, y, z, 5, 2.6) - 0.5 + 0.22 * near) > 0.13
    base = palette(nl.fbm(x, y, z, 7, 4.0), [(0, (0.42, 0.42, 0.41)), (1, (0.74, 0.73, 0.71))])
    base = np.where(maria[..., None], base * 0.62, base)
    img = Image.fromarray((np.clip(base, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))
    base = np.asarray(img).astype(np.float32) / 255
    save(craters(base.copy(), rng, 700, 0.006, 0.09, 0.22), "luna.jpg")


def earth():
    src = ROOT / "proiecte" / "p18_glob" / "assets"
    if (src / "pamant.jpg").exists():
        Image.open(src / "pamant.jpg").convert("RGB").resize((2048, 1024), Image.LANCZOS).save(OUT / "pamant.jpg", quality=90)
        Image.open(src / "noapte.jpg").convert("RGB").resize((1024, 512), Image.LANCZOS).save(OUT / "noapte.jpg", quality=90)
        Image.open(src / "nori.png").convert("RGBA").resize((1024, 512), Image.LANCZOS).save(OUT / "nori.png")
        return
    x, y, z, lat, lon = sphere_grid()
    n = Noise(9).fbm(x, y, z, 7, 2.0)
    land = (n > 0.55)[..., None]
    img = np.where(land, palette(n, [(0, (0.2, 0.4, 0.15)), (1, (0.55, 0.5, 0.35))]), np.array([0.05, 0.15, 0.35]))
    save(img, "pamant.jpg")
    save(np.zeros((H, W, 3)), "noapte.jpg")
    c = Noise(10).fbm(x, y, z, 6, 3.0)
    rgba = np.dstack([np.ones((H, W, 3)), np.clip((c - 0.5) * 3, 0, 1)])
    save(rgba, "nori.png")


def rings():
    """Profilul radial al inelelor (raza de la 66 900 la 140 300 km): inelele D, C, B, diviziunea Cassini, A, Encke."""
    n = 1024
    r = 66900 + (np.arange(n) + 0.5) / n * (140300 - 66900)
    rng = np.random.default_rng(11)
    alpha = np.zeros(n)
    alpha += (r > 66900) * (r < 74500) * 0.04                               # D
    alpha += (r >= 74500) * (r < 92000) * (0.12 + 0.08 * (r - 74500) / 17500)  # C
    alpha += (r >= 92000) * (r < 117580) * (0.75 + 0.2 * np.sin((r - 92000) / 25580 * np.pi))  # B
    alpha += (r >= 117580) * (r < 122170) * 0.05                            # diviziunea Cassini
    alpha += (r >= 122170) * (r < 136775) * 0.55                            # A
    alpha *= 1 - ((r > 133400) & (r < 133750)) * 0.9                        # Encke
    alpha *= 1 - ((r > 136400) & (r < 136775)) * 0.0
    alpha += (r > 139700) * (r < 140300) * 0.25                             # F
    alpha *= 0.85 + 0.3 * rng.random(n)
    alpha = np.clip(np.convolve(alpha, np.ones(3) / 3, mode="same"), 0, 1)
    shade = np.clip(0.75 + 0.25 * np.sin(r / 900.0) + 0.1 * rng.standard_normal(n), 0.5, 1.1)
    color = np.stack([0.86 * shade, 0.78 * shade, 0.62 * shade], 1)
    color[r < 92000] *= np.array([0.75, 0.72, 0.70])                        # inelul C e mai gri
    rgba = np.concatenate([np.clip(color, 0, 1), alpha[:, None]], 1)
    img = np.repeat(rgba[None], 4, 0)
    Image.fromarray((img * 255).astype(np.uint8), "RGBA").save(OUT / "inele.png")


def horizon():
    """Linia orizontului vazuta din Piata Sfatului (45,6427 N, 25,5887 E, ~580 m), din SRTM: pentru fiecare azimut,
    unghiul maxim de elevatie pe o raza de 40 km; mesh-ul e o banda la 2 km, cu aceleasi unghiuri."""
    raw = gzip.open(download(SRTM_URL, "N45E025.hgt.gz")).read()
    grid = np.frombuffer(raw, dtype=">i2").reshape(3601, 3601).astype(np.float32)
    grid[grid < -1000] = 0
    lat0, lon0, eye = 45.6427, 25.5887, 582.0 + 2.0
    m_lat = 111320.0
    m_lon = 111320.0 * math.cos(math.radians(lat0))
    count = 360
    elev = np.zeros(count)
    for k in range(count):
        az = math.radians(k * 360 / count)  # de la nord, spre est
        best = -0.02
        for d in np.arange(60.0, 40000.0, 30.0):
            la = lat0 + d * math.cos(az) / m_lat
            lo = lon0 + d * math.sin(az) / m_lon
            if not (45 <= la < 46 and 25 <= lo < 26):
                break
            row, col = (46 - la) * 3600, (lo - 25) * 3600
            h = grid[int(row), int(col)]
            curvature = d * d / (2 * 6371000) * 0.87  # curbura Pamantului (cu refractia)
            best = max(best, math.atan2(h - curvature - eye, d))
        elev[k] = best
    radius = 2000.0
    m = Model()
    verts, faces = [], []
    for k in range(count + 1):
        az = math.radians((k % count) * 360 / count)
        e = elev[k % count]
        dx, dz = math.sin(az), -math.cos(az)  # in scena: nordul = -Z, estul = +X
        top = radius * math.tan(e)
        u = k / count
        verts.append(((dx * radius, -30.0, dz * radius), (-dx, 0, -dz), (u, 0.0)))
        verts.append(((dx * radius, top, dz * radius), (-dx, 0, -dz), (u, 1.0)))
    for k in range(count):
        a = 2 * k
        faces.append([a, a + 2, a + 3, a + 1])
    m._add(verts, faces, (0, 0, 0), (0, 0, 0), (0, 0, 1, 1))
    m.save(OUT / "orizont.obj", "orizontul Brasovului (SRTM)")
    # textura: padure intunecata, cu brazi mai deschisi spre creasta
    rng = np.random.default_rng(3)
    img = np.zeros((128, 1024, 3), np.float32)
    v = np.linspace(1, 0, 128)[:, None]
    img[...] = (np.array([0.10, 0.13, 0.10]) * (0.6 + 0.4 * v))[..., None, :].reshape(128, 1, 3)
    img *= (0.8 + 0.4 * rng.random((128, 1024, 1)))
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.6)).save(OUT / "orizont.png")
    print("orizontul: elevatia maxima", round(math.degrees(elev.max()), 1), "grade la azimutul", int(np.argmax(elev)))


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    stars()
    planets()
    earth()
    rings()
    horizon()


if __name__ == "__main__":
    main()
