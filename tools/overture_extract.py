#!/usr/bin/env python3
"""Extrage cladirile, strazile sau caile ferate dintr-o zona mica din Overture Maps (date OpenStreetMap) ca GeoJSON.

Overture Maps (https://overturemaps.org) publica gratuit, pe AWS, cladirile si strazile lumii in fisiere
GeoParquet; cele mai multe provin din OpenStreetMap (licenta ODbL: in aplicatie si in README treceti
"(c) OpenStreetMap contributors, via Overture Maps"). Scriptul nu descarca fisierele intregi (sute de MB):
citeste doar metadatele (bbox-ul fiecarui grup de randuri) si grupurile care ating zona ceruta.

Utilizare (pip install pyarrow fsspec aiohttp requests shapely):
  python tools/overture_extract.py cladiri 25.581 45.637 25.597 45.648 brasov_cladiri.geojson
  python tools/overture_extract.py strazi  25.581 45.637 25.597 45.648 brasov_strazi.geojson
  python tools/overture_extract.py cale_ferata 25.50 45.33 25.62 45.52 prahova_cf.geojson

Argumentele zonei: lon_min lat_min lon_max lat_max. Prima rulare cauta fisierul potrivit printre
cele ~500 ale release-ului (cateva minute); --fisier il da direct (scriptul il afiseaza).
"""

from __future__ import annotations

import argparse
import concurrent.futures as cf
import json
import re

import fsspec
import pyarrow.compute as pc
import pyarrow.parquet as pq
import requests
import shapely.wkb

BUCKET = "https://overturemaps-us-west-2.s3.us-west-2.amazonaws.com/"
RELEASE = "release/2026-11-18.0/"
THEMES = {"cladiri": "theme=buildings/type=building/", "strazi": "theme=transportation/type=segment/",
          "cale_ferata": "theme=transportation/type=segment/"}
COLUMNS = {"cladiri": ["names", "height", "num_floors", "class", "roof_shape", "bbox", "geometry", "sources"],
           "strazi": ["names", "class", "subtype", "bbox", "geometry", "sources"],
           "cale_ferata": ["names", "class", "subtype", "bbox", "geometry", "sources"]}


def list_files(prefix: str) -> list[str]:
    keys, token = [], None
    while True:
        url = BUCKET + "?list-type=2&prefix=" + prefix + (("&continuation-token=" + requests.utils.quote(token)) if token else "")
        text = requests.get(url, timeout=60).text
        keys += re.findall(r"<Key>([^<]*)</Key>", text)
        m = re.search(r"<NextContinuationToken>([^<]*)<", text)
        if not m:
            return keys
        token = m.group(1)


def row_groups(fs, key: str, box: tuple[float, float, float, float]) -> list[int]:
    md = pq.ParquetFile(fs.open(BUCKET + key, block_size=1 << 16)).metadata
    ix = {md.schema.column(i).path: i for i in range(md.num_columns)}
    x0, y0, x1, y1 = box
    hits = []
    for r in range(md.num_row_groups):
        rg = md.row_group(r)
        s = lambda n: rg.column(ix[n]).statistics  # noqa: E731
        if s("bbox.xmax").max >= x0 and s("bbox.xmin").min <= x1 and s("bbox.ymax").max >= y0 and s("bbox.ymin").min <= y1:
            hits.append(r)
    return hits


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("tip", choices=THEMES)
    p.add_argument("box", type=float, nargs=4, metavar=("LON_MIN", "LAT_MIN", "LON_MAX", "LAT_MAX"))
    p.add_argument("out")
    p.add_argument("--fisier", nargs="*", help="fisierele parquet (daca le stiti deja)")
    a = p.parse_args()
    box = tuple(a.box)
    fs = fsspec.filesystem("https")
    files = a.fisier or list_files(RELEASE + THEMES[a.tip])
    with cf.ThreadPoolExecutor(16) as ex:
        found = [(k, h) for k, h in zip(files, ex.map(lambda k: row_groups(fs, k, box), files)) if h]
    feats = []
    for key, groups in found:
        print("fisier:", key, "grupuri:", groups)
        f = pq.ParquetFile(fs.open(BUCKET + key, block_size=1 << 20))
        t = f.read_row_groups(groups, columns=[c for c in COLUMNS[a.tip] if c in f.schema_arrow.names])
        bb = t.column("bbox")
        x0, y0, x1, y1 = box
        if a.tip != "cladiri":
            t = t.filter(pc.equal(t.column("subtype"), "rail" if a.tip == "cale_ferata" else "road"))
            bb = t.column("bbox")
        if a.tip == "cale_ferata":  # segmentele lungi pot iesi din zona: le pastram pe cele care o ating
            inside = pc.and_(pc.and_(pc.less_equal(pc.struct_field(bb, "xmin"), x1), pc.greater_equal(pc.struct_field(bb, "xmax"), x0)),
                             pc.and_(pc.less_equal(pc.struct_field(bb, "ymin"), y1), pc.greater_equal(pc.struct_field(bb, "ymax"), y0)))
        else:
            inside = pc.and_(pc.and_(pc.greater_equal(pc.struct_field(bb, "xmin"), x0), pc.less_equal(pc.struct_field(bb, "xmax"), x1)),
                             pc.and_(pc.greater_equal(pc.struct_field(bb, "ymin"), y0), pc.less_equal(pc.struct_field(bb, "ymax"), y1)))
        for row in t.filter(inside).to_pylist():
            names = row.get("names") or {}
            props = {"name": names.get("primary"), "class": row.get("class"), "source": (row.get("sources") or [{}])[0].get("dataset")}
            if a.tip == "cladiri":
                props.update(height=row.get("height"), levels=row.get("num_floors"), roof=row.get("roof_shape"))
            feats.append({"type": "Feature", "geometry": shapely.wkb.loads(row["geometry"]).__geo_interface__, "properties": props})
    with open(a.out, "w", encoding="utf-8") as out:
        json.dump({"type": "FeatureCollection", "features": feats}, out, ensure_ascii=False)
    print(f"{a.out}: {len(feats)} obiecte")


if __name__ == "__main__":
    main()
