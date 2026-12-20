#!/usr/bin/env python3
"""Prepare March 20–23, 2024 surface weather for the matching MODIS interval."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime
from hashlib import file_digest, sha256
from pathlib import Path
from shutil import copyfileobj
from urllib.request import urlopen

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / 'app/src/main/assets/weather.rgba'
BASE = 'https://downloads.psl.noaa.gov/Datasets/ncep.reanalysis2.dailyavgs/gaussian_grid/'
# Annual daily means. Each entry identifies the source, unit and file hash.
INPUT = {
    'air': ('2m', 'degK', '9455c568e404236802e1b74e9a09e46461f3e800118f901ce82c91c430570c9a'),
    'pres': ('sfc', 'Pascals', '975b0c7308586c765a7986008ce97b17219f75bf9720d63e9df9ddb212ab9810'),
    'shum': ('2m', 'kg/kg', 'fdfe6370034cfda3ed504e78be3187f1f857e413fcb5ffde9fab358b27b505c3'),
    'uwnd': ('10m', 'm/s', '4c4baeba9070350c0c72d9d5f8963f2b2d2d002dde420dc7a2e968f0d03dc3c7'),
    'vwnd': ('10m', 'm/s', 'ef297e74644a5a6f4e6a9f4f12b05a3413daf9a343452705db895b303e05ff5a'),
}
WIDTH, HEIGHT = 512, 256
ROWS = slice(79, 83)  # checked against UTC timestamps in each file
STEP = np.array([.5, .5, .5, 1/255.])
OFFSET = np.array([-64., -64., -64., 0.])


def source(cache, offline, name):
    level, _, expected = INPUT[name]
    path = cache / f'{name}.{level}.gauss.2024.nc'

    def verify(file):
        with file.open('rb') as f:
            if file_digest(f, 'sha256').hexdigest() != expected:
                raise ValueError(f'Unexpected NOAA input checksum: {file}')

    if path.exists() or offline:
        verify(path)
    else:
        temp = path.with_suffix('.part')
        try:
            with urlopen(BASE + path.name, timeout=150) as response, temp.open('wb') as out:
                copyfileobj(response, out)
            verify(temp)
            temp.replace(path)
        finally:
            temp.unlink(missing_ok=True)
    return path


def read_fields(cache, offline):
    from netCDF4 import Dataset, num2date
    names = list(INPUT)
    # Parallel downloads only. netCDF/HDF5 reads must remain serial.
    with ThreadPoolExecutor(max_workers=3) as pool:
        paths = list(pool.map(lambda key: source(cache, offline, key), names))
    data = {}
    for name, path in zip(names, paths):
        height, units, _ = INPUT[name]
        with Dataset(path) as ds:
            var, time = ds[name], ds['time']
            dates = num2date(time[ROWS], time.units)
            if not all(date == datetime(2024, 3, 20+i) for i, date in enumerate(dates)):
                raise ValueError(f'Wrong dates in {path}')
            bounds = ds['time_bnds'][ROWS] - time[ROWS][:,None]
            if not np.all(bounds == [0, 24]) or var.units != units:
                raise ValueError(f'Wrong interval or unit in {path}')
            if height != 'sfc' and ds['level'][0] != int(height[:-1]):
                raise ValueError(f'Wrong atmospheric level in {path}')
            a = var[ROWS].squeeze()
            if a.shape != (4,94,192) or np.ma.count_masked(a) or not np.isfinite(a).all():
                raise ValueError(f'Incomplete NOAA field in {path}')
            data[name] = np.asarray(a, dtype=np.float64)
            for axis in ('lon','lat'):
                grid = np.asarray(ds[axis][:], dtype=np.float64)
                if not np.array_equal(grid, data.setdefault(axis, grid)):
                    raise ValueError(f'Inconsistent {axis} grid')
    return data


def saturation(kelvin):
    """Saturation vapour pressure over liquid water in Pa, Murphy & Koop (2005), eq. 10."""
    logt = np.log(kelvin)
    return np.exp(54.842763 - 6763.22/kelvin - 4.210*logt + .000367*kelvin
                  + np.tanh(.0415*(kelvin-218.8))
                  * (53.878 - 1331.22/kelvin - 9.44523*logt + .014025*kelvin))


def relative_humidity(t, q, p):
    # Approximate the pressure 2 metres above ground with the hypsometric equation.
    virtual_t = t*(1+.61*q)
    p2 = p*np.exp(-9.80665*2/(287.05*virtual_t))
    vapour = q*p2/(.622 + .378*q)
    return vapour / saturation(t)


def resample(grid, lat, lon):
    """Bilinear interpolation at equirectangular cell centres, north up."""
    if not np.all(np.diff(lat)<0) or not np.allclose(lon, np.arange(192)*1.875):
        raise ValueError('Unexpected orientation or longitude spacing')
    longitudes = ((np.arange(WIDTH)+.5)*360/WIDTH - 180) % 360
    latitudes = 90 - (np.arange(HEIGHT)+.5)*180/HEIGHT
    x = longitudes / 1.875
    # Gaussian latitudes are not evenly spaced; extend outermost rows to poles.
    y = np.interp(-latitudes, -lat, np.arange(len(lat)))
    x0, y0 = x.astype(int), y.astype(int)
    x1, y1 = (x0+1)%len(lon), np.minimum(y0+1,len(lat)-1)
    dx, dy = (x-x0)[None,:,None], (y-y0)[:,None,None]
    horizontal = (1-dx)*grid[:,x0,:] + dx*grid[:,x1,:]
    return (1-dy)*horizontal[y0] + dy*horizontal[y1]


def pack(samples):
    if not np.all(np.isfinite(samples)):
        raise ValueError('Nonfinite weather sample')
    return np.rint((samples-OFFSET)/STEP).clip(0,255).astype(np.uint8)


def self_test():
    """Independent unit, sign, seam and latitude checks with synthetic inputs."""
    np.testing.assert_allclose(saturation(np.array([273.15,293.15])), [611.21,2339.4],
                               atol=.25, rtol=0)
    np.testing.assert_allclose(relative_humidity(293.15,.01,101325), .692, atol=.001)
    np.testing.assert_array_equal(pack(np.array([[0.,-12.5,4.5,1.],[-80.,0.,0.,0.]])),
                                  [[128,103,137,255],[0,128,128,0]])
    lat = np.array([88.,38.,0.,-8.,-88.])
    lon = np.arange(192)*1.875
    synthetic = np.stack(np.broadcast_arrays(lat[:,None], np.cos(np.radians(lon)),
                                             np.sin(np.radians(lon))),axis=-1)
    out = resample(synthetic, lat, lon)
    lons = np.radians((np.arange(WIDTH)+.5)*360/WIDTH - 180)
    np.testing.assert_allclose(out[0,:,1],np.cos(lons),atol=.00014)
    np.testing.assert_allclose(out[0,:,2],np.sin(lons),atol=.00014)
    expected = (90 - (np.arange(HEIGHT)+.5)*180/HEIGHT).clip(-88,88)
    np.testing.assert_allclose(out[:,0,0],expected,atol=1e-10)


def build(data):
    rh = relative_humidity(data['air'],data['shum'],data['pres'])
    fields = np.stack([data['air']-273.15, data['uwnd'], data['vwnd'], rh.clip(0,1)],axis=-1)
    raster = resample(fields.mean(axis=0),data['lat'],data['lon'])
    raw = pack(raster)
    if raw.shape != (HEIGHT,WIDTH,4):
        raise ValueError('Unexpected raster shape')
    covered = np.clip(raster,OFFSET,OFFSET+255*STEP)
    decoded = raw*STEP+OFFSET
    if np.any(np.abs(decoded-covered)>STEP*.5+1e-10):
        raise ValueError('Quantization error exceeds half a code')
    print('Daily RH above 100% before clipping:', int((rh>1).sum()), '/', rh.size)
    print('Unquantized minimum:',raster.min(axis=(0,1)))
    print('Unquantized maximum:',raster.max(axis=(0,1)))
    print('Clipped texels per channel:',(covered!=raster).sum(axis=(0,1)))
    return raw.tobytes()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cache',type=Path,default=ROOT/'build/weather')
    p.add_argument('--out',type=Path,default=OUTPUT)
    p.add_argument('--offline',action='store_true')
    p.add_argument('--check',action='store_true',help='Verify without replacing the packaged asset')
    p.add_argument('--self-test',action='store_true',help='Run synthetic tests only, without network')
    args = p.parse_args()
    self_test()
    if args.self_test:
        print('Weather unit tests passed')
        return
    args.cache.mkdir(parents=True,exist_ok=True)
    packed = build(read_fields(args.cache,args.offline))
    # Independent coordinate, channel and date regression fixtures.
    pixels = np.frombuffer(packed, dtype=np.uint8).reshape(HEIGHT,WIDTH,4)
    for (row, col), expected in {
        (100,179): (180,115,126,201),  # tropical Atlantic
        (132,170): (180,128,128,251),  # Amazon basin
        (77,117): (158,123,129,158),   # Oklahoma
        (74,277): (159,130,123,193),   # Sicily
    }.items():
        np.testing.assert_array_equal(pixels[row,col],expected)
    if not args.check:
        args.out.parent.mkdir(parents=True,exist_ok=True)
        args.out.write_bytes(packed)
    if args.out.read_bytes() != packed:
        raise ValueError('Packaged weather asset differs from NOAA rebuild')
    print(args.out.name, len(packed), sha256(packed).hexdigest())


if __name__=='__main__':
    main()
