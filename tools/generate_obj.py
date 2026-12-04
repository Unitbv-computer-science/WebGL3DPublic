"""Genereaza modelele OBJ pentru Lab 9 (resources/models/*.obj), cu formate de fete diferite:

  torus.obj  v + vt + vn, fete patrulatere "f v/vt/vn"   (normale netede)
  gem.obj    v + vn,      fete "f v//vn", inclusiv un octogon (normale pe fata)
  hill.obj   doar v,      fete patrulatere "f v"           (normalele se calculeaza la incarcare)

Modelele sunt construite matematic, deci nu au restrictii de licenta.
Rulare: python tools/generate_obj.py
"""

import math
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent / "resources" / "models"


def fmt(values) -> str:
    return " ".join(f"{x:.5f}" for x in values)


def torus(major: float = 1.0, minor: float = 0.4, rings: int = 32, sides: int = 16) -> str:
    lines = ["# tor: v/vt/vn, patrulatere", "o torus"]
    for i in range(rings + 1):
        u = i / rings
        a = u * 2 * math.pi
        for j in range(sides + 1):
            v = j / sides
            b = v * 2 * math.pi
            center = (major * math.cos(a), 0.0, major * math.sin(a))
            normal = (math.cos(b) * math.cos(a), math.sin(b), math.cos(b) * math.sin(a))
            lines.append("v " + fmt(c + minor * n for c, n in zip(center, normal)))
            lines.append("vt " + fmt((u * 4, v)))
            lines.append("vn " + fmt(normal))
    stride = sides + 1
    for i in range(rings):
        for j in range(sides):
            a = i * stride + j + 1
            b = a + stride
            # ordine anti-orar privita din exterior
            quad = [a, a + 1, b + 1, b]
            lines.append("f " + " ".join(f"{k}/{k}/{k}" for k in quad))
    return "\n".join(lines) + "\n"


def gem(sides: int = 8) -> str:
    table = [(0.5 * math.cos(2 * math.pi * k / sides), 0.45, 0.5 * math.sin(2 * math.pi * k / sides)) for k in range(sides)]
    girdle = [(math.cos(2 * math.pi * (k + 0.5) / sides), 0.0, math.sin(2 * math.pi * (k + 0.5) / sides)) for k in range(sides)]
    tip = (0.0, -1.1, 0.0)
    positions = table + girdle + [tip]
    faces = [list(reversed(range(sides)))]  # masa (octogon), vazuta de sus anti-orar
    for k in range(sides):
        n = (k + 1) % sides
        faces.append([k, n, sides + k])                   # coroana: triunghi in sus
        faces.append([sides + k, n, sides + n])          # coroana: triunghi in jos
        faces.append([sides + k, sides + n, 2 * sides])  # pavilion
    lines = ["# piatra pretioasa: v//vn, normale pe fata, o fata cu 8 laturi", "o gem"]
    lines += ["v " + fmt(p) for p in positions]
    normals = []
    for f in faces:
        p0, p1, p2 = (positions[i] for i in f[:3])
        e1 = [p1[i] - p0[i] for i in range(3)]
        e2 = [p2[i] - p0[i] for i in range(3)]
        n = (e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0])
        length = math.sqrt(sum(c * c for c in n))
        normals.append(tuple(c / length for c in n))
    lines += ["vn " + fmt(n) for n in normals]
    for index, f in enumerate(faces):
        lines.append("f " + " ".join(f"{i + 1}//{index + 1}" for i in f))
    return "\n".join(lines) + "\n"


def hill(cells: int = 24, size: float = 3.0) -> str:
    lines = ["# deal: doar pozitii, fara normale si fara coordonate de textura", "o hill"]
    for i in range(cells + 1):
        for j in range(cells + 1):
            x = (j / cells - 0.5) * size
            z = (i / cells - 0.5) * size
            y = 0.6 * math.exp(-(x * x + z * z)) + 0.08 * math.sin(4 * x) * math.cos(3 * z)
            lines.append("v " + fmt((x, y, z)))
    stride = cells + 1
    for i in range(cells):
        for j in range(cells):
            a = i * stride + j + 1
            b = a + stride
            lines.append(f"f {a} {b} {b + 1} {a + 1}")
    return "\n".join(lines) + "\n"


def main() -> None:
    ROOT.mkdir(parents=True, exist_ok=True)
    for name, text in [("torus.obj", torus()), ("gem.obj", gem()), ("hill.obj", hill())]:
        (ROOT / name).write_text(text, encoding="ascii", newline="\n")
        print("scris", (ROOT / name).relative_to(ROOT.parent.parent))


if __name__ == "__main__":
    main()
