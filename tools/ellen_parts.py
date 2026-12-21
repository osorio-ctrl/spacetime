#!/usr/bin/env python3
"""Generate independent triangle visibility labels without modifying the supplied mesh.

Run python3 tools/ellen_parts.py [ellen.bin | ellen.glb]. Requires NumPy and SciPy.
Ellen Joe model by Someone, CC BY 4.0 as declared by its uploader.
See app/src/main/assets/ellen-LICENSE.txt for the source and attribution.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

ROOT = Path(__file__).resolve().parents[1]
ELL2 = '904269b43c44833d728683651b6a9447416c8634490ae6c7390c7c38bdf66bc4'
GLB = 'f36370051970c17afdbd1d79bc617991c19b06f2031a63e644282446cf8c3305'
HIDE, TAIL, KEEP, LEGS, SHOES, ARMS = range(6)


def primitives(data):
    """Read render positions, texture coordinates and local triangle indices."""
    if data.startswith(b'ELL2'):
        offset = 4 + 263 * 16
        for _ in range(6):
            count, indices = struct.unpack_from('<II', data, offset)
            offset += 8
            pos = np.frombuffer(data, '<f4', count*3, offset).reshape(-1, 3)
            uv = np.frombuffer(data, '<f4', count*2, offset+24*count).reshape(-1, 2)
            offset += 56*count
            yield pos, uv, np.frombuffer(data, '<u4', indices, offset).reshape(-1, 3)
            offset += indices*4
        assert offset == len(data)
    else:
        length = struct.unpack_from('<I', data, 12)[0]
        doc = json.loads(data[20:20+length])

        def read(i, width, dtype):
            a = doc['accessors'][i]
            view = doc['bufferViews'][a['bufferView']]
            start = 28+length+view.get('byteOffset', 0)+a.get('byteOffset', 0)
            assert view.get('byteStride', width*4) == width*4
            return np.frombuffer(data, dtype, a['count']*width, start).reshape(-1, width)

        for i, m in enumerate(doc['meshes']):
            primitive, = m['primitives']
            assert primitive['material'] == i
            attrs = primitive['attributes']
            yield (read(attrs['POSITION'], 3, '<f4'), read(attrs['TEXCOORD_0'], 2, '<f4'),
                   read(primitive['indices'], 1, '<u4').reshape(-1, 3))


def islands(p, faces, uv=None):
    """Virtual adjacency only. Geometry is never welded or reordered.

    Resolve split normals by comparing positions within 10 micrometre bins.
    Adding UV bins also keeps clothing seams separate from adjoining surfaces.
    """
    key = p if uv is None else np.column_stack((p, uv))
    vertex = np.unique(np.rint(key * 1.e5), axis=0, return_inverse=True)[1].ravel()
    tri = vertex[faces]
    start = tri.reshape(-1)
    end = np.roll(tri, -1, axis=1).reshape(-1)
    graph = coo_matrix((np.ones(len(start)), (start, end)), shape=(vertex.max()+1,)*2)
    _, membership = connected_components(graph, directed=False)
    for k in np.unique(membership[tri[:, 0]]):
        members = np.flatnonzero(membership[tri[:, 0]] == k)
        yield members, p[faces[members], 1]


def classify(i, p, uv, faces):
    label = np.full(len(faces), HIDE, dtype=np.uint8)
    if i < 3:  # face, eye screens, pupil highlights
        label[:] = KEEP
    if i == 3:
        # Only two continuous hair shells reach the temple and the crown.
        # This excludes the headband, its spikes, the frill and the ear studs.
        for members, y in islands(p, faces):
            if 1.37 < y.min() < 1.45 and y.max() > 1.55:
                label[members] = KEEP
        # Shoes and stockings meet at the same positions but have separate UVs.
        for members, y in islands(p, faces, uv):
            if y.max() < .13:
                label[members] = SHOES
            elif y.min() < .1 and y.max() > .80:
                # Retain the last complete high-thigh section inside the skirt.
                # Leave the original hip garment hidden.
                label[members[y.max(axis=1) <= .853]] = LEGS
    if i == 4:
        for members, _ in islands(p, faces):
            if p[faces[members], 2].min() < -1.:  # the tail extends 1.345 m back
                label[members] = TAIL
    if i == 5:
        # Skin spans the hands, arms, neck and ears. The UV seam at the
        # wrist follows the slanted cuff rather than an arbitrary flat cut.
        label[:] = KEEP
        for members, y in islands(p, faces, uv):
            if y.min() > .98 and y.max() < 1.28 and y.max() > 1.08:
                label[members] = ARMS
    return label


def generate(path):
    data = path.read_bytes()
    if sha256(data).hexdigest() not in (ELL2, GLB):
        raise ValueError('Unexpected model or index order')
    vectors = []
    for i, (positions, uv, faces) in enumerate(primitives(data)):
        p = (positions + [0., .556924, 0.])*.026
        labels = classify(i, p, uv, faces)
        vectors.append(labels)
        for label in np.unique(labels):
            y = p[faces[labels == label], 1]
            print(f'material={20+i} part={label} triangles={len(y)} y=[{y.min():.5f}, {y.max():.5f}]')
    all_parts = np.concatenate(vectors)
    assert len(all_parts) == 35350
    assert np.array_equal(np.flatnonzero(all_parts == TAIL), np.arange(15148, 16720))
    assert np.count_nonzero(all_parts == ARMS) == 572
    assert np.count_nonzero(all_parts == KEEP) == 3474 + 3285 + 52 + 3596 - 572
    starts = np.r_[0, np.flatnonzero(np.diff(all_parts)) + 1]
    stops = np.r_[starts[1:], len(all_parts)]
    assert np.array_equal(np.repeat(all_parts[starts], stops-starts), all_parts)
    ranges = '\n'.join(f'        {{{b}, {all_parts[a]}}},' for a, b in zip(starts, stops))
    return '''// Generated by tools/ellen_parts.py. See assets/ellen-LICENSE.txt.
#pragma once
#include <cstddef>
#include <cstdint>

namespace atelier::parts {
// Global zero-based GLB triangle, before filtering. 0 outfit/accessories,
// 1 tail, 2 original texture (head/hair/neck/hands), 3 legs, 4 shoes, 5 arms.
inline int part(std::size_t triangle) {
    struct Range { std::uint16_t end; std::uint8_t label; };
    static constexpr Range ranges[] = {
''' + ranges + '''
    };
    if(triangle>=35350)return 0;
    std::size_t lo=0,hi=sizeof(ranges)/sizeof(ranges[0]);
    while(lo<hi){
        const auto mid=lo+(hi-lo)/2;
        if(triangle<ranges[mid].end)hi=mid;
        else lo=mid+1;
    }
    return ranges[lo].label;
}
} // namespace atelier::parts
'''


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, nargs='?', default=ROOT/'app/src/main/assets/ellen.bin')
    parser.add_argument('--output', type=Path, default=ROOT/'native/atelier/ellen_parts.hpp')
    args = parser.parse_args()
    args.output.write_text(generate(args.source))
