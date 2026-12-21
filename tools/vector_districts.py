#!/usr/bin/env python3
"""Build local MSC1 districts from NYC Open Data and DataSF Socrata layers."""

import argparse
import itertools
import json
import math
import struct
import urllib.parse
import urllib.request
import zlib
from datetime import date
from pathlib import Path

import mapbox_earcut
import numpy as np
from pyproj import Transformer
from shapely import box, make_valid, transform, unary_union
from shapely.geometry import Point, shape
from shapely.geometry.polygon import orient

ROOT = Path(__file__).resolve().parents[1]
DISTRICTS = [
    ("Flatiron · Nueva York", 40.7422, -73.9881, "ny"),
    ("Financial District · San Francisco", 37.7944, -122.4022, "sf"),
    ("Washington Square · Nueva York", 40.7316, -73.9973, "ny"),
]
SOURCES = {
    "ny": (
        "data.cityofnewyork.us",
        [
            ("5zhs-2jue", "the_geom"),
            ("inkn-q76z", "the_geom"),
            ("enfh-gkve", "multipolygon"),
            ("uvpi-gqnh", ""),
        ],
    ),
    "sf": (
        "data.sfgov.org",
        [
            ("ynuv-fyni", "shape"),
            ("3psu-pn9h", "line"),
            ("gtr9-ntp6", "shape"),
            ("tkzw-k3nq", ""),
        ],
    ),
}


def download(cache, slot, layer):
    _, lat, lon, city = DISTRICTS[slot]
    host, sources = SOURCES[city]
    code, column = sources[layer]
    target = cache / f"{slot}_{code}.json"
    if not target.exists():
        l, r, b, t = lon - 0.007, lon + 0.007, lat - 0.005, lat + 0.005
        if column:
            where = f"intersects({column}, 'POLYGON (({l} {b}, {r} {b}, {r} {t}, {l} {t}, {l} {b}))')"
        else:
            where = f"latitude between {b} and {t} and longitude between {l} and {r}"
        q = urllib.parse.urlencode({"$where": where, "$limit": 5000})
        ext = "geojson" if column else "json"
        url = f"https://{host}/resource/{code}.{ext}?{q}"
        with urllib.request.urlopen(url, timeout=45) as resp:
            raw = json.loads(resp.read())
            data = (
                raw["features"]
                if column
                else [{"properties": x, "geometry": None} for x in raw]
            )
            if not 0 < len(data) < 5000:
                raise ValueError(f"Missing or truncated data for {code}")
            target.write_text(
                json.dumps({"retrieved": date.today().isoformat(), "features": data})
            )
    return json.loads(target.read_text())


def parts(g, kind):
    if g.is_empty:
        return
    if g.geom_type == kind:
        yield g
    elif hasattr(g, "geoms"):
        for part in g.geoms:
            yield from parts(part, kind)


class Mesh:
    def __init__(self):
        self.vertices = bytearray()
        self.indices = bytearray()

    def draw(self, vertices, indices, material, tint):
        start = len(self.vertices) // 20
        for x, y, z in vertices:
            self.vertices.extend(
                struct.pack("<fffII", x, y, z, material << 24 | tint, 0)
            )
        self.indices.extend(
            struct.pack(f"<{len(indices)}I", *(start + int(i) for i in indices))
        )

    def polygon(self, poly, height, material, tint):
        rings = [np.array(r.coords)[:-1] for r in [poly.exterior, *poly.interiors]]
        points = np.concatenate(rings)
        ends = np.cumsum([len(r) for r in rings]).astype(np.uint32)
        # Triangulate at GPU precision to avoid slivers with inverted normals.
        idx = mapbox_earcut.triangulate_float32(points.astype(np.float32), ends)
        self.draw([(x, height, -y) for x, y in points], idx, material, tint)

    def building(self, p, h, mat, color, roof):
        p = orient(p, sign=1)
        self.polygon(p, h, 4, roof)
        for ring in [p.exterior, *p.interiors]:
            coords = list(ring.coords)
            for (x, y), (u, v) in itertools.pairwise(coords):
                self.draw(
                    [(x, 0, -y), (u, 0, -v), (u, h, -v), (x, h, -y)],
                    [0, 1, 2, 0, 2, 3],
                    mat,
                    color,
                )

    def tree(self, x, y, dbh, seed):
        radius = max(0.93, min(3.25, 1 + dbh * 0.092))
        for mat, tint, h, r, h2, r2 in [
            (15, 0x604A37, 0, 0.15, 3.27, 0.11),
            (
                9,
                [0x537543, 0x769449, 0x547746, 0x658240][seed % 4],
                2,
                0.44 * radius,
                2 + radius,
                radius,
            ),
            (
                9,
                [0x658A50, 0x879F58, 0x678852, 0x748E4F][seed % 4],
                2 + radius,
                radius,
                2 + radius * 2.53,
                0.14,
            ),
        ]:
            verts = [
                (
                    x + rad * math.cos(j * math.pi / 3),
                    level,
                    -y + rad * math.sin(j * math.pi / 3),
                )
                for rad, level in [(r, h), (r2, h2)]
                for j in range(6)
            ]
            ix = []
            for j in range(6):
                k = (j + 1) % 6
                ix.extend([j, j + 6, k, k, j + 6, k + 6])
            if mat == 9 and r2 < r:
                ix.extend([6, 8, 7, 6, 9, 8, 6, 10, 9, 6, 11, 10])
            self.draw(verts, ix, mat, tint)

    def save(self, path):
        nv = len(self.vertices) // 20
        ni = len(self.indices) // 4
        path.write_bytes(
            struct.pack("<4sII", b"MSC1", nv, ni) + self.vertices + self.indices
        )
        print(
            path.name,
            nv,
            "vertices",
            ni // 3,
            "triangles",
            path.stat().st_size,
            "bytes",
        )


def build(slot, data, out):
    title, lat, lon, city = DISTRICTS[slot]
    crs = f"+proj=aeqd +lat_0={lat} +lon_0={lon} +datum=WGS84 +units=m"
    tr = Transformer.from_crs("EPSG:4326", crs, always_xy=True)
    bounds = box(-450, -450, 450, 450)
    mesh = Mesh()
    mesh.polygon(bounds, 0, 6, 0xB1ADA2)

    def features(which):
        for feat in data[which]["features"]:
            prop = feat["properties"]
            if which == 3:
                g = Point(
                    tr.transform(float(prop["longitude"]), float(prop["latitude"]))
                )
            else:
                g = transform(shape(feat["geometry"]), tr.transform, interleaved=False)
            if g.intersects(bounds):
                yield g, prop

    areas = roads = trees = buildings = fallback = 0
    for g, p in features(2):
        for part in parts(make_valid(g).intersection(bounds), "Polygon"):
            mesh.polygon(part.simplify(0.16), 0.015, 7, 0x709053)
            areas += 1
    roadsurface = []
    for g, p in features(1):
        if city == "ny":
            if p["rw_type"] not in ("1", "2", "3", "4", "5", "6", "8"):
                continue
            width = float(p["streetwidth"] or "0") * 0.3048 or 8.0
        else:
            if not p["active"] or p["layer"] not in ("STREETS", "PRIVATE"):
                continue
            width = {"3": 18.0, "4": 13.0, "5": 8.6}.get(p["classcode"], 5.4)
        roadsurface.append(g.buffer(min(27.0, width) * 0.5, quad_segs=3))
        roads += 1
        for path in parts(g.intersection(bounds), "LineString"):
            if width < 7.0:
                continue
            for m in range(7, int(path.length) - 8, 9):
                a, b = path.interpolate(m), path.interpolate(m + 3.0)
                dx, dy = b.x - a.x, b.y - a.y
                k = 0.09 / max(0.01, math.hypot(dx, dy))
                mesh.draw(
                    [
                        (a.x - dy * k, 0.086, -a.y - dx * k),
                        (a.x + dy * k, 0.086, -a.y + dx * k),
                        (b.x + dy * k, 0.086, -b.y + dx * k),
                        (b.x - dy * k, 0.086, -b.y - dx * k),
                    ],
                    [0, 1, 2, 0, 2, 3],
                    10,
                    0xEFE3B5,
                )
    for street in parts(unary_union(roadsurface).intersection(bounds), "Polygon"):
        mesh.polygon(street.simplify(0.065), 0.048, 5, 0x45474A)
    for g, p in features(0):
        if p.get("feature_code") in ("1003", "5100", "2110"):
            continue
        h = (
            float(p.get("height_roof") or 0) * 0.3048
            if city == "ny"
            else float(p.get("hgt_median_m") or 0)
        )
        seed = zlib.crc32(str(p.get("bin") or p.get("globalid")).encode())
        if not 1.0 < h < 600.0:
            h = 9.0
            fallback += 1
        material = 2 if h > 78.0 and seed % 3 else 1
        tint = (
            [0x6E8A98, 0x70909F, 0x89999A]
            if material == 2
            else [
                0xC3B6A6,
                0xB8846B,
                0xA38E83,
                0xE2DACA,
                0xAD9B88,
                0xC1A38D,
                0x9F6957,
                0xC1BDB2,
            ]
        )
        for part in parts(make_valid(g).intersection(bounds), "Polygon"):
            if part.area < 4.0:
                continue
            mesh.building(
                part.simplify(0.10),
                h,
                material,
                tint[seed % len(tint)],
                [0x848587, 0x727271, 0xAFABA1, 0xA5957F][seed // 53 % 4],
            )
            buildings += 1
    for g, p in features(3):
        if city == "ny" and p.get("status") != "Alive":
            continue
        if city == "sf" and p.get("planttype") not in ("Tree", None):
            continue
        dbh = float(p.get("tree_dbh") or p.get("mapdbh") or 6)
        mesh.tree(g.x, g.y, dbh, int(float(p.get("tree_id") or p.get("treeid"))))
        trees += 1
    print(
        title,
        buildings,
        "buildings,",
        fallback,
        "fallback heights,",
        roads,
        "road segments,",
        areas,
        "parks,",
        trees,
        "trees",
    )
    mesh.save(out / f"vector{slot + 1}.bin")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--cache", type=Path, default=ROOT / "build" / "vector")
    ap.add_argument("--out", type=Path, default=ROOT / "app/src/main/assets")
    args = ap.parse_args()
    for directory in (args.out, args.cache):
        directory.mkdir(exist_ok=True, parents=True)
    credits = [
        "SPACETIME · Cartografía urbana",
        "Reconstrucciones independientes de huellas, ejes, parques y arbolado.",
        "Proyección local en metros, recorte, extrusión de cubiertas, triangulación y materiales ilustrativos.",
        "NYC Open Data · NYC Administrative Code § 23-502(d). Sin respaldo ni garantía de la ciudad.",
        "DataSF · Open Data Commons PDDL 1.0 https://opendatacommons.org/licenses/pddl/1-0/",
    ]
    for slot, (name, lat, lon, city) in enumerate(DISTRICTS):
        host, sources = SOURCES[city]
        credits.append(f"\n{slot + 1}. {name} ({lat}, {lon})")
        data = [download(args.cache, slot, i) for i in range(4)]
        for j, (code, _) in enumerate(sources):
            credits.append(f"{data[j]['retrieved']}  https://{host}/d/{code}")
        build(slot, data, args.out)
    (args.out / "vector-credits.txt").write_text(
        "\n".join(credits) + "\n", encoding="utf-8"
    )


if __name__ == "__main__":
    main()
