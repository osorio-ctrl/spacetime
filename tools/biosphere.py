#!/usr/bin/env python3
"""Build 2024 Earth NDVI and aggregated animal observation rasters."""
import argparse
import hashlib
import json
from pathlib import Path
from urllib.request import urlopen
from xml.etree import ElementTree
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / 'docs'
GIBS = 'https://gibs.earthdata.nasa.gov/'
PALETTE = GIBS + 'colormaps/v1.3/MODIS_L3_NDVI.xml'
NDVI = (GIBS + 'wms/epsg4326/best/wms.cgi?SERVICE=WMS&REQUEST=GetMap&VERSION=1.3.0'
        '&LAYERS=MODIS_Terra_L3_NDVI_Monthly&STYLES=default&FORMAT=image/png'
        '&TRANSPARENT=TRUE&WIDTH=2048&HEIGHT=1024&CRS=EPSG:4326'
        '&BBOX=-90,-180,90,180&TIME=2024-{month:02d}-01')
GBIF = 'https://api.gbif.org/'
FILTER = ('taxonKey=1&license=CC0_1_0&basisOfRecord=HUMAN_OBSERVATION'
          '&occurrenceStatus=PRESENT&hasGeospatialIssue=false&year=2024')
SNAPSHOT = DOCS / 'fauna-2024.json'
ALPHABET = '0123456789bcdefghjkmnpqrstuvwxyz'


def get(url):
    with urlopen(url, timeout=90) as response:
        return response.read()


def vegetation(opt):
    hashes = json.loads((DOCS/'modis-2024.json').read_text())
    def source(name, url):
        path = opt.cache / name
        data = path.read_bytes() if opt.offline or path.exists() else get(url)
        if hashlib.sha256(data).hexdigest() != hashes[name]:
            raise ValueError(f'MODIS data changed: {url}')
        if not path.exists():
            path.write_bytes(data)
        return path

    palette = ElementTree.parse(source('MODIS_L3_NDVI.xml', PALETTE))
    # The official palette has discrete intervals. Keep the midpoint of each
    # positive interval in units of 1/20000 so resampling uses exact integers.
    lookup = np.full(1<<24, -1, dtype=np.int16)
    for entry in palette.findall('.//ColorMapEntry'):
        if entry.get('transparent') != 'false':
            continue
        r,g,b = map(int,entry.get('rgb').split(','))
        lo,hi = map(int,entry.get('sourceValue')[1:-1].split(','))
        lookup[(r<<16)+(g<<8)+b] = lo + hi
    year = np.zeros((1024,2048), dtype=np.int32)
    for month in range(1,13):
        path = source(f'ndvi{month:02}.png', NDVI.format(month=month))
        with Image.open(path) as im:
            if im.size != (2048,1024):
                raise ValueError('Wrong MODIS projection size')
            r,g,b,a = np.array(im.convert('RGBA'),dtype=np.int32).transpose(2,0,1)
        values = np.where(a==0, 0, lookup[(r<<16)+(g<<8)+b])
        if values.min()<0:
            raise ValueError('Unknown color on GIBS layer')
        year += values
    # Transparent months contribute zero. This is a positive greenness index.
    total = year.reshape(512,2,1024,2).sum(axis=(1,3))
    return np.rint(total*255/(20000*12*4)).clip(0,255).astype(np.uint8)


def geohash_pixel(code):
    if len(code)!=3:
        raise ValueError('Only three-character geohashes are used')
    bits = ''.join(f'{ALPHABET.index(c):05b}' for c in code)
    return 127-int(bits[1::2],2), int(bits[::2],2)


def fauna(data):
    grid = np.zeros((128,256),dtype=np.int64)
    for code, count in data['cells'].items():
        if count < 50:
            raise ValueError('Low counts must be suppressed')
        grid[geohash_pixel(code)] = count
    if int(grid.sum()) != data['published']:
        raise ValueError('Invalid fauna snapshot')
    value = np.rint(np.log1p(grid) * (255/np.log(1000001))).clip(0,255)
    return value.astype(np.uint8).repeat(4,axis=0).repeat(4,axis=1)


def save(opt,name,array):
    if array.shape!=(512,1024) or array.dtype!=np.uint8:
        raise ValueError('The R8 field must measure 1024x512')
    blob=array.tobytes()
    (opt.output/name).write_bytes(blob)
    print(name,len(blob),'bytes',hashlib.sha256(blob).hexdigest())


def observed_cells(request=get):
    """Request aggregated geohash counts only. Never publish centroids."""
    import mapbox_vector_tile
    verification = json.loads(request(GBIF+'v1/occurrence/search?'+FILTER+
                                     '&hasCoordinate=true&limit=0&facet=license'))
    total = verification['count']
    if verification['facets'] != [{'field':'LICENSE',
                                   'counts':[{'name':'CC0_1_0','count':total}]}]:
        raise ValueError('GBIF did not confirm CC0-only occurrence selection')
    cells = {}
    # At zoom two in EPSG:4326, the world occupies 8 x 4 vector tiles.
    # The same geohash may be returned twice near a tile boundary.
    for x in range(8):
        for y in range(4):
            url = (GBIF + f'v2/map/occurrence/adhoc/2/{x}/{y}.mvt?srs=EPSG:4326&'
                   + FILTER + '&mode=GEO_CENTROID')
            data = request(url)
            if not data:
                continue
            for f in mapbox_vector_tile.decode(data)['occurrence']['features']:
                code = f['properties']['geohash']
                n = f['properties']['total']
                geohash_pixel(code)
                if cells.setdefault(code,n)!=n:
                    raise ValueError('Inconsistent GBIF tiles')
    if sum(cells.values())!=total:
        raise ValueError('The map and the occurrence index disagree')
    publish = {k:v for k,v in sorted(cells.items()) if v>=50}
    return {'source':'https://www.gbif.org/', 'query':FILTER,
            'license':'https://creativecommons.org/publicdomain/zero/1.0/',
            'total':total, 'published':sum(publish.values()), 'cells':publish}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache', type=Path, default=ROOT/'build/biosphere-input')
    parser.add_argument('--output', type=Path, default=ROOT/'app/src/main/assets')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--offline', action='store_true')
    mode.add_argument('--refresh-gbif', action='store_true',
                      help='Replace the archived 2024 statistics with a new query')
    opt = parser.parse_args()
    opt.cache.mkdir(parents=True,exist_ok=True)
    opt.output.mkdir(parents=True,exist_ok=True)
    if opt.refresh_gbif:
        snapshot = observed_cells()
        SNAPSHOT.write_text(json.dumps(snapshot,indent=2)+'\n')
    data = json.loads(SNAPSHOT.read_text())
    if data['query'] != FILTER:
        raise ValueError('Unexpected GBIF query')
    save(opt,'vegetation.map',vegetation(opt))
    save(opt,'fauna.map',fauna(data))


if __name__=='__main__':
    main()
