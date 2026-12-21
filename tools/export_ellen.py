#!/usr/bin/env python3
"""Usage: python3 tools/export_ellen.py /path/to/ellen.glb

Blender 4.3.2 imports the supplied GLB, then a second process verifies Ellen.blend.
No remeshing, material replacement, pose edits or remote downloads.
"""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

SOURCE = "f36370051970c17afdbd1d79bc617991c19b06f2031a63e644282446cf8c3305"
CREDIT = "Créditos GLB.json"


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--output", type=Path,
                        default=Path(__file__).resolve().parents[1]/"build/v25/Ellen.blend")
    args = parser.parse_args()
    glb = args.source.resolve(strict=True)
    target = args.output.resolve()
    if target.suffix.lower() != ".blend":
        parser.error("Expected a .blend output")
    if hashlib.sha256(glb.read_bytes()).hexdigest() != SOURCE:
        parser.error("The file does not match the supplied Ellen GLB.")
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as folder:
        out = Path(folder)/target.name
        cmd = [os.getenv("BLENDER", "/usr/bin/blender"), "-b", "--factory-startup",
               "--disable-autoexec", "--python-exit-code", "1"]
        params = ["--python", Path(__file__).resolve(), "--", glb, out]
        subprocess.run(cmd + params + ["import"], check=True)
        subprocess.run(cmd + [out] + params + ["verify"], check=True)
        out.replace(target)
    print(target)


class Source:
    def __init__(self, path):
        data = Path(path).read_bytes()
        size = struct.unpack_from("<I", data, 12)[0]
        self.doc = json.loads(data[20:20+size])
        self.buffer = memoryview(data)[28+size:]

    def read(self, index):
        acc = self.doc["accessors"][index]
        view = self.doc["bufferViews"][acc["bufferView"]]
        offset = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        width = {"VEC2": 2, "VEC3": 3, "VEC4": 4, "SCALAR": 1, "MAT4": 16}[acc["type"]]
        dtype = np.dtype({5123: "<u2", 5125: "<u4", 5126: "<f4"}[acc["componentType"]])
        return np.ndarray((acc["count"], width), dtype=dtype, buffer=self.buffer, offset=offset,
                          strides=(view.get("byteStride", width*dtype.itemsize), dtype.itemsize))

    def image(self, index):
        view = self.doc["bufferViews"][self.doc["images"][index]["bufferView"]]
        start = view.get("byteOffset", 0)
        return self.buffer[start:start+view["byteLength"]]

    def pose(self):
        # Reconstruct GLB joint matrices independently of Blender's importer.
        world = {}
        def walk(index, parent):
            node = self.doc["nodes"][index]
            if "matrix" in node:
                local = Matrix(np.array(node["matrix"]).reshape(4, 4).T)
            else:
                x, y, z, w = node.get("rotation", [0, 0, 0, 1])
                local = Matrix.LocRotScale(Vector(node.get("translation", [0]*3)),
                                           Quaternion((w, x, y, z)), Vector(node.get("scale", [1]*3)))
            world[index] = parent @ local
            for child in node.get("children", []):
                walk(child, world[index])
        for root in self.doc["scenes"][0]["nodes"]:
            walk(root, Matrix.Identity(4))
        skin = self.doc["skins"][0]
        inv = self.read(skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1)
        return np.array([world[i] for i in skin["joints"]]) @ inv


def create(src, path, target):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    # The source contains a 100x FBX parent transform. Inferring an alternative
    # bind pose from the inverse binds displaces the eyes in Blender 4.3.
    bpy.ops.import_scene.gltf(filepath=path, merge_vertices=False, import_pack_images=True,
                              import_shading="NORMALS", disable_bone_shape=True,
                              guess_original_bind_pose=False, bone_heuristic="BLENDER")
    bpy.data.texts.new(CREDIT).write(json.dumps(src.doc["asset"]["extras"], ensure_ascii=False, indent=2))
    # Use the original texture and shader nodes. Change only the solid preview.
    for mat in bpy.data.materials:
        for node in mat.node_tree.nodes:
            if node.type == "TEX_IMAGE":
                mat.node_tree.nodes.active = node
    bpy.ops.object.select_all(action="DESELECT")
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            space = area.spaces.active
            space.overlay.show_overlays = False
            space.shading.color_type = "TEXTURE"
            space.shading.light = "FLAT"
            view = space.region_3d
            view.view_location = (0, 0, 31.8)
            view.view_distance = 92.
            view.view_rotation = Quaternion((1, 0, 0), math.pi/2)
            view.view_perspective = "ORTHO"
    bpy.ops.wm.save_as_mainfile(filepath=target, compress=True)


def verify_material(src, index, mesh):
    ref = src.doc["materials"][index]
    pbr = ref["pbrMetallicRoughness"]
    assert len(mesh.materials) == 1 and mesh.materials[0].name == ref["name"]
    mat = mesh.materials[0]
    assert mat.use_backface_culling != ref["doubleSided"]
    shader = next(node for node in mat.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
    for socket, key in (("Roughness", "roughnessFactor"), ("Metallic", "metallicFactor")):
        assert abs(shader.inputs[socket].default_value-pbr[key]) < 1.e-6
    color = shader.inputs["Base Color"]
    if "baseColorTexture" in pbr:
        image = color.links[0].from_node.image
        png = src.doc["textures"][pbr["baseColorTexture"]["index"]]["source"]
        assert image.packed_file and image.packed_file.data == src.image(png)
    else:
        assert not color.is_linked
        np.testing.assert_allclose(color.default_value[:], pbr.get("baseColorFactor", [1]*4), atol=1.e-6)


def verify(src):
    doc = src.doc
    assert __debug__, "Run Blender without Python optimizations"
    assert json.loads(bpy.data.texts[CREDIT].as_string()) == doc["asset"]["extras"]
    assert len(bpy.data.images) == len(doc["images"]) == 3
    assert len(bpy.data.materials) == len(doc["materials"]) == 6
    assert len(bpy.data.meshes) == len(doc["meshes"]) == 6
    rigs = [obj for obj in bpy.context.scene.objects if obj.type == "ARMATURE"]
    assert len(rigs) == 1
    bones = rigs[0].data.bones
    ids = doc["skins"][0]["joints"]
    names = [doc["nodes"][i]["name"] for i in ids]
    assert len(bones) == len(ids) == 263 and set(bones.keys()) == set(names)
    for i, name in zip(ids, names):
        children = {doc["nodes"][j]["name"] for j in doc["nodes"][i].get("children", []) if j in ids}
        assert children == {b.name for b in bones[name].children}
    matrices = src.pose()
    graph = bpy.context.evaluated_depsgraph_get()
    count = tris = 0
    for node in doc["nodes"]:
        if "mesh" not in node:
            continue
        ob = bpy.data.objects[node["name"]]
        assert any(m.type == "ARMATURE" and m.object == rigs[0] for m in ob.modifiers)
        mesh = ob.data
        source = doc["meshes"][node["mesh"]]
        assert mesh.name == source["name"] and len(source["primitives"]) == 1
        prim = source["primitives"][0]
        attr = {k: src.read(i) for k, i in prim["attributes"].items()}
        verify_material(src, prim["material"], mesh)
        positions, weights, joints = (attr[k] for k in ("POSITION", "WEIGHTS_0", "JOINTS_0"))
        assert len(mesh.vertices) == len(positions) and list(ob.vertex_groups.keys()) == names
        for i, v in enumerate(mesh.vertices):
            expected = {j: w for j, w in zip(joints[i], weights[i]) if w > 0.}
            actual = {g.group: g.weight for g in v.groups}
            assert actual.keys() == expected.keys()
            assert all(abs(expected[j]-w) < 1.e-6 for j, w in actual.items())
        indices = src.read(prim["indices"]).ravel()
        assert len(indices) == len(mesh.loops) == 3*len(mesh.polygons)
        assert all(p.loop_total == 3 for p in mesh.polygons)
        loops = np.empty(len(indices), dtype=np.int32)
        mesh.loops.foreach_get("vertex_index", loops)
        np.testing.assert_array_equal(loops, indices)
        uv = np.empty((len(indices), 2), dtype=np.float32)
        mesh.uv_layers[0].uv.foreach_get("vector", uv.ravel())
        original = attr["TEXCOORD_0"][indices]
        original[:, 1] = 1.-original[:, 1]
        np.testing.assert_allclose(uv, original, rtol=0, atol=1.e-7)
        # Evaluate skinning using GLB weights and compare the actual Blender pose.
        skin = np.sum(matrices[joints]*weights[:, :, None, None], axis=1)
        homogeneous = np.column_stack([positions, np.ones(len(positions))])
        target = np.einsum("ijk,ik->ij", skin, homogeneous)[:, [0, 2, 1]] * [1, -1, 1]
        evaluated = ob.evaluated_get(graph)
        posed = np.array([evaluated.matrix_world @ v.co for v in evaluated.data.vertices])
        np.testing.assert_allclose(posed, target, rtol=0, atol=5.e-5)
        count += len(mesh.vertices)
        tris += len(mesh.polygons)
        print(mesh.name, len(mesh.vertices), len(mesh.polygons), "pose error", np.max(abs(posed-target)))
    assert (count, tris) == (43101, 35350)
    print("Verified 6 meshes, 43101 vertices, 35350 triangles, indices, UVs, 263 bones, weights, "
          "pose, 6 materials, 3 packed PNGs and credits.")


if __name__ == "__main__":
    if "--" not in sys.argv:
        run()
    else:
        import bpy
        import numpy as np
        from mathutils import Matrix, Quaternion, Vector
        path, result, mode = sys.argv[sys.argv.index("--")+1:]
        if mode == "import":
            create(Source(path), path, result)
        elif mode == "verify":
            verify(Source(path))
        else:
            raise ValueError(mode)
