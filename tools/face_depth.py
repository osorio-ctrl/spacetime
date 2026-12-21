#!/usr/bin/env python3
"""Extract a symmetrized facial relief in millimetres from MakeHuman's CC0 mesh.
Only the forward-facing head patch is retained. Requires NumPy and SciPy.
"""
import sys
import hashlib
import urllib.request
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter, distance_transform_edt

URL = 'https://raw.githubusercontent.com/makehumancommunity/makehuman/master/makehuman/data/3dobjs/base.obj'
SHA = '8e761e6624b8f54536409135d1636da63b32486a90d4897f84e121d144f6fb4c'
data = Path(sys.argv[1]).read_bytes() if len(sys.argv)>1 else urllib.request.urlopen(URL,timeout=35).read()
if hashlib.sha256(data).hexdigest()!=SHA:
    raise ValueError("The source mesh has changed")
vertices = []
faces = []
body = False
for row in data.decode().splitlines():
    if row.startswith('v '):
        vertices.append([float(x) for x in row.split()[1:4]])
    elif row.startswith('g '):
        body = row.strip()=='g body'
    elif body and row.startswith('f '):
        ids = [int(i.split('/')[0])-1 for i in row.split()[1:]]
        for j in range(1,len(ids)-1):
            faces.append([ids[0],ids[j],ids[j+1]])
# Match nose, lips, inner canthus and hairline before rasterizing.
v = np.array(vertices)
v[:,0] *= 120.
v[:,1] = np.interp(v[:,1], [5.9,6.15,6.31,6.61,6.93,7.31,7.52,8.18,8.5],
                    [420,455,467,497,519,555,579,646,700])
v[:,2] = (v[:,2]-.50)*100.
z = np.full((177,161),-np.inf)
for a,b,c in v[faces]:
    if min(a[1],b[1],c[1])>626 or max(a[1],b[1],c[1])<450 or min(a[2],b[2],c[2])<22:
        continue
    e,f=b-a,c-a
    det=e[0]*f[1]-e[1]*f[0]
    if abs(det)<1e-10:continue
    x0,y0=np.maximum(np.floor(np.minimum(np.minimum(a,b),c)[:2]),[-80,450]).astype(int)
    x1,y1=np.minimum(np.ceil(np.maximum(np.maximum(a,b),c)[:2]),[80,626]).astype(int)
    if x0>x1 or y0>y1:continue
    y,x=np.ogrid[y0:y1+1,x0:x1+1]
    u=((x-a[0])*f[1]-(y-a[1])*f[0])/det
    w=((y-a[1])*e[0]-(x-a[0])*e[1])/det
    patch=z[y0-450:y1-449,x0+80:x1+81]
    np.maximum(patch,np.where((u>=-1.e-7)&(w>=-1.e-7)&(u+w<=1.0000001),
                           a[2]+u*e[2]+w*f[2],-np.inf),out=patch)
# Inpaint occluded cells at eyelids and lips before smoothing and downsampling.
z[z<44]=np.nan
z=z[tuple(distance_transform_edt(np.isnan(z),return_distances=False,return_indices=True))]
z=gaussian_filter((z+z[:,::-1])*.5,3.1)
rows=np.rint(z[::4,80::4]*100).astype(int)
with open('native/atelier/depth.hpp','w') as out:
    out.write('// CC0 MakeHuman, resampled by tools/face_depth.py. Grid pitch 4 mm.\n#pragma once\nnamespace atelier::portrait {\nconstexpr int relief[45][21]={\n')
    for values in rows:
        out.write('    {'+','.join(map(str,values))+'},\n')
    out.write('};\n}\n')
