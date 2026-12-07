#!/usr/bin/env python3
"""Mini-biblioteca pentru modelele OBJ ale proiectelor (generate din cod, fara licente de terti).

Fiecare piesa (cutie, cilindru, con, elipsoid) are coordonatele de textura intr-o "regiune" a unei
texturi atlas: (u0, v0, u1, v1). Texturile atlas se deseneaza cu PIL in scripturile fiecarui proiect.

  m = Model()
  m.box((0, 1, 0), (2, 2, 4), region=(0, 0, 0.5, 0.5))
  m.cylinder((0, 0, 0), radius=1, length=5, axis="z", region=(0.5, 0, 1, 0.5))
  m.save("avion.obj")
"""

from __future__ import annotations

import math
from pathlib import Path

Vec = tuple[float, float, float]


def _rot(p: Vec, rot: Vec) -> Vec:
    """Rotatie Euler in grade, in ordinea X, Y, Z."""
    x, y, z = p
    rx, ry, rz = (math.radians(a) for a in rot)
    y, z = y * math.cos(rx) - z * math.sin(rx), y * math.sin(rx) + z * math.cos(rx)
    x, z = x * math.cos(ry) + z * math.sin(ry), -x * math.sin(ry) + z * math.cos(ry)
    x, y = x * math.cos(rz) - y * math.sin(rz), x * math.sin(rz) + y * math.cos(rz)
    return (x, y, z)


class Model:
    def __init__(self) -> None:
        self.v: list[Vec] = []
        self.vt: list[tuple[float, float]] = []
        self.vn: list[Vec] = []
        self.faces: list[list[tuple[int, int, int]]] = []

    def _add(self, verts, faces, center, rot, region) -> None:
        """verts: lista de (pozitie, normala, (u, v) in [0,1]); faces: liste de indici locali."""
        u0, v0, u1, v1 = region
        base_v = len(self.v)
        for p, n, (u, w) in verts:
            p = _rot(p, rot)
            n = _rot(n, rot)
            self.v.append((p[0] + center[0], p[1] + center[1], p[2] + center[2]))
            length = math.sqrt(sum(c * c for c in n)) or 1.0
            self.vn.append(tuple(c / length for c in n))
            self.vt.append((u0 + (u1 - u0) * u, v0 + (v1 - v0) * w))
        for f in faces:
            self.faces.append([(base_v + i + 1, base_v + i + 1, base_v + i + 1) for i in f])

    def box(self, center: Vec, size: Vec, rot: Vec = (0, 0, 0), region=(0, 0, 1, 1)) -> "Model":
        sx, sy, sz = (s / 2 for s in size)
        faces_def = [
            ((1, 0, 0), [(sx, -sy, sz), (sx, -sy, -sz), (sx, sy, -sz), (sx, sy, sz)]),
            ((-1, 0, 0), [(-sx, -sy, -sz), (-sx, -sy, sz), (-sx, sy, sz), (-sx, sy, -sz)]),
            ((0, 1, 0), [(-sx, sy, sz), (sx, sy, sz), (sx, sy, -sz), (-sx, sy, -sz)]),
            ((0, -1, 0), [(-sx, -sy, -sz), (sx, -sy, -sz), (sx, -sy, sz), (-sx, -sy, sz)]),
            ((0, 0, 1), [(-sx, -sy, sz), (sx, -sy, sz), (sx, sy, sz), (-sx, sy, sz)]),
            ((0, 0, -1), [(sx, -sy, -sz), (-sx, -sy, -sz), (-sx, sy, -sz), (sx, sy, -sz)]),
        ]
        verts, faces = [], []
        for n, quad in faces_def:
            start = len(verts)
            for p, uv in zip(quad, [(0, 0), (1, 0), (1, 1), (0, 1)]):
                verts.append((p, n, uv))
            faces.append([start, start + 1, start + 2, start + 3])
        self._add(verts, faces, center, rot, region)
        return self

    def cylinder(self, center: Vec, radius: float, length: float, axis="y", segments=20, caps=True,
                 radius_end: float | None = None, rot: Vec = (0, 0, 0), region=(0, 0, 1, 1),
                 arc: float = 360.0) -> "Model":
        """Cilindru (sau trunchi de con cu radius_end) centrat in 'center', de-a lungul axei date."""
        r1 = radius
        r2 = radius if radius_end is None else radius_end
        verts, faces = [], []
        full = arc >= 360.0
        count = segments + 1
        for i in range(count):
            a = math.radians(arc) * i / segments
            c, s = math.cos(a), math.sin(a)
            slope = (r1 - r2) / length
            for k, (r, y) in enumerate(((r1, -length / 2), (r2, length / 2))):
                verts.append(((c * r, y, s * r), (c, slope, s), (i / segments, k)))
        for i in range(segments):
            a = 2 * i
            faces.append([a, a + 1, a + 3, a + 2])
        if caps and full:
            for k, (r, y, ny) in enumerate(((r1, -length / 2, -1), (r2, length / 2, 1))):
                if r <= 1e-6:
                    continue
                start = len(verts)
                for i in range(segments):
                    a = 2 * math.pi * i / segments
                    verts.append(((math.cos(a) * r, y, math.sin(a) * r), (0, ny, 0),
                                  (0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a))))
                ring = list(range(start, start + segments))
                faces.append(ring[::-1] if ny > 0 else ring)
        # orientarea dupa axa ceruta (cilindrul e construit pe OY)
        if axis == "x":
            verts = [((p[1], -p[0], p[2]), (n[1], -n[0], n[2]), uv) for p, n, uv in verts]
        elif axis == "z":
            verts = [((p[0], -p[2], p[1]), (n[0], -n[2], n[1]), uv) for p, n, uv in verts]
        self._add(verts, faces, center, rot, region)
        return self

    def cone(self, center: Vec, radius: float, length: float, axis="y", segments=20, rot: Vec = (0, 0, 0),
             region=(0, 0, 1, 1)) -> "Model":
        return self.cylinder(center, radius, length, axis, segments, True, 0.0, rot, region)

    def ellipsoid(self, center: Vec, radii: Vec, slices=24, stacks=12, rot: Vec = (0, 0, 0),
                  region=(0, 0, 1, 1)) -> "Model":
        verts, faces = [], []
        for j in range(stacks + 1):
            phi = math.pi * j / stacks
            for i in range(slices + 1):
                th = 2 * math.pi * i / slices
                n = (math.sin(phi) * math.cos(th), math.cos(phi), math.sin(phi) * math.sin(th))
                p = (n[0] * radii[0], n[1] * radii[1], n[2] * radii[2])
                nn = (n[0] / radii[0], n[1] / radii[1], n[2] / radii[2])
                verts.append((p, nn, (i / slices, 1 - j / stacks)))
        for j in range(stacks):
            for i in range(slices):
                a = j * (slices + 1) + i
                b = a + slices + 1
                faces.append([a, a + 1, b + 1, b])
        self._add(verts, faces, center, rot, region)
        return self

    def save(self, path: str | Path, comment: str = "") -> None:
        path = Path(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("w", encoding="utf-8") as f:
            f.write(f"# {comment or path.stem} - generat de tools/model_kit.py\n")
            for p in self.v:
                f.write(f"v {p[0]:.4f} {p[1]:.4f} {p[2]:.4f}\n")
            for t in self.vt:
                f.write(f"vt {t[0]:.4f} {t[1]:.4f}\n")
            for n in self.vn:
                f.write(f"vn {n[0]:.4f} {n[1]:.4f} {n[2]:.4f}\n")
            for face in self.faces:
                f.write("f " + " ".join(f"{a}/{b}/{c}" for a, b, c in face) + "\n")
        print(f"{path}: {len(self.v)} varfuri, {len(self.faces)} fete")
