#!/usr/bin/env python3
"""Import the CC BY 4.0 base by David Onizaki. See docs/personajes25.md.
Call with the .glb and 'Anime Base Female.blend' from the same download.
NumPy, Pillow, SciPy and Blender are required. Blender auto-execution disabled.
"""
import hashlib
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

def topology():
    import bpy
    obj = bpy.data.objects['Character']
    mesh = obj.data
    faces = [p for p in mesh.polygons if p.material_index == 0]
    result = {
        'xyz': [list(obj.matrix_world @ v.co) for v in mesh.vertices],
        'uv': [list(i.uv) for i in mesh.uv_layers.active.data],
        'faces': [[[mesh.loops[i].vertex_index, i] for i in p.loop_indices] for p in faces]
    }
    Path(sys.argv[-1]).write_text(json.dumps(result))

def convert(model, source):
    import numpy as np
    from PIL import Image
    from scipy.spatial import cKDTree
    glb = Path(model).read_bytes()
    if hashlib.sha256(glb).hexdigest() != '8733321550996d3c6f996052bc1d2e10ff9e4c735ed2aaeb7ccdc413c75ef0ab':
        raise ValueError('Different input GLB')
    size = struct.unpack_from('<I', glb,12)[0]
    meta = json.loads(glb[20:20+size])
    def view(i):
        b = meta['bufferViews'][i]
        offset = size+28+b.get('byteOffset',0)
        return glb[offset:offset+b['byteLength']]
    def points(name,n):
        a=meta['accessors'][meta['meshes'][0]['primitives'][0]['attributes'][name]]
        return np.frombuffer(view(a['bufferView']),'<f4',a['count']*n,a.get('byteOffset',0)).reshape(-1,n)
    with tempfile.TemporaryDirectory() as td:
        temp = Path(td)/'face.json'
        subprocess.run(['blender','--factory-startup','-b','-t','2','-Y',source,
                        '--python-exit-code','1','--python',__file__,'--',str(temp)],check=True)
        base=json.loads(temp.read_text())
    # Reconnect quads through the source's face corners. Match on both
    # position and UV to retain material seams in the single-index GPU stream.
    p = points('POSITION',3)[:,[0,2,1]] * [1,-1,1] * .024532277137041092
    p += [0,1.68710048,.13345269]
    uv = points('TEXCOORD_0',2)
    tree = cKDTree(np.hstack((p,uv)))
    src = np.array(base['xyz'])[:,[0,2,1]]*[1,1,-1]
    tex = np.array(base['uv'])
    img = Image.open(io.BytesIO(view(meta['images'][0]['bufferView']))).convert('RGB')
    img = img.resize((1024,1024),Image.Resampling.LANCZOS)
    Path('app/src/main/assets/onizaki.rgba').write_bytes(img.convert('RGBA').tobytes())
    mapping,entries,polys={},[],[]
    maxerr = 0.
    for f in base['faces']:
        out = []
        for v,j in f:
            delta,idx = tree.query(np.r_[src[v],tex[j]])
            maxerr=max(maxerr,delta)
            if delta>1.e-5: raise ValueError((idx,v,delta))
            key=(v,idx)
            if key not in mapping:
                mapping[key]=len(entries)
                entries.append(idx)
            out.append(mapping[key])
        polys.append(out)
    print(len(entries),'vertices,',len(polys),'faces. Max position/UV error',maxerr)
    with open('native/atelier/onizaki_data.hpp','w') as out:
        out.write('// David Onizaki, CC BY 4.0. Adapted with tools/import_face25.py. See docs/personajes25.md.\n')
        out.write('#pragma once\nnamespace atelier::onizaki {\nconstexpr int points[][6]={\n')
        for idx in entries:
            x,y,z=p[idx]
            u,v=uv[idx]
            r,g,b=img.getpixel((int(u*1024),int(v*1024)))
            out.write('    {%d,%d,%d,%d,%d,0x%02x%02x%02x},\n'%(round(1e6*x),round(1e6*y),round(1e6*z),round(65535*u),round(65535*v),r,g,b))
        out.write('};\nconstexpr int faces[][4]={\n')
        for f in polys:
            out.write('    {'+','.join(map(str,f+[-1]*(4-len(f))))+'},\n')
        out.write('};\n}\n')

if __name__=='__main__':
    if '--' in sys.argv: topology()
    else: convert(*sys.argv[1:])
