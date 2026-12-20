#!/usr/bin/env python3
"""Build 512 x 512 RGBA8 surface patches from SRTMGL1 point elevations."""
import argparse
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen
from zipfile import ZipFile

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'app/src/main/assets/sites.rgba'
BASE = 'https://step.esa.int/auxdata/dem/SRTMGL1/'
TILES = {
    'N27E086': '4456c6603d00e4b854ae83bd7d6317094fc531adac7952e263e3af87e5d75bba',
    'N36W122': 'e2262c6bef61d5d20be7f304f0d1792eda061f210fa146d8000f3187c7f80520',
}
SIZE = 512
BIAS = 12000


def source(tile, cache, offline):
    path = cache / (tile+'.SRTMGL1.hgt.zip')
    if path.exists() or offline:
        data = path.read_bytes()
    else:
        with urlopen(BASE+path.name,timeout=120) as response:
            data = response.read()
    if sha256(data).hexdigest()!=TILES[tile]:
        raise ValueError(f'Unexpected SRTM archive: {path}')
    if not path.exists():
        path.write_bytes(data)
    with ZipFile(path) as archive:
        raw = archive.read(tile+'.hgt')
    grid = np.frombuffer(raw,dtype='>i2').reshape(3601,3601)
    if np.any(grid==-32768):
        raise ValueError(f'Unfilled SRTM samples in {tile}')
    return grid


def integrate(a):
    """Average a piecewise-linear surface along axis 0 within each texel."""
    # A 1-degree tile has 3600 intervals. Posts lie at the two edges.
    # For a segment from u to v, its integral to position f is
    # u*f + (v-u)*f^2/2. Move fractional areas to the adjacent bin.
    length = a.shape[0]-1
    left, remainder = divmod(np.arange(SIZE,dtype=np.int64)*length,SIZE)
    f = remainder[1:,None]/SIZE
    interior = np.add.reduceat(a[:-1],left,axis=0,dtype=np.float64)
    ends = np.add.reduceat(a[1:],left,axis=0,dtype=np.float64)
    result = .5*(interior+ends)
    u = a[left[1:]].astype(np.float64)
    v = a[left[1:]+1].astype(np.float64)
    fraction = f*(u+.5*f*(v-u))
    result[:-1] += fraction
    result[1:] -= fraction
    return result*(SIZE/length)


def downsample(grid):
    return np.rint(integrate(integrate(grid).T).T).astype(np.int32)


def encode(grids):
    words = np.stack(grids,axis=-1)+BIAS
    if words.min()<0 or words.max()>65535:
        raise ValueError('Elevation exceeds storage range')
    # Interleaved big-endian unsigned shorts map to RG (Nepal), BA (California).
    return words.astype('>u2').tobytes(order='C')


def verify(grids, packed):
    if len(packed)!=SIZE*SIZE*4:
        raise ValueError('Unexpected terrain payload size')
    samples = np.frombuffer(packed,dtype=np.uint8).reshape(SIZE,SIZE,4).astype(np.int32)
    for channel, field in zip((0,2),grids):
        decoded = samples[:,:,channel]*256 + samples[:,:,channel+1] - BIAS
        np.testing.assert_array_equal(decoded,field)
    himalaya, coast = grids
    if not (himalaya[5,473]>8000 and coast[276,30]==0 and coast[276,61]>300):
        raise ValueError('SRTM orientation or packing mismatch')
    # Test cell edges and centres on a known linear ramp.
    ramp = np.arange(3601,dtype=np.float64)[:,None]
    np.testing.assert_allclose(integrate(ramp)[:,0],(np.arange(SIZE)+.5)*3600/SIZE)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cache',type=Path,default=ROOT/'build/sites')
    p.add_argument('--out',type=Path,default=OUT)
    p.add_argument('--offline',action='store_true')
    p.add_argument('--check',action='store_true')
    args=p.parse_args()
    args.cache.mkdir(parents=True,exist_ok=True)
    grids=[]
    for name in TILES:
        grid=downsample(source(name,args.cache,args.offline))
        print(name,grid.min(),grid.max(),'m')
        grids.append(grid)
    packed=encode(grids)
    verify(grids,packed)
    if not args.check:
        args.out.parent.mkdir(parents=True,exist_ok=True)
        args.out.write_bytes(packed)
    if args.out.read_bytes()!=packed:
        raise ValueError('SRTM rebuild differs from packaged data')
    print(args.out.name,len(packed),sha256(packed).hexdigest())


if __name__=='__main__':
    main()
