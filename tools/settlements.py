#!/usr/bin/env python3
"""Build the offline town gazetteer with only the Python standard library."""
import argparse
import hashlib
import io
from pathlib import Path
import struct
import unicodedata
from urllib.request import urlopen
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
ASSET = ROOT / "app/src/main/assets/towns.bin"
URL = "https://naturalearth.s3.amazonaws.com/10m_cultural/"
DIGEST = {
    "populated_places": "cd149186f03d2603e0410da399b980a4357d0ac32d3a2305a49ed3dffcc41d7b",
    "admin_0_countries": "ce1ac7036499a0edd641fbc093cd209a98f96a49d2eca8480aaacad35138a7f6",
}


def records(layer, names, local):
    """Read selected fields from the pinned UTF-8 dBASE tables, without GIS dependencies."""
    base = f"ne_10m_{layer}"
    filename = base + ".zip"
    if local:
        data = (local / filename).read_bytes()
    else:
        with urlopen(URL + filename, timeout=90) as response:
            data = response.read()
    if hashlib.sha256(data).hexdigest() != DIGEST[layer]:
        raise ValueError(f"Unexpected Natural Earth revision for {filename}")
    with ZipFile(io.BytesIO(data)) as archive, archive.open(base + ".dbf") as table:
        header = table.read(32)
        count, offset, stride = struct.unpack_from("<IHH", header, 4)
        columns = {}
        start = 1  # byte zero of each record is its deletion flag
        for _ in range((offset - 33) // 32):
            field = table.read(32)
            end = start + field[16]
            columns[field[:11].rstrip(b"\x00").decode("ascii")] = slice(start, end)
            start = end
        if start != stride or table.read(1) != b"\r":
            raise ValueError(f"Bad schema for {layer}")
        wanted = [columns[key] for key in names]
        for _ in range(count):
            row = table.read(stride)
            if len(row) != stride or row[:1] != b" ":
                raise ValueError(f"Invalid record for {layer}")
            yield tuple(row[s].strip(b" \x00").decode("utf-8") for s in wanted)


def build(local):
    countries = dict(records("admin_0_countries", ["ADM0_A3", "NAME_ES"], local))
    # These codes from Populated Places have no exact Admin 0 key.
    countries.update(SSD="Sudán del Sur", SJM="Svalbard y Jan Mayen", TKL="Tokelau")
    fields = ["FEATURECLA", "LATITUDE", "LONGITUDE", "POP_MAX", "NAME_ES", "ADM0_A3"]
    towns = []
    for kind, lat, lon, pop, name, code in records("populated_places", fields, local):
        if int(pop) <= 0 or kind in {"Historic place", "Scientific station", "Meteorological Station"}:
            continue
        towns.append((lat, lon, int(pop), name, countries[code]))
    towns.sort(key=lambda row: -row[2])  # stable source order within each population
    text = "".join(f"{lat}\t{lon}\t{pop}\t{name}\t{country}\n"
                   for lat, lon, pop, name, country in towns)
    return unicodedata.normalize("NFC", text).encode("utf-8")


def validate(data):
    if not data.endswith(b"\n") or b"\r" in data or b"\x00" in data:
        raise ValueError("Expected LF-terminated, NUL-free rows")
    rows = data.decode("utf-8").splitlines()
    if len(rows) != 7292:
        raise ValueError("Unexpected row count for this Natural Earth revision")
    previous = 2**31 - 1
    countries = set()
    for i, row in enumerate(rows):
        lat, lon, pop, name, country = row.split("\t")
        if not (-90 <= float(lat) <= 90 and -180 <= float(lon) <= 180
                and 0 < int(pop) <= previous and name and country):
            raise ValueError(f"Invalid settlement {i}: {row!r}")
        previous = int(pop)
        countries.add(country)
    print(len(rows), "rows,", len(countries), "country/territory labels,", len(data), "bytes")
    digest = hashlib.sha256(data).hexdigest()
    print("SHA-256", digest)
    if digest != "daab2ac458d3b1d1ddc1fd4684d85f79e6fc82b57b1a7e8f251bdfb5c0e28347":
        raise ValueError("Unexpected town content or order for the pinned release")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--local", type=Path, help="directory containing both original ZIP files")
    parser.add_argument("--check", action="store_true", help="validate the packaged TSV offline")
    args = parser.parse_args()
    data = ASSET.read_bytes() if args.check else build(args.local)
    validate(data)
    if not args.check:
        ASSET.write_bytes(data)


if __name__ == "__main__":
    main()
