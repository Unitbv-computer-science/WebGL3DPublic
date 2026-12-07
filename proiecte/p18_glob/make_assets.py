#!/usr/bin/env python3
"""Genereaza datele si texturile proiectului 18 in assets/ (rulati din radacina repository-ului).

  python proiecte/p18_glob/make_assets.py

Surse (descarcate o singura data intr-un director temporar):
  - Natural Earth 1:110m (tarile, capitalele, lacurile, raurile) si 1:50m (localitatile, pentru luminile de noapte),
    GeoJSON din github.com/nvkelso/natural-earth-vector: domeniu public.
  - Relieful si batimetria: Terrain Tiles (registry.opendata.aws/terrain-tiles), formatul "terrarium", zoom 3;
    la acest zoom datele vin din ETOPO1 si GMTED2010 (domeniu public).
Rezultate (proiectie echirectangulara: u = longitudinea, v = latitudinea):
  pamant.jpg (2048 x 1024: harta fizica cu ape, relief umbrit si granite), normale.png (normal map in spatiul
  tangent est/nord/sus, alfa = apa), noapte.jpg (luminile oraselor), nori.png (stratul de nori, alfa),
  tari.png (textura de id-uri: valoarea pixelului = id-ul tarii, 0 = ocean), inaltimi.png (512 x 256, 16 biti,
  inaltimea uscatului in metri), etichete.png (numele capitalelor, atlas), tari.txt, capitale.txt, avion.obj.
Sunetele se genereaza cu: python tools/sound_kit.py p18_glob
"""

import io
import json
import math
import random
import sys
import tempfile
import unicodedata
import urllib.request
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from model_kit import Model  # noqa: E402

OUT = Path(__file__).resolve().parent / "assets"
CACHE = Path(tempfile.gettempdir()) / "webgl3d_p18"
NE = "https://raw.githubusercontent.com/nvkelso/natural-earth-vector/master/geojson/"
TERRARIUM = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/3/{x}/{y}.png"
W, H = 2048, 1024

# Numele in romana (fara diacritice: fontul interfetei nu le are) pentru tarile cele mai cunoscute.
RO = {
    "ROU": "Romania", "MDA": "Republica Moldova", "HUN": "Ungaria", "BGR": "Bulgaria", "SRB": "Serbia", "UKR": "Ucraina",
    "DEU": "Germania", "FRA": "Franta", "ITA": "Italia", "ESP": "Spania", "PRT": "Portugalia", "GBR": "Regatul Unit",
    "IRL": "Irlanda", "NLD": "Tarile de Jos", "BEL": "Belgia", "CHE": "Elvetia", "AUT": "Austria", "POL": "Polonia",
    "CZE": "Cehia", "SVK": "Slovacia", "SVN": "Slovenia", "HRV": "Croatia", "BIH": "Bosnia si Hertegovina",
    "MNE": "Muntenegru", "ALB": "Albania", "MKD": "Macedonia de Nord", "GRC": "Grecia", "TUR": "Turcia",
    "CYP": "Cipru", "NOR": "Norvegia", "SWE": "Suedia", "FIN": "Finlanda", "DNK": "Danemarca", "ISL": "Islanda",
    "EST": "Estonia", "LVA": "Letonia", "LTU": "Lituania", "BLR": "Belarus", "RUS": "Rusia", "GEO": "Georgia",
    "ARM": "Armenia", "AZE": "Azerbaidjan", "KAZ": "Kazahstan", "CHN": "China", "JPN": "Japonia",
    "KOR": "Coreea de Sud", "PRK": "Coreea de Nord", "MNG": "Mongolia", "IND": "India", "PAK": "Pakistan",
    "AFG": "Afganistan", "IRN": "Iran", "IRQ": "Irak", "SYR": "Siria", "JOR": "Iordania", "ISR": "Israel",
    "SAU": "Arabia Saudita", "YEM": "Yemen", "OMN": "Oman", "ARE": "Emiratele Arabe Unite", "EGY": "Egipt",
    "LBY": "Libia", "TUN": "Tunisia", "DZA": "Algeria", "MAR": "Maroc", "SDN": "Sudan", "SSD": "Sudanul de Sud",
    "ETH": "Etiopia", "SOM": "Somalia", "KEN": "Kenya", "TZA": "Tanzania", "ZAF": "Africa de Sud",
    "NGA": "Nigeria", "GHA": "Ghana", "CIV": "Coasta de Fildes", "SEN": "Senegal", "MLI": "Mali", "NER": "Niger",
    "TCD": "Ciad", "CMR": "Camerun", "COD": "R. D. Congo", "COG": "Congo", "AGO": "Angola", "ZMB": "Zambia",
    "ZWE": "Zimbabwe", "MOZ": "Mozambic", "MDG": "Madagascar", "NAM": "Namibia", "BWA": "Botswana",
    "USA": "Statele Unite ale Americii", "CAN": "Canada", "MEX": "Mexic", "CUB": "Cuba", "GTM": "Guatemala",
    "BRA": "Brazilia", "ARG": "Argentina", "CHL": "Chile", "PER": "Peru", "COL": "Columbia", "VEN": "Venezuela",
    "ECU": "Ecuador", "BOL": "Bolivia", "PRY": "Paraguay", "URY": "Uruguay", "AUS": "Australia",
    "NZL": "Noua Zeelanda", "IDN": "Indonezia", "PHL": "Filipine", "VNM": "Vietnam", "THA": "Thailanda",
    "MYS": "Malaezia", "MMR": "Myanmar", "BGD": "Bangladesh", "NPL": "Nepal", "LKA": "Sri Lanka",
    "GRL": "Groenlanda", "ATA": "Antarctica", "PNG": "Papua Noua Guinee", "UZB": "Uzbekistan",
    "TKM": "Turkmenistan", "KGZ": "Kargazstan", "TJK": "Tadjikistan", "LBN": "Liban", "KWT": "Kuweit",
    "QAT": "Qatar", "CAF": "Republica Centrafricana", "MRT": "Mauritania", "LUX": "Luxemburg",
}
CAPITALS_RO = {
    "Bucharest": "Bucuresti", "Chisinau": "Chisinau", "Vienna": "Viena", "Warsaw": "Varsovia", "Moscow": "Moscova",
    "Athens": "Atena", "Rome": "Roma", "London": "Londra", "Lisbon": "Lisabona", "Brussels": "Bruxelles",
    "Prague": "Praga", "Belgrade": "Belgrad", "Kyiv": "Kiev", "Copenhagen": "Copenhaga", "Stockholm": "Stockholm",
    "Vilnius": "Vilnius", "Beijing": "Beijing", "Tokyo": "Tokyo", "Washington, D.C.": "Washington",
    "Mexico City": "Ciudad de Mexico", "Cairo": "Cairo", "Algiers": "Alger", "Tunis": "Tunis", "Damascus": "Damasc",
    "Tehran": "Teheran", "Baghdad": "Bagdad", "Riyadh": "Riad", "New Delhi": "New Delhi", "Seoul": "Seul",
    "Hanoi": "Hanoi", "Bangkok": "Bangkok", "Canberra": "Canberra", "Wellington": "Wellington",
    "Brasilia": "Brasilia", "Buenos Aires": "Buenos Aires", "Lima": "Lima", "Ottawa": "Ottawa", "Havana": "Havana",
    "Kinshasa": "Kinshasa", "Nairobi": "Nairobi", "Pretoria": "Pretoria", "Addis Ababa": "Addis Abeba",
    "Tbilisi": "Tbilisi", "Yerevan": "Erevan", "Baku": "Baku", "Ankara": "Ankara", "Nicosia": "Nicosia",
    "Valletta": "Valletta", "Bern": "Berna", "Berlin": "Berlin", "Paris": "Paris", "Madrid": "Madrid",
    "Budapest": "Budapesta", "Sofia": "Sofia", "Zagreb": "Zagreb", "Ljubljana": "Ljubljana", "Sarajevo": "Sarajevo",
    "Podgorica": "Podgorica", "Tirana": "Tirana", "Skopje": "Skopje", "Bratislava": "Bratislava", "Oslo": "Oslo",
    "Helsinki": "Helsinki", "Tallinn": "Tallinn", "Riga": "Riga", "Minsk": "Minsk", "Dublin": "Dublin",
    "Amsterdam": "Amsterdam", "Reykjavík": "Reykjavik", "Vatican City": "Vatican",
}
CONTINENTS = {"Africa": "Africa", "Antarctica": "Antarctica", "Asia": "Asia", "Europe": "Europa",
              "North America": "America de Nord", "Oceania": "Oceania", "South America": "America de Sud",
              "Seven seas (open ocean)": "Ocean"}


def fetch(url: str, name: str) -> bytes:
    CACHE.mkdir(parents=True, exist_ok=True)
    path = CACHE / name
    if not path.exists():
        print("descarc", url)
        with urllib.request.urlopen(url, timeout=60) as r:
            path.write_bytes(r.read())
    return path.read_bytes()


def geojson(name: str) -> dict:
    return json.loads(fetch(NE + name + ".geojson", name + ".geojson"))


def ascii_name(s: str) -> str:
    for a, b in (("ø", "o"), ("Ø", "O"), ("æ", "ae"), ("ß", "ss"), ("đ", "d"), ("ł", "l"), ("ı", "i")):
        s = s.replace(a, b)
    return unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode("ascii")


def to_px(lon: float, lat: float, w=W, h=H):
    return ((lon + 180.0) / 360.0 * w, (90.0 - lat) / 180.0 * h)


def rings(geom):
    polys = geom["coordinates"] if geom["type"] == "MultiPolygon" else [geom["coordinates"]]
    for poly in polys:
        yield poly[0], poly[1:]  # conturul exterior, gaurile


# ---------------------------------------------------------------------------------------------
# Relieful: dalele terrarium (Mercator) -> grila echirectangulara, in metri (negativ = adancimea marii)

def elevation() -> np.ndarray:
    mosaic = np.zeros((8 * 256, 8 * 256), dtype=np.float32)
    for x in range(8):
        for y in range(8):
            png = fetch(TERRARIUM.format(x=x, y=y), f"t3_{x}_{y}.png")
            a = np.asarray(Image.open(io.BytesIO(png)).convert("RGB"), dtype=np.float32)
            mosaic[y * 256:(y + 1) * 256, x * 256:(x + 1) * 256] = a[..., 0] * 256 + a[..., 1] + a[..., 2] / 256 - 32768
    lon = (np.arange(W) + 0.5) / W * 360.0 - 180.0
    lat = 90.0 - (np.arange(H) + 0.5) / H * 180.0
    lat_c = np.radians(np.clip(lat, -85.0, 85.0))
    my = (1.0 - np.log(np.tan(lat_c) + 1.0 / np.cos(lat_c)) / math.pi) / 2.0 * mosaic.shape[0]
    mx = (lon + 180.0) / 360.0 * mosaic.shape[1]
    X, Y = np.meshgrid(mx - 0.5, my - 0.5)
    x0, y0 = np.floor(X).astype(int), np.floor(Y).astype(int)
    fx, fy = X - x0, Y - y0
    n = mosaic.shape[0]

    def at(xx, yy):
        return mosaic[np.clip(yy, 0, n - 1), np.mod(xx, n)]
    e = (at(x0, y0) * (1 - fx) * (1 - fy) + at(x0 + 1, y0) * fx * (1 - fy) + at(x0, y0 + 1) * (1 - fx) * fy + at(x0 + 1, y0 + 1) * fx * fy)
    e[lat > 84.0, :] = -4000.0  # dincolo de Mercator: Oceanul Arctic
    e[lat < -84.0, :] = 2800.0  # platoul Antarcticii
    return e.astype(np.float32)


# ---------------------------------------------------------------------------------------------

def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    countries = geojson("ne_110m_admin_0_countries")["features"]
    places = geojson("ne_110m_populated_places")["features"]
    places50 = geojson("ne_50m_populated_places")["features"]
    lakes = geojson("ne_110m_lakes")["features"]
    rivers = geojson("ne_110m_rivers_lake_centerlines")["features"]
    elev = elevation()
    lat = 90.0 - (np.arange(H) + 0.5) / H * 180.0
    LAT = np.repeat(lat[:, None], W, axis=1)

    # textura de id-uri: tara i (1..177) are valoarea i; 0 = apa
    ids = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(ids)
    info = []
    for i, f in enumerate(countries, start=1):
        for outer, holes in rings(f["geometry"]):
            d.polygon([to_px(*p) for p in outer], fill=i)
            for h in holes:
                d.polygon([to_px(*p) for p in h], fill=0)
        info.append(f["properties"])
    for f in lakes:
        for outer, _ in rings(f["geometry"]):
            d.polygon([to_px(*p) for p in outer], fill=0)
    ids.save(OUT / "tari.png")
    idarr = np.asarray(ids)
    land = (idarr > 0) | (LAT < -84.0)  # poligonul Antarcticii se opreste la -85
    water = ~land

    # harta fizica: oceanul dupa adancime, uscatul colorat hipsometric, umbrit dupa relief
    depth = np.clip(-elev, 0, 6000) / 6000.0
    shallow, deep = np.array([70, 140, 190], np.float32), np.array([10, 36, 92], np.float32)
    ocean = shallow + (deep - shallow) * np.sqrt(depth)[..., None]
    stops = [(0, (92, 138, 70)), (250, (128, 156, 86)), (700, (170, 162, 108)), (1400, (158, 128, 88)),
             (2500, (136, 108, 88)), (4000, (205, 200, 198)), (6000, (250, 250, 250))]
    e = np.clip(elev, 0, 6000)
    col = np.zeros((H, W, 3), np.float32)
    for (h0, c0), (h1, c1) in zip(stops[:-1], stops[1:]):
        m = (e >= h0) & (e <= h1)
        t = ((e - h0) / (h1 - h0))[..., None]
        col[m] = (np.array(c0) + (np.array(c1) - np.array(c0)) * t)[m]
    tundra = np.clip((np.abs(LAT) - 55.0) / 12.0, 0, 1)[..., None]
    col = col * (1 - tundra * 0.6) + np.array([150, 150, 128], np.float32) * tundra * 0.6
    grl = next(i for i, p in enumerate(info, start=1) if p["ADM0_A3"] == "GRL")
    ice = (LAT < -60) | (idarr == grl)
    col[ice] = np.array([236, 240, 246], np.float32)
    # umbrirea reliefului (lumina din nord-vest)
    gy, gx = np.gradient(np.where(land, elev, 0.0))
    px_m = 2 * math.pi * 6371000.0 / W
    shade = np.clip(1.0 + (-gx + gy) / (px_m * np.maximum(np.cos(np.radians(LAT)), 0.05)) * 18.0, 0.6, 1.3)[..., None]
    col = col * shade
    rgb = np.where(land[..., None], col, ocean)
    img = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(img, "RGBA")
    for f in rivers:
        g = f["geometry"]
        for line in (g["coordinates"] if g["type"] == "MultiLineString" else [g["coordinates"]]):
            d.line([to_px(*p) for p in line], fill=(60, 120, 180, 200), width=1)
    for f in countries:  # granitele
        for outer, _ in rings(f["geometry"]):
            d.line([to_px(*p) for p in outer] + [to_px(*outer[0])], fill=(255, 250, 230, 110), width=1)
    img.save(OUT / "pamant.jpg", quality=90)

    # normal map: panta reliefului (exagerata), in spatiul tangent (x = est, y = nord, z = sus); alfa = apa
    k = 25.0
    dx = gx / (px_m * np.maximum(np.cos(np.radians(LAT)), 0.05)) * k
    dy = -gy / px_m * k
    nrm = np.stack([-dx, -dy, np.ones_like(dx)], axis=-1)
    nrm /= np.linalg.norm(nrm, axis=-1, keepdims=True)
    rgba = np.concatenate([(nrm * 0.5 + 0.5) * 255, water[..., None] * 255.0], axis=-1)
    Image.fromarray(rgba.astype(np.uint8), "RGBA").save(OUT / "normale.png", optimize=True)

    # inaltimile uscatului pentru deplasarea varfurilor (512 x 256, 16 biti, metri)
    small = np.asarray(Image.fromarray(np.clip(np.where(land, elev, 0.0), 0, 9000).astype(np.float32)).resize((512, 256), Image.BILINEAR))
    Image.fromarray(small.astype(np.uint16)).save(OUT / "inaltimi.png")

    # luminile oraselor (noaptea): puncte dupa populatie, estompate
    night = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(night)
    for f in places50:
        p = f["properties"]
        pop = max(p.get("POP_MAX") or 0, 1000)
        x, y = to_px(p["LONGITUDE"], p["LATITUDE"])
        r = 0.35 + (math.log10(pop) - 3.0) * 0.45
        a = int(min(255, 45 + (math.log10(pop) - 3) * 45))
        d.ellipse([x - r, y - r, x + r, y + r], fill=(a, int(a * 0.8), int(a * 0.45)))
    night = Image.blend(night.filter(ImageFilter.GaussianBlur(1.6)), night.filter(ImageFilter.GaussianBlur(0.5)), 0.5)
    night.save(OUT / "noapte.jpg", quality=88)

    # norii: zgomot fractal (periodic pe longitudine), mai multi la ecuator si la latitudini medii
    rng = np.random.default_rng(18)
    cl = np.zeros((512, 1024), np.float32)
    for o, amp in ((8, 0.5), (16, 0.6), (32, 0.45), (64, 0.3), (128, 0.18), (256, 0.1)):
        a = rng.random((o, o * 2)).astype(np.float32)
        big = Image.fromarray(np.tile(a, (1, 3))).resize((1024 * 3, 512), Image.BICUBIC)
        cl += np.asarray(big)[:, 1024:2048] * amp
    cl /= 2.13
    lat2 = 90.0 - (np.arange(512) + 0.5) / 512 * 180.0
    band = 0.55 * np.exp(-(lat2 / 9.0) ** 2) + 0.45 * np.exp(-((np.abs(lat2) - 55.0) / 12.0) ** 2) - 0.25 * np.exp(-((np.abs(lat2) - 25.0) / 8.0) ** 2)
    alpha = np.clip((cl + band[:, None] * 0.35 - 0.5) * 4.0, 0, 1) ** 1.3
    Image.fromarray(np.dstack([np.full_like(alpha, 255), np.full_like(alpha, 255), np.full_like(alpha, 255), alpha * 235]).astype(np.uint8), "RGBA").save(OUT / "nori.png", optimize=True)

    # tarile si capitalele (fisiere text, cu tab intre campuri)
    a3_to_id = {p["ADM0_A3"]: i for i, p in enumerate(info, start=1)}
    capitals = [f["properties"] for f in places if f["properties"]["FEATURECLA"] == "Admin-0 capital"]
    capitals.sort(key=lambda p: -(p.get("POP_MAX") or 0))
    cap_of = {}
    for p in capitals:
        cid = a3_to_id.get(p["ADM0_A3"], 0)
        if cid and cid not in cap_of:
            cap_of[cid] = ascii_name(CAPITALS_RO.get(p["NAME"], p["NAME"]))
    with open(OUT / "tari.txt", "w", encoding="ascii") as out:
        out.write("# id\tnume\tcontinent\tpopulatie\tPIB (milioane USD)\tISO\tcapitala\tlongitudine\tlatitudine (punctul etichetei)\n")
        for i, p in enumerate(info, start=1):
            name = ascii_name(RO.get(p["ADM0_A3"], p["NAME"]))
            out.write(f"{i}\t{name}\t{CONTINENTS.get(p['CONTINENT'], p['CONTINENT'])}\t{p['POP_EST']:.0f}\t{p['GDP_MD']:.0f}\t{p['ADM0_A3']}\t{cap_of.get(i, '-')}\t{p['LABEL_X']:.3f}\t{p['LABEL_Y']:.3f}\n")

    # etichetele capitalelor: un atlas de 1024 x 2048, celule de 256 x 32 (4 pe rand)
    font = ImageFont.load_default(size=22)
    atlas = Image.new("RGBA", (1024, 2048), (0, 0, 0, 0))
    d = ImageDraw.Draw(atlas)
    with open(OUT / "capitale.txt", "w", encoding="ascii") as out:
        out.write("# nume\tlatitudine\tlongitudine\tid tara\tpopulatie\tcelula din etichete.png\tlatimea textului (px din 256)\n")
        for k, p in enumerate(capitals[:256]):
            name = ascii_name(CAPITALS_RO.get(p["NAME"], p["NAME"]))
            cx, cy = (k % 4) * 256, (k // 4) * 32
            d.text((cx + 4, cy + 3), name, font=font, fill=(255, 255, 255, 255), stroke_width=2, stroke_fill=(0, 0, 0, 255))
            width = min(256, int(d.textlength(name, font=font)) + 8)
            out.write(f"{name}\t{p['LATITUDE']:.4f}\t{p['LONGITUDE']:.4f}\t{a3_to_id.get(p['ADM0_A3'], 0)}\t{p.get('POP_MAX') or 0}\t{k}\t{width}\n")
    atlas.save(OUT / "etichete.png", optimize=True)

    # avionul (botul spre -Z, aripile pe X), ~1 unitate lungime
    m = Model()
    m.cylinder((0, 0, 0), 0.08, 1.0, axis="z", segments=10, region=(0.0, 0.5, 0.5, 1.0))
    m.cone((0, 0, -0.6), 0.08, 0.2, axis="z", segments=10, rot=(180, 0, 0), region=(0.0, 0.5, 0.5, 1.0))
    m.box((0, 0, 0.05), (1.0, 0.02, 0.22), region=(0.5, 0.5, 1.0, 1.0))
    m.box((0, 0, 0.45), (0.36, 0.02, 0.1), region=(0.5, 0.5, 1.0, 1.0))
    m.box((0, 0.09, 0.45), (0.02, 0.18, 0.12), region=(0.5, 0.5, 1.0, 1.0))
    m.save(OUT / "avion.obj", "avion")
    print("tari:", len(info), "capitale:", len(capitals))


if __name__ == "__main__":
    main()
