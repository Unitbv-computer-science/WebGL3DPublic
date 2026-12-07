#!/usr/bin/env python3
"""Genereaza texturile proiectului 21 in assets/ (rulati din radacina repository-ului).

  python proiecte/p21_galaxie/make_assets.py

Stelele galaxiei se genereaza in program (pozitiile si vitezele initiale). Aici sunt doar:
  stele.png    - culoarea stelelor dupa temperatura (256 x 1): de la 2500 K (rosu) la 30000 K (albastru),
                 din spectrul corpului negru (CIE 1931, aproximarea lui Wyman, Sloan si Shirley)
  planeta.png  - planeta gigant gazos din prim-plan (1024 x 512, proiectie echirectangulara): benzi cu
                 turbulenta, o furtuna ovala
  inele.png    - inelele ei (512 x 4, RGBA): culoarea si transparenta dupa raza (diviziuni, ca la Saturn)
  cer.png      - fundalul (2048 x 1024, echirectangular): stele indepartate, slabe, si cateva galaxii
                 departate, mici (nu concureaza cu galaxia simulata)
Toate sunt generate din cod (fara imagini externe).
"""

import math
from pathlib import Path

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parent / "assets"


# ---------------------------------------------------------------------------------------------
# Culoarea corpului negru

def cie_xyz(lam):
    """Functiile de potrivire CIE 1931 (aproximarea multi-lob a lui Wyman, Sloan, Shirley 2013), lam in nm."""
    def g(x, mu, s1, s2):
        s = np.where(x < mu, s1, s2)
        return np.exp(-0.5 * ((x - mu) / s) ** 2)
    x = 1.056 * g(lam, 599.8, 37.9, 31.0) + 0.362 * g(lam, 442.0, 16.0, 26.7) - 0.065 * g(lam, 501.1, 20.4, 26.2)
    y = 0.821 * g(lam, 568.8, 46.9, 40.5) + 0.286 * g(lam, 530.9, 16.3, 31.1)
    z = 1.217 * g(lam, 437.0, 11.8, 36.0) + 0.681 * g(lam, 459.0, 26.0, 13.8)
    return x, y, z


def blackbody_rgb(temp):
    lam = np.linspace(380, 780, 401)
    l = lam * 1e-9
    planck = 1.0 / (l ** 5 * (np.exp(1.4388e-2 / (l * temp)) - 1.0))
    x, y, z = cie_xyz(lam)
    X, Y, Z = (planck * x).sum(), (planck * y).sum(), (planck * z).sum()
    rgb = np.array([3.2406 * X - 1.5372 * Y - 0.4986 * Z,
                    -0.9689 * X + 1.8758 * Y + 0.0415 * Z,
                    0.0557 * X - 0.2040 * Y + 1.0570 * Z])
    rgb = np.maximum(rgb, 0.0)
    return rgb / rgb.max()


def make_star_lut():
    img = np.zeros((1, 256, 3))
    for i in range(256):
        u = i / 255.0
        temp = 2500.0 * (30000.0 / 2500.0) ** u  # scara logaritmica
        img[0, i] = blackbody_rgb(temp)
    Image.fromarray((img * 255 + 0.5).astype(np.uint8), "RGB").save(OUT / "stele.png")


# ---------------------------------------------------------------------------------------------
# Zgomot periodic (se repeta pe orizontala: textura se infasoara pe sfera)

def periodic_noise(w, h, octaves, seed, wrap_y=False):
    rng = np.random.default_rng(seed)
    out = np.zeros((h, w))
    amp, total = 1.0, 0.0
    for o in range(octaves):
        cells_x = 4 * 2 ** o
        cells_y = max(2, cells_x * h // w)
        grid = rng.random((cells_y + 1, cells_x))
        grid = np.concatenate([grid, grid[:, :1]], axis=1)  # periodic pe x
        if wrap_y:
            grid[-1] = grid[0]
        ys = np.linspace(0, cells_y, h, endpoint=False)
        xs = np.linspace(0, cells_x, w, endpoint=False)
        y0, x0 = ys.astype(int), xs.astype(int)
        fy, fx = ys - y0, xs - x0
        fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
        y1 = np.minimum(y0 + 1, cells_y)
        a = grid[y0][:, x0] * (1 - fx) + grid[y0][:, x0 + 1] * fx
        b = grid[y1][:, x0] * (1 - fx) + grid[y1][:, x0 + 1] * fx
        out += amp * (a * (1 - fy[:, None]) + b * fy[:, None])
        total += amp
        amp *= 0.55
    return out / total


def make_planet():
    w, h = 1024, 512
    lat = (np.arange(h) + 0.5) / h  # 0 sus, 1 jos
    lon = (np.arange(w) + 0.5) / w
    turb = periodic_noise(w, h, 6, 11)
    turb2 = periodic_noise(w, h, 5, 12)
    # benzile: latitudinea deformata de turbulenta (mai puternica la ecuator)
    warp = lat[:, None] + 0.06 * (turb - 0.5) * (1.0 - 0.6 * np.abs(lat[:, None] - 0.5) * 2)
    bands = (np.sin(warp * 2 * math.pi * 5.3) + 0.6 * np.sin(warp * 2 * math.pi * 11.7 + 1.0)
             + 0.35 * np.sin(warp * 2 * math.pi * 19.1 + 2.0)) / 3.9 + 0.5
    bands = np.clip((bands - 0.5) * 1.6 + 0.5, 0, 1)
    fine = np.sin(warp * 2 * math.pi * 23.0 + turb2 * 3.0) * 0.5 + 0.5
    light = np.array([0.93, 0.84, 0.68])
    dark = np.array([0.66, 0.47, 0.32])
    pale = np.array([0.95, 0.92, 0.85])
    col = dark[None, None] * (1 - bands[..., None]) + light[None, None] * bands[..., None]
    col = col * (0.88 + 0.12 * fine[..., None])
    # zona ecuatoriala mai deschisa, polii mai inchisi si mai albastrui
    eq = np.exp(-((lat - 0.5) / 0.07) ** 2)[:, None, None]
    col = col * (1 - 0.5 * eq) + pale[None, None] * 0.5 * eq
    pole = (np.abs(lat - 0.5) * 2)[:, None, None] ** 4
    col = col * (1 - 0.45 * pole) + np.array([0.45, 0.50, 0.58])[None, None] * 0.45 * pole
    # furtuna ovala (lon 0.3, lat 0.62)
    dx = (lon[None, :] - 0.3)
    dx = (dx + 0.5) % 1.0 - 0.5
    dy = lat[:, None] - 0.62
    r = np.sqrt((dx / 0.055) ** 2 + (dy / 0.022) ** 2)
    ang = np.arctan2(dy / 0.022, dx / 0.055)
    swirl = np.sin(ang * 2 + r * 6 + turb * 4) * 0.5 + 0.5
    spot = np.clip(1.2 - r, 0, 1)[..., None]
    storm = np.array([0.80, 0.38, 0.24]) * (0.8 + 0.2 * swirl[..., None])
    col = col * (1 - spot) + storm * spot
    img = np.clip(col, 0, 1)
    Image.fromarray((img * 255 + 0.5).astype(np.uint8), "RGB").save(OUT / "planeta.png")


def make_rings():
    w = 512
    r = (np.arange(w) + 0.5) / w  # 0 = marginea interioara, 1 = cea exterioara
    rng = np.random.default_rng(5)
    ripple = np.convolve(rng.random(w + 64), np.ones(9) / 9, "same")[32:32 + w]
    dens = 0.55 + 0.45 * ripple
    dens *= np.clip(r / 0.06, 0, 1) * np.clip((1 - r) / 0.04, 0, 1)
    for c, width, depth in ((0.58, 0.035, 0.95), (0.86, 0.01, 0.8), (0.25, 0.02, 0.5), (0.4, 0.008, 0.6)):
        dens *= 1 - depth * np.exp(-((r - c) / width) ** 2)
    dens *= np.where(r < 0.25, 0.45, 1.0)  # inelul interior, mai transparent
    col = np.array([0.86, 0.78, 0.64])[None] * (0.8 + 0.2 * ripple[:, None])
    col = col * (1 - 0.3 * r[:, None]) + np.array([0.6, 0.6, 0.62])[None] * 0.3 * r[:, None]
    rgba = np.concatenate([col, np.clip(dens, 0, 1)[:, None]], axis=1)
    img = np.repeat(rgba[None], 4, axis=0)
    Image.fromarray((img * 255 + 0.5).astype(np.uint8), "RGBA").save(OUT / "inele.png")


def make_sky():
    w, h = 2048, 1024
    rng = np.random.default_rng(21)
    img = np.zeros((h, w, 3))
    # o nebulozitate foarte slaba, ca fundalul sa nu fie negru plat
    neb = periodic_noise(w, h, 6, 31)
    neb2 = periodic_noise(w, h, 5, 32)
    img += (np.clip(neb - 0.5, 0, 1) ** 2 * 0.06)[..., None] * np.array([0.35, 0.25, 0.55])
    img += (np.clip(neb2 - 0.55, 0, 1) ** 2 * 0.05)[..., None] * np.array([0.2, 0.35, 0.55])
    # stele: distributie uniforma pe sfera (latitudinea dupa arcsin)
    n = 9000
    u = rng.random(n)
    v = np.arcsin(rng.uniform(-1, 1, n)) / math.pi + 0.5
    xs, ys = (u * w).astype(int), (v * h).astype(int)
    mag = rng.random(n) ** 6
    temp = rng.random(n)
    for x, y, m, t in zip(xs, ys, mag, temp):
        c = np.array([1.0, 0.85 + 0.15 * t, 0.7 + 0.3 * t]) * (0.08 + 0.6 * m)
        img[y, x] += c
        if m > 0.8:  # stelele stralucitoare, cu un mic halou
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                img[(y + dy) % h, (x + dx) % w] += c * 0.3
    # galaxii departate (elipse mici, difuze)
    for k in range(7):
        cx, cy = rng.integers(0, w), rng.integers(h // 5, 4 * h // 5)
        a, b = rng.uniform(6, 16), rng.uniform(2, 6)
        ang = rng.uniform(0, math.pi)
        yy, xx = np.mgrid[-24:25, -24:25]
        xr = xx * math.cos(ang) + yy * math.sin(ang)
        yr = -xx * math.sin(ang) + yy * math.cos(ang)
        g = np.exp(-((xr / a) ** 2 + (yr / b) ** 2) * 2.0)
        core = np.exp(-((xr / (a * 0.25)) ** 2 + (yr / (b * 0.25)) ** 2))
        col = np.array([0.9, 0.85, 1.0]) if k % 2 else np.array([1.0, 0.9, 0.75])
        patch = (g * 0.12 + core * 0.35)[..., None] * col
        ys_ = (cy + yy[:, 0]) % h
        xs_ = (cx + xx[0]) % w
        img[np.ix_(ys_, xs_)] += patch
    img = np.clip(img, 0, 1) ** (1 / 1.2)
    Image.fromarray((img * 255 + 0.5).astype(np.uint8), "RGB").save(OUT / "cer.png")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    make_star_lut()
    make_planet()
    make_rings()
    make_sky()
    print("p21_galaxie: stele.png, planeta.png, inele.png, cer.png in", OUT)
