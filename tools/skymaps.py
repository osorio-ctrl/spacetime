#!/usr/bin/env python3
"""Build two headerless, north-up R8 textures from verified NASA archives."""
import argparse
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen

from astropy import units as u
from astropy.io import fits
from astropy_healpix import HEALPix
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "app/src/main/assets"
CLOUDS = ("https://assets.science.nasa.gov/content/dam/science/esd/eo/"
          "content-feature/bluemarble/images/cloud_combined_2048.jpg",
          "daddaad84d7a33bbbc86cdda3f591099f57cee8607b7bcf3b67eb7e4f7a1c793")
WMAP = ("https://lambda.gsfc.nasa.gov/data/map/dr5/dfp/ilc/wmap_ilc_9yr_v5.fits",
        "4501090f824f9140e916339f9e8e490333f6ffe4257a6ee6a02526c8640099a9")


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


def microwave_sky(path, verify=False):
    with fits.open(path) as hdus:
        primary, table = hdus[0].header, hdus[1]
        if not (primary["TELESCOP"] == "WMAP" and primary["RELEASE"] == "DR5"
                and primary["SKYCOORD"] == "Galactic"
                and table.header["PIXTYPE"] == "HEALPIX"
                and table.header["ORDERING"] == "NESTED"
                and table.header["NSIDE"] == 512
                and table.header["TUNIT1"] == "mK, thermodynamic"):
            raise ValueError("Unexpected WMAP coordinate frame, ordering or temperature unit")
        grid = HEALPix(nside=512, order="nested")
        microkelvin = table.data["TEMPERATURE"].astype(np.float64) * 1000
    if microkelvin.size != grid.npix or not np.all(np.abs(microkelvin) < 1000):
        raise ValueError("Missing or invalid ILC data")
    height, width = 512, 1024
    # Longitude increases to the right. Map texel centres rather than edges.
    lon = (((np.arange(width) + .5) * (360 / width) - 180) % 360) * u.deg
    lat = (90 - (np.arange(height) + .5) * (180 / height)) * u.deg
    sky = np.empty((height, width))
    for start in range(0, height, 32):
        rows = slice(start, start+32)
        sky[rows] = grid.interpolate_bilinear_lonlat(lon, lat[rows, None], microkelvin)
    if not np.isfinite(sky).all():
        raise ValueError("Non-finite HEALPix projection")
    # A neutral texel is 127.5. Preserve a fixed scale across all latitudes.
    pixels = np.rint(np.clip(sky / 600 + .5, 0., 1.) * 255).astype(np.uint8)
    if verify:
        # Independent nearest-neighbour lookup to catch projection or scaling errors.
        nearest = microkelvin[grid.lonlat_to_healpix(lon, lat[:, None])]
        decoded = (pixels / 255 - .5) * 600
        r = np.corrcoef(decoded.ravel(), nearest.ravel())[0, 1]
        rms = np.sqrt(np.mean((decoded - nearest)**2))
        print(f"WMAP vs nearest sample: r={r:.5f}, RMS={rms:.2f} microkelvin")
        if not (r > .995 and rms < 5.):
            raise ValueError("WMAP resampling check failed")
    return pixels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=ROOT / "build/skymaps")
    parser.add_argument("--out", type=Path, default=ASSETS)
    parser.add_argument("--offline", action="store_true", help="Use only verified local sources")
    parser.add_argument("--check", action="store_true", help="Compare to existing outputs")
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    layers = {"clouds.map": cloud_layer(source(args.cache, CLOUDS, args.offline)),
              "cmb.map": microwave_sky(source(args.cache, WMAP, args.offline), args.check)}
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
