#!/usr/bin/env python3
"""Create five editable Blender collections from Ellen.blend and the APK's ST26 data.

Run python3 tools/export_looks.py after export_ellen.py and the clothes generator.
The original GLB surfaces are hidden with a reversible Geometry Nodes modifier.
"""
import argparse
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
NAMES = ('Gato estelar', 'Cuentos del bosque', 'Monarca', 'Roble', 'Hojas de otoño')
MESHES = ('face_Ellen_Face_0', 'face_screen_0', 'face_eyescreen_0',
          'body_Ellen_Body_2_0', 'body_Ellen_Body_1_0', 'body_skin_0')
VERTS = (2495, 48, 50, 7043, 31099, 2366)
OUT = ROOT/'build/v25'


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, default=OUT/'Ellen.blend')
    parser.add_argument('--looks', type=Path, default=ROOT/'app/src/main/assets/looks.bin')
    parser.add_argument('--output', type=Path, default=OUT/'Ellen-Atuendos.blend')
    args = parser.parse_args()
    base, pattern, target = args.base.resolve(), args.looks.resolve(), args.output.resolve()
    if base == target or target.suffix.lower() != '.blend':
        parser.error('Save as a separate .blend')
    if not base.exists() or not pattern.exists():
        parser.error('Missing Ellen.blend or looks.bin')
    target.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as d:
        tmp = Path(d)/target.name
        app = [os.getenv('BLENDER', '/usr/bin/blender'), '-b', '--factory-startup',
               '--disable-autoexec', '--python-exit-code', '1']
        # Use the same weight function as Android, including future tailoring changes.
        cpp, exe, table = Path(d)/'read.cpp', Path(d)/'read', Path(d)/'weights.bin'
        cpp.write_text(READER)
        subprocess.run([os.getenv('CXX', 'g++'), '-std=c++20', '-I', ROOT/'native',
                        cpp, '-o', exe], check=True)
        with pattern.open('rb') as inp, table.open('wb') as output:
            subprocess.run([exe], stdin=inp, stdout=output, check=True)
        params = ['--python', Path(__file__).resolve(), '--', pattern, table, tmp]
        subprocess.run(app + [base] + params + ['build'], check=True)
        subprocess.run(app + [tmp] + params + ['test'], check=True)
        tmp.replace(target)
    print(target)


READER = r'''
#include "atelier/garments.hpp"
#include <iostream>
#include <iterator>
int main(){
    std::istreambuf_iterator<char> start(std::cin), end;
    atelier::Wardrobe26 wardrobe;
    wardrobe.load(std::vector<uint8_t>(start,end));
    for(const auto& item:wardrobe.clothes)for(const auto& v:item.points){
        const float w[3] = {float(v.a), float(v.b), v.blend};
        std::cout.write(reinterpret_cast<const char*>(w),sizeof(w));
    }
}
'''


def garments(path, table):
    groups = np.fromfile(table, dtype=np.float32).reshape(-1,3)
    index = 0
    raw = Path(path).read_bytes()
    if raw[:4] != b'ST26':
        raise ValueError('Expected ST26')
    row = np.dtype([('p', '<f4', 3), ('uv', '<u2', 2), ('rgb', '<u4'),
                    ('group', 'u1'), ('flex', 'u1'), ('padding', 'u1', 2)])
    offset = 4
    for _ in NAMES:
        n, q = struct.unpack_from('<II', raw, offset)
        offset += 8
        vertices = np.frombuffer(raw, row, n, offset)
        offset += n*row.itemsize
        faces = np.frombuffer(raw, '<u2', q*4, offset).reshape(-1, 4)
        offset += q*8
        if faces.max() >= n:
            raise ValueError('Invalid quad')
        yield vertices, faces, groups[index:index+n]
        index += n
    if offset != len(raw):
        raise ValueError('Unexpected file size')


def parts():
    header = (ROOT/'native/atelier/ellen_parts.hpp').read_text()
    table = re.findall(r'\{(\d+), (\d+)\},', header)
    ends, values = np.asarray(table, dtype=int).T
    assert ends[-1] == 35350 and np.all(np.diff(ends) > 0)
    return np.repeat(values, np.diff(np.r_[0, ends]))


def hide_modifier():
    tree = bpy.data.node_groups.new('Visibilidad del traje original', 'GeometryNodeTree')
    for key in ('INPUT', 'OUTPUT'):
        tree.interface.new_socket(name='Geometry', in_out=key, socket_type='NodeSocketGeometry')
    begin = tree.nodes.new('NodeGroupInput')
    begin.location = (-430, 30)
    attr = tree.nodes.new('GeometryNodeInputNamedAttribute')
    attr.data_type = 'BOOLEAN'
    attr.inputs['Name'].default_value = 'Ocultar'
    attr.location = (-440, -90)
    cut = tree.nodes.new('GeometryNodeDeleteGeometry')
    cut.domain = 'FACE'
    cut.mode = 'ONLY_FACE'
    finish = tree.nodes.new('NodeGroupOutput')
    finish.location = (240, 0)
    tree.links.new(begin.outputs['Geometry'], cut.inputs['Geometry'])
    tree.links.new(attr.outputs['Attribute'], cut.inputs['Selection'])
    tree.links.new(cut.outputs['Geometry'], finish.inputs['Geometry'])
    return tree


def rgb24(values):
    rgb = ((values[:, None] >> np.array([16, 8, 0])) & 255) / 255.
    return np.column_stack((rgb, np.ones(len(rgb)))).astype(np.float32)


def tint_material(name):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    tree = mat.node_tree
    bsdf = tree.nodes.get('Principled BSDF')
    bsdf.inputs['Roughness'].default_value = .79
    bsdf.inputs['Specular IOR Level'].default_value = .16
    rgb = tree.nodes.new('ShaderNodeVertexColor')
    rgb.layer_name = 'RGB'
    rgb.location = (-420, 300)
    tree.links.new(rgb.outputs['Color'], bsdf.inputs['Base Color'])
    return mat


def weights(row):
    a, b, t = row
    return {int(k): float(w) for k, w in ((a, 1.-float(t)), (b, t)) if w>0}


def fit(pattern):
    points = pattern['p'].astype(np.float64)/.026
    # Rig local (x,-y,-z) maps to world (x,-z,y) under the imported FBX root.
    points[:, 1] -= .556924
    points[:, 1:] *= -1.
    return points


def dress(collection, rig, source, material):
    v, faces, influences = source
    mesh = bpy.data.meshes.new('Patrón · ' + collection.name)
    mesh.from_pydata(fit(v).tolist(), [], faces.tolist())
    mesh.materials.append(material)
    mesh.polygons.foreach_set('use_smooth', np.ones(len(faces), dtype=bool))
    layer = mesh.uv_layers.new(name='UVMap', do_init=False)
    uv = np.asarray(v['uv'][faces.ravel()]/65535., dtype=np.float32)
    layer.uv.foreach_set('vector', uv.ravel())
    attr = mesh.color_attributes.new(name='RGB', type='BYTE_COLOR', domain='POINT')
    attr.data.foreach_set('color_srgb', rgb24(v['rgb']).ravel())
    for name, kind, data in [('Flex', 'FLOAT', (v['flex']/255.).astype(np.float32)),
                             ('Grupo', 'INT', v['group'].astype(np.int32))]:
        attribute = mesh.attributes.new(name, kind, 'POINT')
        attribute.data.foreach_set('value', data)
    mesh.update()
    ob = bpy.data.objects.new('Atuendo · ' + collection.name, mesh)
    collection.objects.link(ob)
    ob.parent = rig
    mod = ob.modifiers.new('Esqueleto', 'ARMATURE')
    mod.object = rig
    groups = [ob.vertex_groups.new(name=bone.name) for bone in rig.data.bones]
    for i, vertex in enumerate(influences):
        for group, w in weights(vertex).items():
            groups[group].add([i], w, 'REPLACE')
    return ob


def visible(labels, look):
    return np.isin(labels, (2, 3, 4, 5) if look == 2 else (2, 3, 4))


def dress_base(ob, labels, look, mask, legs):
    mesh = ob.data
    hidden = ~visible(labels, look)
    if hidden.any():
        face_mask = mesh.attributes.new('Ocultar', 'BOOLEAN', 'FACE')
        face_mask.data.foreach_set('value', hidden)
        mod = ob.modifiers.new('Ocultar atuendo y cola', 'NODES')
        mod.node_group = mask
    use = np.isin(labels, (3, 5))
    if use.any():
        mesh.materials.append(legs)
        mesh.polygons.foreach_set('material_index', use.astype(np.int32))
        color = np.full(len(mesh.vertices), 0x46201e if look == 4 else 0xffdecf, dtype=np.uint32)
        if look == 0:
            xyz = np.empty((len(mesh.vertices), 3), dtype=np.float32)
            mesh.vertices.foreach_get('co', xyz.ravel())
            color[(xyz[:, 0] < 0) & ((-xyz[:, 1]+.556924)*.026 < .624)] = 0x282634
        attr = mesh.color_attributes.new(name='RGB', type='BYTE_COLOR', domain='POINT')
        attr.data.foreach_set('color_srgb', rgb24(color).ravel())
    mesh.update()


def build(patterns, target):
    scene = bpy.context.scene
    originals = list(scene.objects)
    template = {obj.data.name: obj for obj in originals if obj.type == 'MESH'}
    labels = parts()
    mask = hide_modifier()
    cloth = tint_material('Tejidos · color por vértice')
    legs = tint_material('Piel y medias')
    for look, (name, pattern) in enumerate(zip(NAMES, patterns)):
        collection = bpy.data.collections.new(name)
        scene.collection.children.link(collection)
        copies = {}
        for obj in originals:
            clone = obj.copy()
            if obj.data:
                clone.data = obj.data.copy()
            clone.name = f'{name} · {obj.name}'
            collection.objects.link(clone)
            copies[obj] = clone
        for obj, clone in copies.items():
            if obj.parent:
                clone.parent = copies[obj.parent]
            else:
                clone.location.x += (look-2)*44
            for m in clone.modifiers:
                if m.type == 'ARMATURE':
                    m.object = copies[m.object]
        attached = copies[template[MESHES[0]]].parent
        offset = 0
        for j, key in enumerate(MESHES):
            ob = copies[template[key]]
            ob['EllenMesh'] = j
            end = offset + len(ob.data.polygons)
            dress_base(ob, labels[offset:end], look, mask, legs)
            offset = end
        assert offset == len(labels)
        dress(collection, attached, pattern, cloth)
    for obj in originals:
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.data.texts.new('Vestuario.txt').write(
        'SPACETIME · Cinco variantes sobre la malla acreditada en Créditos GLB.json.\n'
        'Cada colección contiene una copia del rig y una prenda de cuadriláteros.\n'
        'El modificador Ocultar atuendo y cola conserva los triángulos originales.\n'
        'RGB es el color de la prenda. Grupo y Flex son parámetros de la simulación móvil.\n'
        'Las animaciones y la dinámica de las telas no están horneadas en este archivo.\n')
    scene.view_settings.view_transform = 'Standard'
    for area in bpy.context.screen.areas:
        if area.type == 'VIEW_3D':
            space = area.spaces.active
            space.overlay.show_overlays = False
            space.shading.type = 'MATERIAL'
            space.shading.studiolight_background_alpha = 0.
            space.region_3d.view_distance = 178.
            space.region_3d.view_location = (0., 0., 31.)
            space.region_3d.view_perspective = 'ORTHO'
    bpy.ops.wm.save_as_mainfile(filepath=target, compress=True)


def test(patterns):
    assert __debug__
    graph = bpy.context.evaluated_depsgraph_get()
    labels = parts()
    for look, (name, pattern) in enumerate(zip(NAMES, patterns)):
        v, faces, influences = pattern
        objects = bpy.data.collections[name].objects
        rig, = [obj for obj in objects if obj.type == 'ARMATURE']
        assert len(rig.data.bones) == 263
        bodies = sorted((obj for obj in objects if 'EllenMesh' in obj), key=lambda obj: obj['EllenMesh'])
        assert tuple(len(b.data.vertices) for b in bodies) == VERTS
        assert sum(len(b.data.polygons) for b in bodies) == 35350
        active = sum(len(b.evaluated_get(graph).data.polygons) for b in bodies)
        assert active == visible(labels, look).sum()
        outfit = objects['Atuendo · '+name]
        for ob in bodies + [outfit]:
            assert ob.parent == rig and any(m.type == 'ARMATURE' and m.object == rig for m in ob.modifiers)
        mesh = outfit.data
        assert len(mesh.vertices) == len(v) and len(mesh.polygons) == len(faces)
        assert all(p.loop_total == 4 for p in mesh.polygons)
        loops = np.empty(len(mesh.loops), dtype=np.int32)
        mesh.loops.foreach_get('vertex_index', loops)
        np.testing.assert_array_equal(loops, faces.ravel())
        col = np.empty((len(v), 4), dtype=np.float32)
        mesh.color_attributes['RGB'].data.foreach_get('color_srgb', col.ravel())
        np.testing.assert_allclose(col, rgb24(v['rgb']), atol=.5/255)
        uv = np.empty((len(mesh.loops),2), dtype=np.float32)
        mesh.uv_layers['UVMap'].uv.foreach_get('vector', uv.ravel())
        np.testing.assert_allclose(uv, v['uv'][loops]/65535., atol=1.e-6)
        xyz = np.empty((len(v),3), dtype=np.float32)
        outfit.evaluated_get(graph).data.vertices.foreach_get('co', xyz.ravel())
        np.testing.assert_allclose(xyz, fit(v), atol=1.e-4)
        assert list(outfit.vertex_groups.keys()) == list(bodies[0].vertex_groups.keys())
        for point, w in zip(mesh.vertices, influences):
            got = {g.group: g.weight for g in point.groups}
            expected = weights(w)
            assert got.keys() == expected.keys()
            assert all(abs(expected[k]-got[k]) < 1.e-6 for k in got)
        print(name, len(v), 'vertices,', len(faces), 'quads,', active, 'visible base triangles, verified')


if __name__ == '__main__':
    if '--' not in sys.argv:
        run()
    else:
        import bpy
        import numpy as np
        path, table, target, action = sys.argv[sys.argv.index('--')+1:]
        patterns = list(garments(path, table))
        if action == 'build':
            build(patterns, target)
        elif action == 'test':
            test(patterns)
        else:
            raise ValueError(action)
