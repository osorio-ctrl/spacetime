#!/usr/bin/env python3
"""Make north-up local photo/height grids. Provenance and units: docs/drones.md."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from pathlib import Path
from shutil import copyfileobj
from time import sleep
from urllib.request import Request, urlopen
from zipfile import ZipFile
import zlib

import numpy as np
import rasterio
from rasterio.transform import from_origin
from rasterio.warp import reproject, Resampling

ASSETS = Path(__file__).resolve().parents[1] / "app/src/main/assets"
N = 1024
ARC = "https://arcticdata.io/metacat/d1/mn/v2/object/urn:uuid:"
LAY = [
    ("rgb.tif", ARC + "11a588af-7b91-46c6-abe0-4adb4a8dc165", 1306966530,
     "c5a25060f03643cbc896fcb1534d7f70dfcc9cf2d4350ea1a6c28ae08bb7efb0"),
    ("dsm.tif", ARC + "6e0c45de-5567-440e-bbfb-6ef8a19b04f7", 490922646,
     "cf25ff92d4997e3c9e11552491c987fd37932b301c769ff88157c03176e0a98b"),
]
SITES = [
    # Latitude, longitude, spacing (m) at centre.
    (69.74428873, -163.00997394, 0.40),
    (69.74655223, -163.00862156, 0.10),
    (52.47765936, 13.45030599, 0.045),
    (52.47828640, 13.44909856, 0.05),
]


def checksum(path):
    h = sha256()
    with path.open("rb") as f:
        for data in iter(lambda: f.read(2**20), b""):
            h.update(data)
    return h.hexdigest()


def download(cache, name, url, length, digest):
    target = cache / name
    if target.is_file() and checksum(target) == digest:
        return target

    def block(start):
        end = min(length, start + 2**23) - 1
        request = Request(url, headers={"Range": f"bytes={start}-{end}"})
        for attempt in range(4):
            try:
                with urlopen(request, timeout=90) as r:
                    expected = f"bytes {start}-{end}/"
                    if r.status != 206 or not r.headers.get("Content-Range", "").startswith(expected):
                        raise OSError("Unexpected byte range")
                    data = r.read()
                    if len(data) != end - start + 1:
                        raise OSError("Truncated response")
                    return data
            except OSError:
                if attempt == 3:
                    raise
                sleep(2 ** attempt)

    tmp = target.with_suffix(".part")
    with ThreadPoolExecutor(4) as pool, tmp.open("wb") as out:
        # Limit buffering if early blocks are slower than the rest.
        for a in range(0, length, 2**26):
            for data in pool.map(block, range(a, min(a+2**26, length), 2**23)):
                out.write(data)
    if checksum(tmp) != digest:
        raise ValueError(f"SHA-256 mismatch: {url}")
    tmp.replace(target)
    return target


def projection(lat, lon, step):
    crs = f"+proj=aeqd +lat_0={lat} +lon_0={lon} +datum=WGS84 +units=m +no_defs"
    transform = from_origin(-N*step/2, N*step/2, step, step)
    return crs, transform


def write(index, rgb, z):
    if not np.isfinite(z).all() or z.shape != (N, N):
        raise ValueError("Bad DSM")
    cm = np.rint(z.astype(np.float64) * 100).astype(np.int64)
    if cm.max()-cm.min() > 65535:
        raise ValueError("Relative heights exceed 16-bit range")
    rgba = np.full((N, N, 4), 255, np.uint8)
    rgba[:, :, :3] = rgb
    payload = rgba.tobytes() + (cm-cm.min()).astype("<u2").tobytes()
    path = ASSETS / f"drone{index}.bin"
    path.write_bytes(payload)
    data = path.read_bytes()
    assert len(data) == N*N*6 and data == payload
    decoded = np.frombuffer(data, dtype="<u2", offset=N*N*4).reshape(N,N)
    assert np.array_equal(decoded.astype(np.int64) + cm.min(), cm)
    print(path.name, SITES[index], "cm", cm.min(), cm.max(),
          "zlib bytes", len(zlib.compress(data)), sha256(data).hexdigest())


def point_lay(cache):
    ortho, dsm = (download(cache, *file) for file in LAY)
    with rasterio.open(ortho) as photo, rasterio.open(dsm) as height:
        assert photo.crs.to_epsg() == height.crs.to_epsg() == 32603
        for i in (0, 1):
            crs, transform = projection(*SITES[i])
            geo = dict(dst_crs=crs, dst_transform=transform, resampling=Resampling.average)
            rgb, z = np.empty((3, N, N), np.uint8), np.empty((N, N), np.float32)
            reproject(rasterio.band(photo, [1,2,3]), rgb, **geo)
            reproject(rasterio.band(height, 1), z, dst_nodata=np.nan, **geo)
            write(i, np.moveaxis(rgb, 0, -1), z)


BERLIN_URL = ("https://api-depositonce.tu-berlin.de/server/api/core/bitstreams/"
              "b17754f9-3673-4bf7-9928-ecf3a2b0e57d/content")
BERLIN_SHA = "7613c94872166a90bc5c19a91b33da61c0f21ebbe5d88161534d80fbe3ce0d4e"


def cloud_grid(path, index):
    """Ortho-project the highest observed point and its own RGB into each cell."""
    import laspy
    from pyproj import Transformer
    lat, lon, step = SITES[index]
    # Local Jacobian keeps metre scale and grid convergence at the centre.
    local = projection(lat, lon, step)[0]
    to_local = Transformer.from_crs(32633, local, always_xy=True)
    u, v = Transformer.from_crs(4326, 32633, always_xy=True).transform(lon, lat)
    vx, vy = to_local.transform(u+1, v)
    wx, wy = to_local.transform(u, v+1)
    grid = np.zeros(N*N, np.uint64)
    samples = []
    wall_offset = -15. if index == 2 else -12.
    # Vertical reference of the exported height maps, in metres.
    base = 62.75 if index == 2 else 62.45
    with laspy.open(path) as src:
        assert src.header.parse_crs().to_epsg() == 32633
        for p in src.chunk_iterator(1_000_000):
            dx, dy = p.x-u, p.y-v
            close = (np.abs(dx) < 44.) & (np.abs(dy) < 44.)
            if not close.any():
                continue
            p = p[close]
            dx, dy = dx[close], dy[close]
            east, south = dx*vx + dy*wx, -dx*vy - dy*wy
            # Orthogonal projection onto the line of SW-facing walls.
            along = east*.7885 + south*.615
            depth = south*.7885 - east*.615
            wall = (np.abs(depth-wall_offset)<4.) & (np.abs(along)<36.)
            if wall.any():
                columns = [along[wall],depth[wall],np.asarray(p.z)[wall]-base,
                           p.red[wall],p.green[wall],p.blue[wall]]
                samples.append(np.stack(columns,axis=1).astype(np.float32))
            x = np.floor(N/2 + east/step).astype(int)
            y = np.floor(N/2 + south/step).astype(int)
            z = np.rint(np.asarray(p.z)*100).astype(int)
            mask = (x >= 0) & (x < N) & (y >= 0) & (y < N) & (z > 0)
            if not np.any(mask):
                continue
            packed = z[mask].astype(np.uint64)
            for channel in (p.red, p.green, p.blue):
                assert channel.max() <= 255
                packed = (packed << 8) | channel[mask]
            np.maximum.at(grid, y[mask]*N + x[mask], packed)
    write_wall(index, np.concatenate(samples))
    return grid.reshape(N, N)


def write_berlin(index, raw):
    from scipy import ndimage as nd
    # Local building/ground thresholds apply only to these two Berlin blocks.
    step = SITES[index][2]
    cm = (raw >> 24).astype(np.int32)
    missing = cm < 6100
    distances, ids = nd.distance_transform_edt(missing, return_indices=True)
    print("Berlin missing", missing.mean(), "max fill metres", distances.max()*step)
    if missing.mean() > 0.09 or distances.max()*step > 5:
        raise ValueError("Too many missing points")
    rgb = np.stack([(raw >> bits).astype(np.uint8) for bits in (16, 8, 0)], axis=-1)
    rgb, cm = rgb[tuple(ids)], cm[tuple(ids)]
    # Large continuous elevated areas are roof footprints. Fill only pinholes,
    # close gaps along eaves, and reject isolated high branches.
    roofs = nd.uniform_filter((cm > 7500).astype(float), size=13) > 0.5
    roofs = nd.maximum_filter(nd.minimum_filter(roofs, 19), 19)
    roofs = nd.minimum_filter(nd.maximum_filter(roofs, 13), 13)
    good = roofs & (cm > 7500)
    nearest = nd.distance_transform_edt(~good, return_distances=False, return_indices=True)
    # Fill canopy holes from the nearest low surface, never from a roof.
    ground = nd.distance_transform_edt(cm >= 6600, return_distances=False, return_indices=True)
    z = np.where(roofs, cm[tuple(nearest)], cm[tuple(ground)])
    z = nd.grey_opening(nd.median_filter(z, 5), size=(5, 5))
    z = nd.grey_closing(z, size=(5, 5))
    write(index, rgb, z / 100.)


def write_wall(i,a):
    from scipy import ndimage as nd
    t,d,z = a[:,:3].T
    w = -15 if i==2 else -12
    # Remove unrelated structures behind the intersection and off the roofline.
    valid = (np.abs(d-w)<2.5) & (z<29) & (z>=0)
    if i==2:
        valid &= t<13
    else:
        valid &= t>-26
    cols = np.floor((t[valid]+36)*1024/72).astype(int).clip(0,1023)
    rows = np.floor(z[valid]*512/36).astype(int)
    j = rows*1024+cols
    depth = d[valid]
    front = np.full(1024*512,-100.,np.float32)
    np.maximum.at(front,j,depth)
    # Average only points within 18 cm of the front-most return.
    near = depth > front[j]-.18
    j = j[near]
    weights = np.bincount(j,minlength=512*1024)
    rgba = np.zeros((512*1024,4),np.uint8)
    for c in range(3):
        sums = np.bincount(j,weights=a[:,3+c][valid][near],minlength=512*1024)
        rgba[:,c] = np.rint(sums/np.maximum(1,weights)).astype('u1')
    rgba = rgba.reshape(512,1024,4)
    dist, ids = nd.distance_transform_edt(weights.reshape(512,1024)==0,return_indices=True)
    rgba = rgba[tuple(ids)]
    rgba[:,:,3] = np.rint(np.clip(5-dist,0,1)*255).astype('u1')
    rgba[dist>=5] = 0
    payload = rgba.tobytes()
    (ASSETS/f"wall{i}.rgba").write_bytes(payload)
    print(i,"wall",len(j),len(zlib.compress(payload)),sha256(payload).hexdigest())


def berlin(cache):
    path = cache / "berlin.laz"
    if not path.is_file() or checksum(path) != BERLIN_SHA:
        archive = download(cache, "berlin.zip", BERLIN_URL, 924590036,
                           "3eaa34cc0276b77d1c163be5d16ccaba6a3890cd554a3754bfdc7b119d1e52e2")
        with ZipFile(archive) as z:
            entry, = [name for name in z.namelist() if name.endswith(".laz")]
            with z.open(entry) as source, path.open("wb") as output:
                copyfileobj(source, output)
        if checksum(path) != BERLIN_SHA:
            raise ValueError("Berlin LAZ checksum mismatch")
    for index in (2, 3):
        write_berlin(index, cloud_grid(path, index))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    opts = parser.parse_args()
    opts.cache.mkdir(parents=True, exist_ok=True)
    point_lay(opts.cache)
    berlin(opts.cache)
