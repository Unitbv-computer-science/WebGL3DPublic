"""Genereaza atlasul de texturi pentru Lab 6 (resources/textures/atlas.png).

Atlasul are 256x256 pixeli, 4x4 celule de 64x64, numerotate de la 0, pe randuri, de sus in jos:
  0..7   o moneda care se roteste (8 cadre de animatie, fundal transparent)
  8..15  dale pentru o harta: iarba, apa, nisip, piatra, caramida, lemn, lava, zapada

Totul este generat procedural, fara restrictii de licenta. Rulare: python tools/generate_atlas.py
"""

from pathlib import Path

import numpy as np
from PIL import Image

CELL = 64
GRID = 4
ROOT = Path(__file__).resolve().parent.parent / "resources" / "textures"
rng = np.random.default_rng(7)

yy, xx = np.mgrid[0:CELL, 0:CELL].astype(np.float32)
u = (xx + 0.5) / CELL  # 0..1 de la stanga la dreapta
v = (yy + 0.5) / CELL  # 0..1 de sus in jos


def noise(scale: float = 1.0) -> np.ndarray:
    """Zgomot neted (suma de sinusoide cu faze aleatoare), periodic pe celula."""
    n = np.zeros((CELL, CELL), np.float32)
    for k in range(1, 5):
        fx, fy = rng.integers(1, 4, 2) * k
        phase = rng.uniform(0, 2 * np.pi)
        n += np.sin(2 * np.pi * (fx * u + fy * v) + phase) / k
    return 0.5 + 0.5 * n / 2.1 * scale


def coin(frame: int) -> np.ndarray:
    angle = frame / 8 * 2 * np.pi
    half_width = max(abs(np.cos(angle)), 0.08) * 0.42
    dx = (u - 0.5) / half_width
    dy = (v - 0.5) / 0.42
    r = np.sqrt(dx * dx + dy * dy)
    inside = r <= 1.0
    face = np.cos(angle) >= 0
    gold = np.array([1.0, 0.78, 0.2]) if face else np.array([0.85, 0.6, 0.15])
    shade = np.clip(1.15 - 0.45 * r, 0, 1)[..., None]
    rgb = gold * shade
    ring = (r > 0.78) & inside
    rgb[ring] *= 0.7
    # o stea pe fata monedei (se vede doar cand moneda e intoarsa spre noi)
    if face:
        star = (np.abs(dx) + np.abs(dy) < 0.45) | (np.abs(dx * dy) < 0.02) & (r < 0.6)
        rgb[star & inside] = np.array([1.0, 0.95, 0.6])
    alpha = inside.astype(np.float32)
    return np.dstack([rgb, alpha])


def tile(kind: int) -> np.ndarray:
    n = noise()
    if kind == 0:  # iarba
        rgb = np.dstack([0.2 + 0.1 * n, 0.55 + 0.25 * n, 0.15 + 0.05 * n])
    elif kind == 1:  # apa
        w = 0.5 + 0.5 * np.sin(2 * np.pi * (3 * u + 0.5 * np.sin(2 * np.pi * v)))
        rgb = np.dstack([0.1 + 0.1 * w, 0.35 + 0.15 * w, 0.75 + 0.2 * w])
    elif kind == 2:  # nisip
        rgb = np.dstack([0.85 + 0.1 * n, 0.75 + 0.1 * n, 0.5 + 0.1 * n])
    elif kind == 3:  # piatra
        g = 0.4 + 0.3 * n
        rgb = np.dstack([g, g, g * 1.05])
    elif kind == 4:  # caramida: 4 randuri de caramizi decalate
        row = np.floor(v * 4)
        bu = (u + 0.5 * (row % 2)) % 0.5
        mortar = (v * 4 % 1 < 0.1) | (bu < 0.05)
        rgb = np.dstack([0.65 + 0.15 * n, 0.25 + 0.05 * n, 0.2 + 0.05 * n])
        rgb[mortar] = np.array([0.8, 0.78, 0.72])
    elif kind == 5:  # lemn: scanduri cu fibra
        grain = 0.5 + 0.5 * np.sin(2 * np.pi * (v * 3 + 6 * u + 0.3 * n))
        rgb = np.dstack([0.55 + 0.15 * grain, 0.35 + 0.1 * grain, 0.18 + 0.05 * grain])
        rgb[(u * 3 % 1) < 0.04] *= 0.5
    elif kind == 6:  # lava
        hot = np.clip(1.6 * n - 0.3, 0, 1)
        rgb = np.dstack([0.6 + 0.4 * hot, 0.1 + 0.6 * hot ** 2, 0.05 + 0.1 * hot ** 4])
    else:  # zapada
        g = 0.88 + 0.1 * n
        rgb = np.dstack([g * 0.97, g * 0.98, g])
    return np.dstack([np.clip(rgb, 0, 1), np.ones((CELL, CELL))])


def main() -> None:
    atlas = np.zeros((GRID * CELL, GRID * CELL, 4), np.float32)
    cells = [coin(i) for i in range(8)] + [tile(i) for i in range(8)]
    for index, cell in enumerate(cells):
        r, c = divmod(index, GRID)
        atlas[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL] = cell
    ROOT.mkdir(parents=True, exist_ok=True)
    path = ROOT / "atlas.png"
    Image.fromarray(np.clip(atlas * 255 + 0.5, 0, 255).astype(np.uint8), "RGBA").save(path, optimize=True)
    print("scris", path.relative_to(ROOT.parent.parent))


if __name__ == "__main__":
    main()
