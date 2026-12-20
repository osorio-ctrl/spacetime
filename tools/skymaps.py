#!/usr/bin/env python3
"""Build a north-up R8 cloud texture from a verified NASA archive."""
import argparse
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "app/src/main/assets"
CLOUDS = ("https://assets.science.nasa.gov/content/dam/science/esd/eo/"
          "content-feature/bluemarble/images/cloud_combined_2048.jpg",
          "daddaad84d7a33bbbc86cdda3f591099f57cee8607b7bcf3b67eb7e4f7a1c793")
def source(cache, spec, offline):
    url, digest = spec
    target = cache / url.rsplit("/", 1)[-1]
    if target.exists():
        data = target.read_bytes()
    else:
        if offline:
            raise FileNotFoundError(target)
        with urlopen(url, timeout=90) as response:
            data = response.read()
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"Archive checksum mismatch: {target}")
    if not target.exists():
        target.write_bytes(data)
    return target


def cloud_layer(path):
    with Image.open(path) as image:
        if image.size != (2048, 1024):
            raise ValueError("Unexpected Blue Marble grid")
        return np.asarray(image.convert("L"), dtype=np.uint8)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=ROOT / "build/skymaps")
    parser.add_argument("--out", type=Path, default=ASSETS)
    parser.add_argument("--offline", action="store_true", help="Use only verified local sources")
    parser.add_argument("--check", action="store_true", help="Compare to existing outputs")
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    layers = {"clouds.map": cloud_layer(source(args.cache, CLOUDS, args.offline))}
    for name, pixels in layers.items():
        data = pixels.tobytes(order="C")
        path = args.out / name
        if not args.check:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        if path.read_bytes() != data:
            raise ValueError(f"Texture differs: {path}")
        print(name, len(data), sha256(data).hexdigest())


if __name__ == "__main__":
    main()
