#!/usr/bin/env python3
"""Build the offline subset of Gaia DR3, SDSS DR18 and NASA/JPL/IPAC data."""
import argparse
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import struct
import time
from urllib.parse import quote, urlencode
from urllib.request import urlopen
import zlib
import numpy as np
from jplephem.spk import SPK
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / 'app/src/main/assets'
AU = 149597870.7  # km
PC = AU * 648000 / math.pi
SUN = 1.98847e30
RSUN = 695700 / PC
J0 = 2461041.5  # 2026-01-01 00 TDB
OBL = math.radians(23.439291111)
C, S = math.cos(OBL), math.sin(OBL)
EQ = np.array([[1, 0, 0], [0, -S, C], [0, -C, -S]])  # ICRS -> ecliptic Y up
ECL = np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]])
EARTH_MAP = 'https://assets.science.nasa.gov/content/dam/science/esd/eo/images/bmng/bmng-topography-bathymetry/august/world.topo.bathy.200408.3x5400x2700.jpg'
DE440 = 'https://ssd.jpl.nasa.gov/ftp/eph/planets/bsp/de440s.bsp'
GAIA = 'https://gea.esac.esa.int/tap-server/tap/sync'
SDSS = 'https://skyserver.sdss.org/dr18/SkyServerWS/SearchTools/SqlSearch'
EXO = 'https://exoplanetarchive.ipac.caltech.edu/TAP/sync'
HORIZONS = 'https://ssd.jpl.nasa.gov/api/horizons.api'
# Mean radii (km) and masses (kg). Last entry represents an effective radius.
SOLAR = [
    ('Sol', 695700, SUN), ('Mercurio', 2439.4, 3.301e23),
    ('Venus', 6051.8, 4.867e24), ('Tierra', 6371.0084, 5.9722e24),
    ('Marte', 3389.5, 6.417e23), ('Júpiter', 69911, 1.8981e27),
    ('Saturno', 58232, 5.683e26), ('Urano', 25362, 8.681e25),
    ('Neptuno', 24622, 1.024e26), ('Luna', 1737.4, 7.346e22),
    ('Plutón', 1188.3, 1.303e22), ('Ceres', 469.7, 9.384e20),
    ('Vesta', 262.7, 2.591e20), ('1P/Halley', 5.5, 2.2e14)
]
# ICRS degrees and adopted distances and radii (pc); extended sources do not
# have sharp edges. The estimates used here are documented in docs/sources.md.
LANDMARKS = [
    ('Sgr A*', 0, 266.41684, -29.00781, 8277, 2.95325*4.297e6/PC, 4.297e6*SUN),
    ('M31', 20, 10.68471, 41.26875, 776000, 23000, 0),
    ('M33', 20, 23.4621, 30.6599, 840000, 9150, 0),
    ('LMC', 20, 80.8942, -69.7561, 49600, 5000, 0),
    ('SMC', 20, 13.1867, -72.8286, 62200, 2900, 0),
    ('M42', 21, 83.8221, -5.3911, 414, 3.7, 0),
    ('M45', 22, 56.75, 24.1167, 136, 5.5, 0),
    ('M87', 20, 187.70593, 12.39112, 16.8e6, 20000, 0),
    ('NGC 5139', 22, 201.6970, -47.47947, 5200, 26, 0),
    ('M1', 21, 83.63308, 22.0145, 2000, 1.7, 0),
    ('M51', 20, 202.4696, 47.1952, 8.6e6, 12000, 0),
    ('M13', 22, 250.4218, 36.4599, 7100, 22, 0),
]


def digest(data):
    return hashlib.sha256(data).hexdigest()


class Importer:
    def __init__(self, cache, offline):
        self.cache, self.offline = cache, offline
        cache.mkdir(parents=True, exist_ok=True)
        self.raw = io.BytesIO()
        self.sources = {}

    def source(self, name, url, **params):
        if params:
            url += '?' + urlencode(params, quote_via=quote)
        path = self.cache / name
        if not path.exists():
            if self.offline:
                raise FileNotFoundError(path)
            print('Downloading', name, flush=True)
            for i in range(3):
                try:
                    with urlopen(url, timeout=150) as r:
                        data = r.read()
                    if not data:
                        raise ValueError('empty response')
                    path.write_bytes(data)
                    break
                except OSError:
                    if i == 2:
                        raise
                    time.sleep(1 << i)
        self.sources[name] = {'url': url, 'sha256': digest(path.read_bytes())}
        return path

    def pack(self, fmt, *args):
        self.raw.write(struct.pack('<'+fmt, *args))

    def text(self, value):
        data = value.encode()
        self.pack('B', len(data))
        self.raw.write(data)

    def array(self, a, dtype):
        self.raw.write(np.asarray(a, dtype=dtype).tobytes('C'))

    def ephemeris(self):
        # Keep the DE440 Chebyshev polynomials themselves in double precision.
        with SPK.open(str(self.source('de440s.bsp', DE440))) as kernel:
            for target in list(range(1, 11)) + [301, 399]:
                seg = kernel[0 if target <= 10 else 3, target]
                start, step, coeff = seg.load_array()
                lo = int((J0 - 9497 - start) // step)
                hi = int((J0 + 9131 - start) // step) + 1
                coeff = np.einsum('ij,jkl->kli', EQ, coeff[:, lo:hi, :]) / AU
                self.pack('ddII', start + lo * step - J0, step, *coeff.shape[:2])
                self.array(coeff, '<f8')
        for command in ['1;', '4;', '90000030']:
            # Keep requests sequential as requested by JPL.
            path = self.source(command.replace(';', '')+'.txt', HORIZONS, format='text',
                               COMMAND="'"+command+"'", EPHEM_TYPE="'VECTORS'",
                               CENTER="'500@10'", START_TIME="'1999-12-30'",
                               STOP_TIME="'2051-01-05'", STEP_SIZE="'5d'",
                               VEC_TABLE="'2'", CSV_FORMAT="'YES'", OUT_UNITS="'AU-D'")
            lines = path.read_text().split('$$SOE')[1].split('$$EOE')[0]
            data = np.loadtxt(io.StringIO(lines), delimiter=',', usecols=[0,2,3,4,5,6,7])
            if not np.all(np.diff(data[:, 0]) == 5) or data[-1, 0] < J0+9131:
                raise ValueError('truncated Horizons data')
            self.pack('ddII', data[0, 0]-J0, 5, len(data), 0)
            self.array(data[:, 1:].reshape(-1, 2, 3) @ ECL.T, '<f8')
        for name, radius, mass in SOLAR:
            self.text(name)
            self.pack('dd', radius/AU, mass)

    def atlas(self):
        path = self.source('exo2.csv', EXO, format='csv',
                           query='select pl_name,hostname,ra,dec,sy_dist,pl_rade,pl_bmasse,pl_orbsmax,pl_orbper,st_mass,st_rad,st_teff,pl_orbeccen,pl_orblper,pl_orbtper,pl_orbincl,pl_tranmid from pscomppars where sy_dist < 20')
        rows = sorted(csv.DictReader(path.read_text().splitlines()), key=lambda x:x['pl_name'])
        hosts = {r['hostname']:r for r in rows}
        hosts = ['Proxima Cen', 'TRAPPIST-1'] + sorted(set(hosts)-{'Proxima Cen', 'TRAPPIST-1'})
        self.pack('I', len(LANDMARKS) + len(hosts))
        for name, kind, a, d, pc, radius, mass in LANDMARKS:
            self.text(name)
            self.pack('I6d', kind, *xyz(a,d,pc), radius, mass, 0)
        for name in hosts:
            values = [r for r in rows if r['hostname'] == name]
            def known(key):
                return next((float(v[key]) for v in values if v[key]), 0.)
            self.text(name)
            self.pack('I6d', 1, *xyz(known('ra'), known('dec'), known('sy_dist')),
                      known('st_rad')*RSUN, known('st_mass')*SUN, known('st_teff'))
        self.pack('I', len(rows))
        for row in rows:
            self.text(row['pl_name'])
            self.pack('I4d', hosts.index(row['hostname'])+len(LANDMARKS),
                      float(row['pl_rade'] or 0)*6371/PC, float(row['pl_bmasse'] or 0)*5.9722e24,
                      float(row['pl_orbsmax'] or 0)*AU/PC, float(row['pl_orbper'] or 0))
        print(len(rows), 'exoplanets around', len(hosts), 'hosts')

        # Optional, separately versioned extension to the base catalog, keyed by name.
        with (ASSETS/'orbits.bin').open('wb') as f:
            f.write(struct.pack('<4sI', b'ORB1', len(rows)))
            for row in rows:
                name = row['pl_name'].encode()
                f.write(bytes([len(name)]) + name)
                fields = ['pl_orbeccen', 'pl_orblper', 'pl_orbtper', 'pl_orbincl', 'pl_tranmid']
                f.write(struct.pack('<5d', *(float(row[k] or 'nan') for k in fields)))

    def points(self):
        gaia = {}
        for name, limit, where in [('gaia', 160000, 'parallax > 20'),
                                   ('bright', 60000, 'phot_g_mean_mag < 7')]:
            query = f'SELECT TOP {limit} source_id,ra,dec,parallax,phot_g_mean_mag,bp_rp,pmra,pmdec,radial_velocity FROM gaiadr3.gaia_source WHERE {where} AND parallax_over_error > 10 AND ruwe < 1.4'
            path = self.source(name+'.csv', GAIA, REQUEST='doQuery', LANG='ADQL',
                               FORMAT='csv', QUERY=query)
            with path.open() as f:
                for row in csv.DictReader(f):
                    if row['phot_g_mean_mag']:
                        gaia[int(row['source_id'])] = row
        # Deduplicate before projection; retain source IDs.
        ids = sorted(gaia, key=lambda i: (float(gaia[i]['phot_g_mean_mag']),i))
        def col(key, default='nan'):
            return np.array([float(gaia[i][key] or default) for i in ids])
        dist = 1000 / col('parallax')
        p = xyz(col('ra'), col('dec'), dist)
        lum = 10**(0.4*(4.67-col('phot_g_mean_mag'))) * (dist/10)**2
        # Approximation only: photometric G is not a bolometric measurement.
        bp = col('bp_rp', '0.82').clip(-0.4, 4)
        temp = np.interp(bp, [-0.4, 0., 0.4, 0.82, 1.2, 1.8, 2.6, 4],
                         [25000, 10000, 7000, 5772, 4800, 3800, 3300, 2600])
        wavelength = np.array([620, 530, 460]) * 1e-9
        rgb = wavelength**-5 / np.expm1(0.0143878/(temp[:, None]*wavelength))
        rgb /= rgb.max(axis=1)[:, None]
        radius = RSUN*np.sqrt(lum)*(5772/temp)**2
        points = [np.column_stack((p, lum, rgb, radius))]
        extra = np.column_stack([col(key) for key in ('parallax', 'phot_g_mean_mag', 'bp_rp',
                                                       'pmra', 'pmdec', 'radial_velocity')])
        ng = len(ids)
        for name, kind, lo, hi, n, tag, color in [
                ('sdss', 'GALAXY', '0.001', '0.03', 50000, 3000, [1,0.86,0.72]),
                ('qso', 'QSO', '0.03', '0.8', 40000, 1, [0.68,0.81,1])]:
            sql = f"SELECT TOP {n} specObjID,ra,dec,z FROM SpecObj WHERE class='{kind}' and zWarning=0 and z>{lo} and z<{hi}"
            path = self.source(name+'.csv', SDSS, cmd=sql, format='csv')
            with path.open() as file:
                lines = csv.DictReader(line for line in file if not line.startswith('#'))
                rows = sorted(lines, key=lambda r:int(r['specObjID']))
            ids.extend(int(r['specObjID']) for r in rows)
            a,d,z = np.array([[float(r[k]) for k in ('ra','dec','z')] for r in rows]).T
            # Flat Lambda-CDM, comoving radial distances using midpoint quadrature.
            chi = np.zeros_like(z)
            for i in range(64):
                chi += 1 / np.sqrt(0.315*(1+z*(i+0.5)/64)**3 + 0.685)
            pc = 1e6 * 299792.458/67.4 * z * chi/64
            table = np.column_stack((xyz(a,d,pc), np.tile([1., *color, tag], (len(a),1))))
            points.append(table)
        data = np.vstack(points)
        if len(data) > 200000 or ng < 1000 or not np.isfinite(data).all():
            raise ValueError('unexpected point data')
        self.pack('II', ng, len(data))
        self.array(ids, '<u8')
        self.array(data, '<f4')
        # Preserve measured proper motions and velocities for later propagation.
        self.array(extra, '<f4')
        print('Gaia / SDSS galaxies / SDSS quasars:', *map(len, points))

    def run(self):
        ASSETS.mkdir(parents=True, exist_ok=True)
        with Image.open(self.source('earthfull.jpg', EARTH_MAP)) as earth:
            if earth.size != (5400,2700):
                raise ValueError('wrong Blue Marble image')
            rgba = earth.resize((2048,1024), Image.Resampling.LANCZOS).convert('RGBA')
            (ASSETS/'earth.rgba').write_bytes(rgba.tobytes())
        # LRO CGI Moon Kit: sRGB in RGB channels, linear LOLA elevation in alpha.
        kit = 'https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a004700/a004720/'
        color, height = 'lroc_color_poles_2k.tif', 'ldem_16_uint.tif'
        with Image.open(self.source(color,kit+color)) as moon, Image.open(self.source(height,kit+height)) as dem:
            if moon.size != (2048,1024) or dem.size != (5760,2880):
                raise ValueError('wrong LRO image dimensions')
            # Unsigned half-metre samples offset by 10 km, centred on 1737.4 km.
            elevation = np.array(dem.convert('F').resize(moon.size,Image.Resampling.LANCZOS))*.5-10000
            rgba = moon.convert('RGBA')
            rgba.putalpha(Image.fromarray(np.clip(np.rint(elevation/90+128),0,255).astype('uint8')))
            (ASSETS/'moon.rgba').write_bytes(rgba.tobytes())
        self.ephemeris()
        self.atlas()
        self.points()
        raw = self.raw.getvalue()
        data = b'SPC1' + struct.pack('<I', len(raw)) + zlib.compress(raw, 9)
        (ASSETS/'catalog.bin').write_bytes(data)
        (ROOT/'docs/catalog.json').write_text(json.dumps(self.sources, indent=2)+'\n')
        print(len(raw), '=>', len(data), 'bytes', digest(data))


def xyz(ra, dec, distance):
    a,d = np.radians(ra),np.radians(dec)
    base = distance * np.cos(d)
    return np.stack([base*np.cos(a), base*np.sin(a), distance*np.sin(d)], axis=-1) @ EQ.T


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache', type=Path, default=ROOT/'build/catalog-input')
    parser.add_argument('--offline', action='store_true')
    args = parser.parse_args()
    Importer(args.cache, args.offline).run()
