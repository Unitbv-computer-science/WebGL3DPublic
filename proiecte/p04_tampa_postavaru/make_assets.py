#!/usr/bin/env python3
"""Genereaza modelele si traseele proiectului 4 in assets/ (rulati din radacina repository-ului).

  python proiecte/p04_tampa_postavaru/make_assets.py

Relieful si imaginea satelitara (aceeasi grila de 12 x 12 km, centrul la 45.605 N, 25.585 E):
  python tools/srtm_crop.py N45E025.hgt --center 45.605 25.585 --size-km 12 --pixels 513 \\
      --out proiecte/p04_tampa_postavaru/assets/relief.png
  python tools/sentinel_crop.py https://sentinel-cogs.s3.us-west-2.amazonaws.com/sentinel-s2-l2a-cogs/35/T/LL/2022/7/S2A_35TLL_20220722_0_L2A/TCI.tif \\
      --center 45.605 25.585 --size-km 12 --pixels 2048 --gain 1.35 --out proiecte/p04_tampa_postavaru/assets/ortofoto.jpg

Traseele GPX sunt aproximative (desenate de noi dupa relief), doar ca exemplu de format.
"""

import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"


# ---------------------------------------------------------------------------------------------
# Literele de pe Tampa: fiecare litera din segmente (bare) in coordonate 0..1 (latime 0.7, inaltime 1).

STROKES = {
    "B": [(0, 0, 0, 1), (0, 1, 0.5, 1), (0, 0.5, 0.5, 0.5), (0, 0, 0.55, 0), (0.55, 0.55, 0.55, 0.95),
          (0.6, 0.05, 0.6, 0.45), (0.5, 1, 0.55, 0.95), (0.5, 0.5, 0.55, 0.55), (0.55, 0, 0.6, 0.05),
          (0.5, 0.5, 0.6, 0.45)],
    "R": [(0, 0, 0, 1), (0, 1, 0.55, 1), (0.55, 1, 0.6, 0.95), (0.6, 0.95, 0.6, 0.55), (0.6, 0.55, 0.55, 0.5),
          (0, 0.5, 0.55, 0.5), (0.25, 0.5, 0.65, 0)],
    "A": [(0, 0, 0.33, 1), (0.33, 1, 0.66, 0), (0.15, 0.4, 0.51, 0.4)],
    "S": [(0.05, 1, 0.65, 1), (0, 0.95, 0, 0.55), (0.05, 0.5, 0.6, 0.5), (0.65, 0.45, 0.65, 0.05),
          (0, 0, 0.6, 0), (0.05, 1, 0, 0.95), (0, 0.55, 0.05, 0.5), (0.6, 0.5, 0.65, 0.45), (0.65, 0.05, 0.6, 0),
          (0.3, -0.12, 0.25, -0.3)],  # ultimul segment: virgula lui S
    "O": [(0.05, 0, 0.6, 0), (0.05, 1, 0.6, 1), (0, 0.05, 0, 0.95), (0.65, 0.05, 0.65, 0.95),
          (0, 0.95, 0.05, 1), (0.6, 1, 0.65, 0.95), (0, 0.05, 0.05, 0), (0.6, 0, 0.65, 0.05)],
    "V": [(0, 1, 0.33, 0), (0.33, 0, 0.66, 1)],
}


def letters() -> None:
    m = Model()
    height, thick, depth, gap = 10.0, 1.3, 0.8, 2.5
    x = 0.0
    word = "BRASOV"
    total = len(word) * (0.7 * height + gap) - gap
    for ch in word:
        for x0, y0, x1, y1 in STROKES[ch]:
            ax, ay = x + x0 * height - total / 2, y0 * height
            bx, by = x + x1 * height - total / 2, y1 * height
            length = math.hypot(bx - ax, by - ay) + thick
            angle = math.degrees(math.atan2(by - ay, bx - ax))
            m.box(((ax + bx) / 2, (ay + by) / 2 + 2.5, 0), (length, thick, depth), rot=(0, 0, angle))
        x += 0.7 * height + gap
    # Stalpii de sustinere din spate, pana in pamant.
    for i in range(len(word)):
        px = i * (0.7 * height + gap) - total / 2 + 0.35 * height
        m.box((px, 1.0, -1.0), (0.4, 9.0, 0.4))
    m.save(OUT / "litere.obj", "litere")


# ---------------------------------------------------------------------------------------------
# Telegondola: cabina, stalp, statie.

def gondola() -> None:
    c = Model()
    c.box((0, -3.2, 0), (2.4, 2.2, 2.4))           # cabina (agatata sub cablu, cablul la y = 0)
    c.box((0, -2.0, 0), (2.6, 0.2, 2.6))           # acoperisul
    c.box((0, -1.0, 0), (0.15, 2.0, 0.15))         # bratul
    c.box((0, 0, 0), (0.8, 0.4, 0.4))              # rotile pe cablu
    c.save(OUT / "cabina.obj", "cabina")

    t = Model()
    t.box((0, 9, 0), (1.0, 18, 1.0))
    t.box((0, 18, 0), (9.0, 0.8, 0.8))             # traversa cu cele doua cabluri (x = -4 si 4)
    t.box((0, 0.5, 0), (2.5, 1.0, 2.5))
    t.save(OUT / "stalp.obj", "stalp")

    s = Model()
    s.box((0, 4, 0), (14, 8, 18))
    s.box((0, 8.5, 0), (16, 1, 20))
    s.save(OUT / "statie.obj", "statie")


# ---------------------------------------------------------------------------------------------
# Trasee GPX (aproximative).

def write_gpx(path: Path, name: str, points: list[tuple[float, float]]) -> None:
    pts = "\n".join(f'      <trkpt lat="{lat:.6f}" lon="{lon:.6f}"></trkpt>' for lat, lon in points)
    path.write_text(f"""<?xml version="1.0" encoding="UTF-8"?>
<gpx version="1.1" creator="WebGL3D make_assets.py" xmlns="http://www.topografix.com/GPX/1/1">
  <trk>
    <name>{name}</name>
    <trkseg>
{pts}
    </trkseg>
  </trk>
</gpx>
""", encoding="utf-8")


def zigzag(a: tuple[float, float], b: tuple[float, float], turns: int, width: float) -> list[tuple[float, float]]:
    """Serpentine intre a si b: puncte alternativ la stanga si la dreapta dreptei ab."""
    (la, oa), (lb, ob) = a, b
    dx, dy = ob - oa, lb - la
    nx, ny = -dy, dx
    norm = math.hypot(nx, ny)
    nx, ny = nx / norm * width, ny / norm * width
    pts = [a]
    for i in range(1, turns):
        t = i / turns
        s = 1 if i % 2 else -1
        pts.append((la + dy * t + ny * s, oa + dx * t + nx * s))
    pts.append(b)
    return pts


def trails() -> None:
    tampa = zigzag((45.6400, 25.5895), (45.6353, 25.5967), 12, 0.0010)
    write_gpx(OUT / "traseu_tampa.gpx", "Serpentinele Tampei", tampa)
    poiana = [(45.5955, 25.5545), (45.5920, 25.5540), (45.5890, 25.5560), (45.5860, 25.5550),
              (45.5830, 25.5565), (45.5800, 25.5555), (45.5770, 25.5575), (45.5740, 25.5580),
              (45.5709, 25.5597), (45.5695, 25.5620), (45.5675, 25.5645)]
    write_gpx(OUT / "traseu_postavaru.gpx", "Poiana Brasov - Cristianul Mare - Postavaru", poiana)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    letters()
    gondola()
    trails()
