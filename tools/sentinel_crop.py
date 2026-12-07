#!/usr/bin/env python3
"""Decupeaza o imagine satelitara Sentinel-2 (culori naturale) pe aceeasi grila ca srtm_crop.py.

Imaginile Sentinel-2 L2A sunt gratuite (Copernicus, atribuire: "Contains modified Copernicus Sentinel
data <an>"). Pe AWS (https://registry.opendata.aws/sentinel-2-l2a-cogs/) fiecare scena are un fisier
TCI.tif (RGB, 10 m/pixel, GeoTIFF in proiectia UTM). Scena se alege dupa tile-ul MGRS (de ex. 35TLL
pentru Brasov) si dupa acoperirea cu nori, din fisierul .json al scenei.

Grila de iesire este cea din srtm_crop.py (metri pe est si pe sud fata de centru), deci textura se
potriveste exact peste relief: u = 0 la vest, v = 0 la nord (randul 0 al imaginii).

Utilizare (pip install rasterio pyproj):
  python tools/sentinel_crop.py https://sentinel-cogs.s3.us-west-2.amazonaws.com/sentinel-s2-l2a-cogs/35/T/LL/2023/8/S2B_35TLL_20230808_0_L2A/TCI.tif \
      --center 45.60 25.58 --size-km 12 --pixels 2048 --out ortofoto.jpg
"""

from __future__ import annotations

import argparse
import math
from pathlib import Path

import numpy as np
import rasterio
from PIL import Image
from pyproj import Transformer
from rasterio.windows import from_bounds


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("tci", help="cale sau URL catre TCI.tif")
    p.add_argument("--center", type=float, nargs=2, metavar=("LAT", "LON"), required=True)
    p.add_argument("--size-km", type=float, nargs="+", required=True, help="latura (sau x z), ca la srtm_crop.py")
    p.add_argument("--pixels", type=int, nargs="+", required=True, help="pixeli pe latura (sau x z)")
    p.add_argument("--gain", type=float, default=1.0, help="luminozitate (TCI e destul de intunecat)")
    p.add_argument("--out", type=Path, required=True)
    a = p.parse_args()

    lat_c, lon_c = a.center
    size_x, size_z = (a.size_km * 2)[:2]
    nx, nz = (a.pixels * 2)[:2]
    sx = (np.arange(nx) / (nx - 1) - 0.5) * size_x * 1000.0
    sz = (np.arange(nz) / (nz - 1) - 0.5) * size_z * 1000.0
    lon = lon_c + sx / (111_320.0 * math.cos(math.radians(lat_c)))
    lat = lat_c - sz / 111_320.0
    lon_g, lat_g = np.meshgrid(lon, lat)

    with rasterio.open(a.tci) as src:
        tr = Transformer.from_crs("EPSG:4326", src.crs, always_xy=True)
        x, y = tr.transform(lon_g, lat_g)
        win = from_bounds(x.min() - 20, y.min() - 20, x.max() + 20, y.max() + 20, src.transform).round_offsets().round_lengths()
        data = src.read(window=win).astype(np.float32)  # (3, h, w)
        wt = src.window_transform(win)
    inv = ~wt
    col, row = inv * (x, y)
    c0 = np.clip(np.floor(col).astype(int), 0, data.shape[2] - 2)
    r0 = np.clip(np.floor(row).astype(int), 0, data.shape[1] - 2)
    fc, fr = (col - c0)[None], (row - r0)[None]
    img = (data[:, r0, c0] * (1 - fc) * (1 - fr) + data[:, r0, c0 + 1] * fc * (1 - fr) +
           data[:, r0 + 1, c0] * (1 - fc) * fr + data[:, r0 + 1, c0 + 1] * fc * fr)
    img = np.clip(img * a.gain, 0, 255).astype(np.uint8).transpose(1, 2, 0)
    a.out.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(img).save(a.out, quality=88)
    print(f"{a.out}: {nx} x {nz}, {size_x * 1000 / (nx - 1):.2f} m/pixel")


if __name__ == "__main__":
    main()
