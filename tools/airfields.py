#!/usr/bin/env python3
"""Build the offline runway list from a pinned public-domain OurAirports snapshot."""
import argparse
import collections
import csv
from hashlib import sha256
from math import atan2, cos, degrees, dist, hypot, isfinite, radians, sin, sqrt
from pathlib import Path
from urllib.request import urlopen

REVISION = "f197478cd89b8b81005f61ebaf4dd42b5d9a8a49"
BASE = f"https://raw.githubusercontent.com/davidmegginson/ourairports-data/{REVISION}/"
FILES = {
    "airports.csv": "07d1a9e45e4fc9c27e86aff807b5f24df23024286cd45e77d991995e2d46f45f",
    "runways.csv": "7102703b7dc1303b502dff7e58f39aeede00962a757adf4bb65bd57bad6ebbcf",
}
OUTPUT = Path(__file__).resolve().parents[1] / "app/src/main/assets/airfields.tsv"
TYPES = ("large_airport", "medium_airport", "small_airport")
FT = 0.3048
A = 6378137.0
F = 1 / 298.257223563
E2 = F * (2 - F)


def records(cache, name):
    path = cache / name
    if not path.exists():
        with urlopen(BASE + name, timeout=90) as response:
            raw = response.read()
        if sha256(raw).hexdigest() != FILES[name]:
            raise ValueError(f"Invalid source file {name}")
        path.write_bytes(raw)
    if sha256(path.read_bytes()).hexdigest() != FILES[name]:
        raise ValueError(f"Wrong snapshot in {path}. Use a clean cache.")
    with path.open(encoding="utf-8-sig", newline="") as src:
        yield from csv.DictReader(src)


def ecef(lat, lon):
    """WGS84 Cartesian position at ellipsoid height zero."""
    if not (-90 <= lat <= 90 and -180 <= lon <= 180):
        raise ValueError("Invalid geographic coordinate")
    phi, lam = radians(lat), radians(lon)
    n = A / sqrt(1 - E2 * sin(phi)**2)
    return n*cos(phi)*cos(lam), n*cos(phi)*sin(lam), n*(1-E2)*sin(phi)


def geometry(lo, hi):
    """Chord midpoint projected to the ellipsoid, with true azimuth in its ENU frame."""
    x, y, z = ((a+b)/2 for a, b in zip(lo, hi))
    p = hypot(x, y)
    lam = atan2(y, x)
    phi = atan2(z, p*(1-E2))
    for _ in range(3):
        n = A / sqrt(1 - E2*sin(phi)**2)
        phi = atan2(z + E2*n*sin(phi), p)
    dx, dy, dz = (b-a for a, b in zip(lo, hi))
    east = dy*cos(lam) - dx*sin(lam)
    north = dz*cos(phi) - (dx*cos(lam) + dy*sin(lam))*sin(phi)
    return degrees(phi), degrees(lam), round(degrees(atan2(east, north)), 3) % 360


def clean(text):
    return " ".join(text.split())


def build(cache):
    airports = {a["id"]: a for a in records(cache, "airports.csv") if a["type"] in TYPES}
    stats = collections.Counter()
    axes = {}
    for r in records(cache, "runways.csv"):
        a = airports.get(r["airport_ref"])
        if a is None or r["closed"] != "0" or a["ident"] != r["airport_ident"]:
            stats["closed or outside selected types"] += 1
            continue
        surface = clean(r["surface"]).upper()
        ends = [clean(r[k+"_ident"]) for k in ("le", "he")]
        if surface in ("WATER", "WTR") or any(e.endswith("W") for e in ends):
            stats["water"] += 1
            continue
        try:
            low, high = (ecef(float(r[k+"_latitude_deg"]), float(r[k+"_longitude_deg"]))
                         for k in ("le", "he"))
            length, width = float(r["length_ft"])*FT, float(r["width_ft"])*FT
        except ValueError:
            stats["missing or invalid measurements"] += 1
            continue
        if not (45 <= length <= 6000 and 2 <= width <= min(200, length) and all(ends)):
            stats["outlier dimensions or no identifier"] += 1
            continue
        # OurAirports gives full physical length, not usable landing distance.
        if abs(dist(low, high) - length) > max(15, length*.1):
            stats["inconsistent length"] += 1
            continue
        lat, lon, heading = geometry(low, high)
        airport = ecef(float(a["latitude_deg"]), float(a["longitude_deg"]))
        if dist(airport, ecef(lat, lon)) > max(4000, 1.5*length):
            stats["outside airport vicinity"] += 1
            continue
        elevation = ""
        if a["elevation_ft"]:
            value = float(a["elevation_ft"]) * FT
            if isfinite(value):
                elevation = f"{value:.1f}"
        line = (clean(a["name"]), clean(a["ident"]), f"{lat:.7f}", f"{lon:.7f}",
                f"{heading:.3f}", f"{length:.2f}", f"{width:.2f}", "/".join(ends),
                clean(a["iso_country"]), clean(a["iata_code"]), surface,
                r["lighted"], elevation)
        if not all(line[:9]) or r["lighted"] not in ("0", "1"):
            raise ValueError(f"Invalid record {r['id']}")
        # Shared or copied endpoint coordinates must not create duplicate runways.
        axis = tuple(sorted((low, high)))
        if axis in axes:
            stats["duplicate endpoint pair"] += 1
        score = abs(dist(low, high) - length), int(r["id"])
        if axis not in axes or score < axes[axis][0]:
            row = (TYPES.index(a["type"]), a["ident"], -length, int(r["id"]), line)
            axes[axis] = score, row
    lines = [row[-1] for row in sorted(row for _, row in axes.values())]
    print(dict(stats))
    print(len(lines), "runways,", len({r[1] for r in lines}), "airports,",
          len({r[8] for r in lines}), "country/territory codes")
    return "".join("\t".join(row) + "\n" for row in lines).encode("utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path, help="Directory for the two original CSVs")
    parser.add_argument("--check", action="store_true", help="Compare without writing")
    args = parser.parse_args()
    args.cache.mkdir(exist_ok=True, parents=True)
    result = build(args.cache)
    print(len(result), "bytes, SHA-256", sha256(result).hexdigest())
    if args.check:
        if result != OUTPUT.read_bytes():
            raise SystemExit("Packaged data differs")
    else:
        OUTPUT.write_bytes(result)
