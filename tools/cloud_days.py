#!/usr/bin/env python3
"""Pack four daytime Terra/MODIS GIBS cloud fractions into a raw RGBA8 texture."""
import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from urllib.request import urlopen
from xml.etree import ElementTree as ET

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "app/src/main/assets/cloud-days.rgba"
PALETTE = "https://gibs.earthdata.nasa.gov/colormaps/v1.3/MODIS_Cloud_Fraction.xml"
WMS = ("https://gibs.earthdata.nasa.gov/wms/epsg4326/best/wms.cgi?SERVICE=WMS"
       "&VERSION=1.1.1&REQUEST=GetMap&LAYERS=MODIS_Terra_Cloud_Fraction_Day"
       "&STYLES=&SRS=EPSG:4326&BBOX=-180,-90,180,90&WIDTH=1024&HEIGHT=512"
       "&FORMAT=image/png&TRANSPARENT=TRUE&TIME=")
# Fingerprints of decoded RGBA pixels, independent of PNG metadata/compression.
DAYS = {
    "2024-03-20": "4362c7ab6b6e8075bf8ced82a6c23f0d31099b99d80d8aa59f8830dcff572e1a",
    "2024-03-21": "c4cb3dcb33965301bdd26e87c28a4e2671ba5e54a11e46bd173a341b413c5113",
    "2024-03-22": "21d3bce9babc99e974bd9ea05bddfd915fd25f8bb35aa512e8d7de7d5ee4b00d",
    "2024-03-23": "10a6efff6721834e0c4328dbbb3d3d6b058e2d7bcfe80f98e3a884f0bb02b847",
}


def source(url, path, offline):
    if path.is_file():
        return path.read_bytes()
    if offline:
        raise FileNotFoundError(path)
    with urlopen(url, timeout=45) as response:
        data = response.read()
    path.write_bytes(data)
    return data


def decode(data, digest, palette):
    with Image.open(BytesIO(data)) as im:
        if im.size != (1024, 512):
            raise ValueError("Unexpected GIBS map geometry")
        rgba = np.asarray(im.convert("RGBA"))
    if sha256(rgba.tobytes()).hexdigest() != digest:
        raise ValueError("GIBS pixels changed. Verify date, projection and palette.")
    r, g, b, a = rgba.astype(np.uint32).transpose(2, 0, 1)
    rgb = r * 65536 + g * 256 + b
    pixels = np.zeros(a.shape, dtype=np.uint8)
    if np.any((a != 0) & (a != 255)):
        raise ValueError("Ambiguous partial pixel coverage")
    for code in np.unique(rgb[a == 255]):
        # Exact reverse lookup. Unknown colors fail instead of being approximated.
        pct = palette[int(code)]
        pixels[(a == 255) & (rgb == code)] = 1 + round(254 * pct / 100)
    if not np.array_equal(pixels == 0, a == 0):
        raise ValueError("Lost the source no-data mask")
    return pixels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=ROOT / "build/cloud-days")
    parser.add_argument("--out", type=Path, default=OUTPUT)
    parser.add_argument("--offline", action="store_true")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    xml = source(PALETTE, args.cache / "colors.xml", args.offline)
    if sha256(xml).hexdigest() != "2c6b94b2ac521a4bf5056e84d71fc37d22b71f8217d7838031c73f1c7e3c6760":
        raise ValueError("Unknown GIBS color table")
    palette = {}
    for entry in ET.fromstring(xml).iter("ColorMapEntry"):
        if entry.get("transparent") == "false":
            r, g, b = map(int, entry.get("rgb").split(","))
            palette[r * 65536 + g * 256 + b] = int(entry.get("value"))
    if set(palette.values()) != set(range(101)):
        raise ValueError("Incomplete percentage scale")
    planes = []
    for day, digest in DAYS.items():
        data = source(WMS + day, args.cache / (day + ".png"), args.offline)
        layer = decode(data, digest, palette)
        print(day, "missing", np.count_nonzero(layer == 0))
        planes.append(layer)
    packed = np.stack(planes, axis=-1).tobytes()
    if not args.check:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_bytes(packed)
    if args.out.read_bytes() != packed:
        raise ValueError("Generated texture differs from the packaged file")
    print(args.out.name, len(packed), sha256(packed).hexdigest())


if __name__ == "__main__":
    main()
