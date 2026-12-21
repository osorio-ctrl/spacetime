#!/usr/bin/env python3
"""Lossless repacking of the supplied GLB. Keep each primitive's index stream local."""
from pathlib import Path
from scipy.spatial.transform import Rotation
from PIL import Image
import numpy as np
import struct, sys, json, io, hashlib, zlib

root = Path(__file__).resolve().parents[1] / 'app/src/main/assets'
source = Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(source).hexdigest() == 'f36370051970c17afdbd1d79bc617991c19b06f2031a63e644282446cf8c3305'
size = struct.unpack_from('<I', source, 12)[0]
doc = json.loads(source[20:20+size])
blob = source[28+size:]

def data(i):
    v = doc['bufferViews'][i]
    start = v.get('byteOffset',0)
    return blob[start:start+v['byteLength']]

def array(i):
    a = doc['accessors'][i]
    n = {'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
    typ = {5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]
    stride = n*np.dtype(typ).itemsize
    assert doc['bufferViews'][a['bufferView']].get('byteStride',stride)==stride
    return np.frombuffer(data(a['bufferView']),typ,n*a['count'],a.get('byteOffset',0)).reshape(-1,n)

# Recover world pivots even for helper nodes with identity inverse-bind matrices.
skin = doc['skins'][0]
nodes = skin['joints']
pivots = {}
def visit(i,parent,previous):
    node = doc['nodes'][i]
    if 'matrix' in node:
        local = np.array(node['matrix']).reshape(4,4).T
    else:
        local = np.eye(4)
        local[:3,:3] = Rotation.from_quat(node.get('rotation',[0,0,0,1])).as_matrix() @ np.diag(node.get('scale',[1,1,1]))
        local[:3,3] = node.get('translation',[0,0,0])
    world = parent @ local
    if i in nodes:
        k = nodes.index(i)
        assert previous < k
        pivots[k] = struct.pack('<i3f',previous,*world[:3,3])
        previous = k
    for c in node.get('children',[]):
        visit(c,world,previous)
visit(0,np.eye(4),-1)
out = bytearray(b'ELL2')
for k in range(263):
    out += pivots[k]
# Keep all attributes as their original bytes, including authored split normals.
for i,m in enumerate(doc['meshes']):
    p, = m['primitives']
    assert p.get('mode',4)==4 and p['material']==i
    attrs = [array(p['attributes'][a]) for a in ('POSITION','NORMAL','TEXCOORD_0','JOINTS_0','WEIGHTS_0')]
    indices = array(p['indices'])
    n = len(attrs[0])
    assert all(len(a)==n for a in attrs) and indices.max()<n
    assert attrs[3].max()<263 and np.allclose(attrs[4].sum(axis=1),1,atol=1e-5)
    out += struct.pack('<II',n,len(indices))
    for a in attrs+[indices]:
        out += a.tobytes()
    print(m['name'], n, len(indices)//3, hashlib.sha256(indices.tobytes()).hexdigest())
(root/'ellen.bin').write_bytes(out)
atlas = Image.new('RGBA',(4096,4096))
for i,im in enumerate(doc['images']):
    tex = Image.open(io.BytesIO(data(im['bufferView'])))
    assert tex.size==(2048,2048) and tex.mode=='RGB'
    atlas.paste(tex,(2048*(i%2),2048*(i//2)))
(root/'ellen.rgba.z').write_bytes(zlib.compress(atlas.tobytes(),6))
meta=doc['asset']['extras']
(root/'ellen-LICENSE.txt').write_text('\n'.join(meta[k] for k in ('title','author','source','license'))+
    '\nEllen Joe · Zenless Zone Zero · HoYoverse. License as declared by the uploader.\nSPACETIME adaptation: original topology, attributes and textures repacked for Vulkan, skeletal poses and lighting.\n')
