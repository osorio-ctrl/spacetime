#!/usr/bin/env python3
"""Prepare 2048 x 1024 R8 global relief fields from NOAA and NASA DEMs."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
from urllib.request import urlopen
from zipfile import ZipFile

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCES = {
    'earth': (
        'https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2/ETOPO2v2-2006/'
        'ETOPO2v2c/raw_binary/ETOPO2v2c_i2_LSB.zip',
        'cff5e7344e251c29f0ccd51ef86128658c4194e806090687575cc3efe085a664'),
    'moon': (
        'https://assets.science.nasa.gov/content/dam/science/cds/svs/'
        'a000000/a004700/a004720/ldem_16_uint.tif',
        '45a2b32d56e81ed30db07fead8abc842b249b6511219d9ca2c53f81bc2dc5d62'),
    'mars': (
        'https://pds-geosciences.wustl.edu/mgs/mgs-m-mola-5-megdr-l3-v1/'
        'mgsl_300x/meg016/megt90n000eb.img',
        'd18d9b9ab8c5516d02e157dd2cde0f1d0d160c21940e953ba22391269a545e7b')
}
# zero byte, metres per unit
QUANT = {'earth': (128, 88), 'moon': (128, 88), 'mars': (72, 128)}
WIDTH, HEIGHT = 2048, 1024


def source(body, cache, offline):
    url, expected = SOURCES[body]
    path = cache / url.split('/')[-1]
    def verify(file):
        with file.open('rb') as f:
            if hashlib.file_digest(f, 'sha256').hexdigest() != expected:
                raise ValueError(f'Unexpected DEM checksum: {file}')
    if path.is_file() or offline:
        verify(path)
        return path
    tmp = path.with_suffix('.part')
    try:
        with urlopen(url, timeout=150) as response, tmp.open('wb') as dst:
            shutil.copyfileobj(response, dst)
        verify(tmp)
        tmp.replace(path)
    finally:
        tmp.unlink(missing_ok=True)
    return path


def grid(body, path):
    if body == 'earth':
        with ZipFile(path) as archive:
            raw = archive.read('ETOPO2v2c_i2_LSB.bin')
        a = np.frombuffer(raw, dtype='<i2').reshape(5400, 10800)
        if a.min() != -10791 or a.max() != 8440:
            raise ValueError('ETOPO2v2 grid mismatch')
        return a, 1, 0
    if body == 'moon':
        with Image.open(path) as image:
            if image.size != (5760,2880) or image.mode not in ('I;16','I;16L','I'):
                raise ValueError('Unexpected LOLA TIFF')
            return np.array(image), .5, -10000
    # PDS MOLA MEGDR, signed big-endian metres above the areoid.
    # The original is 0 to 360 east, so rotate by half the raster width.
    a = np.fromfile(path, dtype='>i2').reshape(2880, 5760)
    return np.roll(a, a.shape[1]//2, axis=1), 1, 0


def integrate(a, count):
    """Area-weighted bin sums along axis 0 in units of 1/count input pixels."""
    if count > a.shape[0]:
        raise ValueError('Only downsampling is supported')
    left, fraction = divmod(np.arange(count, dtype=np.int64)*a.shape[0], count)
    sums = np.add.reduceat(a, left, axis=0, dtype=np.int64)
    sums *= count
    # Split each fractional boundary cell between its two output bins.
    partial = a[left[1:]] * fraction[1:, None]
    sums[:-1] += partial
    sums[1:] -= partial
    return sums


def encode(body, path, output):
    a, scale, bias = grid(body, path)
    # Integer integration is separable and avoids ringing around shorelines.
    if body == 'earth':
        # Evaluate NOAA heights on Cesium's WGS84 geographic tiles.
        packet = subprocess.run(['node', ROOT/'tools/terrain/build.mjs'],
                                input=a.tobytes(), stdout=subprocess.PIPE, check=True).stdout
        n=WIDTH*HEIGHT//4
        if len(packet)!=n+8*WIDTH*HEIGHT:
            raise ValueError('Invalid Cesium height packet')
        (output/'oceans.map').write_bytes(packet[:n])
        height=np.frombuffer(packet, dtype=np.float64, offset=n).reshape(HEIGHT,WIDTH)
    else:
        height = integrate(integrate(a, HEIGHT).T, WIDTH).T / a.size * scale + bias
    zero, step = QUANT[body]
    quantized = np.rint(height/step + zero)
    if quantized.min()<0 or quantized.max()>255:
        raise ValueError(f'{body} elevation outside the specified scale')
    # Sign and registration checks on both hemispheres (lat, east lon, m).
    landmarks = {
        'earth': [(27.99,86.93,5000,8000), (11.35,142.2,-11000,-8000)],
        'moon': [(5.36,-158.64,9000,11000), (-70.4,-172.53,-9500,-7000)],
        'mars': [(18.65,-133.8,18000,22000), (-42.4,70.5,-8500,-4500)]
    }
    for lat, lon, low, high in landmarks[body]:
        row = int((90-lat)*HEIGHT/180)
        column = int((180+lon)*WIDTH/360)
        if not low <= (quantized[row, column]-zero)*step <= high:
            raise ValueError(f'Unexpected relief at {lat}, {lon} on {body}')
    result = quantized.astype(np.uint8).tobytes(order='C')
    if len(result) != WIDTH*HEIGHT:
        raise ValueError('Wrong output length')
    print(f'{body}: {height.min():.1f} to {height.max():.1f} m, '
          f'{len(result)} bytes, SHA256 {hashlib.sha256(result).hexdigest()}')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache', type=Path, default=ROOT/'build/relief-input')
    parser.add_argument('--output', type=Path, default=ROOT/'app/src/main/assets')
    parser.add_argument('--offline', action='store_true')
    opt = parser.parse_args()
    opt.cache.mkdir(parents=True, exist_ok=True)
    opt.output.mkdir(parents=True, exist_ok=True)
    for body in SOURCES:
        data = encode(body, source(body, opt.cache, opt.offline), opt.output)
        (opt.output / (body+'.height')).write_bytes(data)


if __name__ == '__main__':
    main()
