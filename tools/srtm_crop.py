#!/usr/bin/env python3
"""Decupeaza o zona dintr-un tile SRTM (.hgt) si o salveaza ca PNG gri pe 16 biti (metri).

Tile-urile SRTM de 1 secunda de arc (3601 x 3601 puncte, ~30 m) se descarca gratuit, de exemplu din
Terrain Tiles pe AWS (https://registry.opendata.aws/terrain-tiles/, format "skadi"):

  https://s3.amazonaws.com/elevation-tiles-prod/skadi/N45/N45E025.hgt.gz   (Brasov, Bran, Prahova)

Punctele se reesantioneaza pe o grila patrata (aceeasi distanta in metri pe est-vest si nord-sud),
cu randul 0 al imaginii la nord. Proiectul il citeste cu proiect::Heightfield::FromPng16(cale, celula).

Utilizare:
  python tools/srtm_crop.py N45E025.hgt --center 45.60 25.57 --size-km 16 --pixels 513 --out relief.png
"""

from __future__ import annotations

import argparse
import gzip
import math
from pathlib import Path

import numpy as np
from PIL import Image


def read_hgt(path: Path) -> tuple[np.ndarray, int, int]:
    raw = gzip.open(path).read() if path.suffix == ".gz" else path.read_bytes()
    data = np.frombuffer(raw, dtype=">i2")
    n = int(math.isqrt(data.size))
    grid = data.reshape(n, n).astype(np.float32)
    grid[grid < -1000] = 0.0  # golurile din SRTM (-32768)
    # Numele fisierului da coltul sud-vest: N45E025 -> lat 45, lon 25
    name = path.name.split(".")[0]
    lat = int(name[1:3]) * (1 if name[0] == "N" else -1)
    lon = int(name[4:7]) * (1 if name[3] == "E" else -1)
    return grid, lat, lon


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("tile", type=Path)
    p.add_argument("--center", type=float, nargs=2, metavar=("LAT", "LON"), required=True)
    p.add_argument("--size-km", type=float, nargs="+", required=True, help="latura (sau est-vest nord-sud)")
    p.add_argument("--pixels", type=int, nargs="+", required=True, help="puncte pe latura (sau x z)")
    p.add_argument("--out", type=Path, required=True)
    a = p.parse_args()

    grid, lat0, lon0 = read_hgt(a.tile)
    n = grid.shape[0]
    size_x, size_z = (a.size_km * 2)[:2]
    px, pz = (a.pixels * 2)[:2]
    lat_c, lon_c = a.center
    m_per_deg_lat = 111_320.0
    m_per_deg_lon = 111_320.0 * math.cos(math.radians(lat_c))

    xs = (np.arange(px) / (px - 1) - 0.5) * size_x * 1000.0  # metri spre est
    zs = (np.arange(pz) / (pz - 1) - 0.5) * size_z * 1000.0  # metri spre sud
    lon = lon_c + xs / m_per_deg_lon
    lat = lat_c - zs / m_per_deg_lat
    col = (lon - lon0) * (n - 1)
    row = (lat0 + 1 - lat) * (n - 1)
    cc, rr = np.meshgrid(col, row)
    c0 = np.clip(np.floor(cc).astype(int), 0, n - 2)
    r0 = np.clip(np.floor(rr).astype(int), 0, n - 2)
    fc, fr = cc - c0, rr - r0
    h = (grid[r0, c0] * (1 - fc) * (1 - fr) + grid[r0, c0 + 1] * fc * (1 - fr) +
         grid[r0 + 1, c0] * (1 - fc) * fr + grid[r0 + 1, c0 + 1] * fc * fr)

    img = Image.fromarray(np.clip(h, 0, 65535).astype(np.uint16))
    a.out.parent.mkdir(parents=True, exist_ok=True)
    img.save(a.out)
    cell = size_x * 1000.0 / (px - 1)
    print(f"{a.out}: {px} x {pz}, celula {cell:.2f} m, inaltimi {h.min():.0f} - {h.max():.0f} m")


if __name__ == "__main__":
    main()
