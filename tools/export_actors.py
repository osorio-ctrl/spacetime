#!/usr/bin/env python3
"""Run with python3. Blender's separate import and audit processes call this file too."""
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile

MATERIALS = "Skin Face Hair Ink Sclera Iris Glint Lip Cloth Trim Leather Metal Sole Nail Ear Blush Onizaki".split()


def run():
    root = Path(__file__).resolve().parents[1]
    target = root / "build/v25/Personajes.blend"
    target.parent.mkdir(parents=True, exist_ok=True)
    # Do not replace the previous export until a fresh Blender process verifies it.
    with tempfile.TemporaryDirectory(dir=target.parent) as scratch:
        work = Path(scratch)
        exe, data, result = work / "export", work / "actors.json", work / target.name
        subprocess.run([os.getenv("CXX", "g++"), "-std=c++20", "-Inative",
                        "tools/export_actors.cpp", "-o", exe], cwd=root, check=True)
        with data.open("wb") as stream:
            subprocess.run([exe], stdout=stream, check=True)
        blender = [os.getenv("BLENDER", "/usr/bin/blender"), "-b", "--factory-startup",
                   "--disable-autoexec", "--python-exit-code", "1"]
        args = ["--python", Path(__file__).resolve(), "--", data, result]
        subprocess.run(blender + args + ["create"], check=True)
        subprocess.run(blender + [result] + args + ["check"], check=True)
        result.replace(target)
    print(target)


def weights(v):
    a, b, t = v[7:10]
    if a == b:
        return {a: 1.0}
    return {j: x for j, x in ((a, 1-t), (b, t)) if x > 0}


def tint(v):
    return tuple(((v[5] >> shift) & 255) / 255 for shift in (16, 8, 0)) + (1.,)


def preview(v):
    # The game draws the pupil and catchlight in model.frag, not as geometry.
    # Approximate these at existing iris vertices. Keep the untouched RGB layer too.
    if MATERIALS[v[6]] != "Iris":
        return tint(v)
    x, y = 2*v[3]-1, 2*v[4]-1
    r = math.hypot(x, y)
    def ramp(x):
        t = min(1., max(0., x))
        return t*t*(3-2*t)
    blend = ramp((math.hypot(x, y-.06)-.27)/.18) * ramp((1.08-r)/.31)
    gloss = math.exp(-((x+.43)/.12)**2-((y-.32)/.12)**2)
    hue = (.69-.27*y, .52-.24*y, .34-.15*y)
    return tuple(min(1., .145+blend*(c-.145)+gloss) for c in hue) + (1.,)


def material(name):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    graph = mat.node_tree
    color = graph.nodes.new("ShaderNodeVertexColor")
    color.layer_name = "Vista"
    color.location = (-520, 280)
    graph.links.new(color.outputs["Color"], graph.nodes.get("Principled BSDF").inputs["Base Color"])
    if name == "Onizaki":
        import numpy as np
        assets = Path(__file__).resolve().parents[1] / "app/src/main/assets"
        bpy.data.texts.new("Attribution").write((assets / "onizaki-LICENSE.txt").read_text())
        image = bpy.data.images.new("David Onizaki · CC BY 4.0", 1024, 1024, alpha=True)
        rgba = np.fromfile(assets / "onizaki.rgba", dtype=np.uint8).astype(np.float32) / 255
        # The original Blender UVs correspond to row zero of the GLB at v=0.
        image.pixels.foreach_set(rgba)
        image.pack()
        tex = graph.nodes.new("ShaderNodeTexImage")
        tex.image = image
        tex.location = (-520, -80)
        graph.links.new(tex.outputs["Color"], graph.nodes.get("Principled BSDF").inputs["Base Color"])
    return mat


def skeleton(collection, actor, x):
    rig = bpy.data.armatures.new("Huesos " + actor["name"])
    obj = bpy.data.objects.new("Rig " + actor["name"], rig)
    collection.objects.link(obj)
    obj.location.x = x
    rig.display_type = "STICK"
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.mode_set(mode="EDIT")
    bones = actor["bones"]
    for j, (name, parent, *point) in enumerate(bones):
        bone = rig.edit_bones.new(name)
        bone.head = point
        if parent >= 0:
            bone.parent = rig.edit_bones[bones[parent][0]]
        # Rig::bind supplies joint pivots only. The next pivot defines the shaft.
        child = next((b for b in bones if b[1] == j), None)
        if child:
            bone.tail = child[2:]
        else:
            delta = {"Head": (0, 0, .19), "Hand": (.018 if name.endswith(".R") else -.018, -.019, -.17),
                     "Toe": (0, -.078, -.008)}[name.split(".")[0]]
            bone.tail = Vector(point) + Vector(delta)
    bpy.ops.object.mode_set(mode="OBJECT")
    return obj


def create_actor(actor, x, slots):
    name = actor["name"]
    collection = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(collection)
    rig = skeleton(collection, actor, x)
    vertices, faces = actor["vertices"], actor["faces"]
    mesh = bpy.data.meshes.new("Malla " + name)
    mesh.from_pydata([v[:3] for v in vertices], [], faces)
    if mesh.validate(verbose=True):
        raise RuntimeError(f"Topology changed while loading {name}")
    for mat in slots:
        mesh.materials.append(mat)
    for poly in mesh.polygons:
        poly.use_smooth = True
        poly.material_index = vertices[poly.vertices[0]][6]
    uv = mesh.uv_layers.new(name="UVMap", do_init=False)
    for loop in mesh.loops:
        uv.uv[loop.index].vector = vertices[loop.vertex_index][3:5]
    for layer, color in (("RGB", tint), ("Vista", preview)):
        attr = mesh.color_attributes.new(name=layer, type="BYTE_COLOR", domain="POINT")
        for item, v in zip(attr.data, vertices):
            item.color_srgb = color(v)
    mesh.color_attributes.active_color_index = 1
    mesh.color_attributes.render_color_index = 1
    flex = mesh.attributes.new(name="Flex", type="FLOAT", domain="POINT")
    flex.data.foreach_set("value", [v[10] for v in vertices])
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    collection.objects.link(obj)
    obj.parent = rig
    modifier = obj.modifiers.new(name="Articulación", type="ARMATURE")
    modifier.object = rig
    groups = [obj.vertex_groups.new(name=b[0]) for b in actor["bones"]]
    for i, v in enumerate(vertices):
        for j, w in weights(v).items():
            groups[j].add([i], w, "REPLACE")


def create(actors, target):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    slots = [material(name) for name in MATERIALS]
    for actor, x in zip(actors, (-.451, .451)):
        create_actor(actor, x, slots)
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.view_settings.view_transform = "Standard"
    scene.view_settings.exposure = .68
    scene.world = bpy.data.worlds.new("Estudio")
    scene.world.color = (.26, .29, .35)
    def shade(shading):
        shading.color_type = "VERTEX"
        shading.light = "STUDIO"
        shading.show_specular_highlight = False
    shade(scene.display.shading)
    camera = bpy.data.objects.new("Frente", bpy.data.cameras.new("Frente"))
    scene.collection.objects.link(camera)
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 2.05
    camera.location = (0, -5, .86)
    camera.rotation_euler = (math.pi/2, 0, 0)
    scene.camera = camera
    scene.render.resolution_x = scene.render.resolution_y = 1500
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            space = area.spaces.active
            space.overlay.show_overlays = False
            shade(space.shading)
            view = space.region_3d
            view.view_rotation = camera.rotation_euler.to_quaternion()
            view.view_location = (0, 0, .86)
            view.view_distance = 2.35
            view.view_perspective = "ORTHO"
    bpy.context.view_layer.objects.active = None
    bpy.ops.wm.save_as_mainfile(filepath=target, compress=True)


def verify(actor):
    assert bpy.data.images["David Onizaki · CC BY 4.0"].packed_file
    obj = bpy.data.objects[actor["name"]]
    mesh = obj.data
    rig = obj.parent
    assert obj.modifiers[0].object == rig and rig.type == "ARMATURE"
    vertices, bones = actor["vertices"], actor["bones"]
    assert len(rig.data.bones) == len(obj.vertex_groups) == len(bones)
    for name, parent, *p in bones:
        b = rig.data.bones[name]
        assert (b.head_local - Vector(p)).length < 1e-6
        assert (b.parent.name if b.parent else None) == (bones[parent][0] if parent >= 0 else None)
    assert len(vertices) == len(mesh.vertices)
    assert len(mesh.polygons) == len(actor["faces"]) == actor["quads"] + actor["triangles"]
    assert sum(len(p.vertices) == 4 for p in mesh.polygons) == actor["quads"]
    for p, face in zip(mesh.polygons, actor["faces"]):
        assert list(p.vertices) == face
        assert all(p.material_index == vertices[i][6] for i in face)
    uv = mesh.uv_layers["UVMap"].uv
    for loop in mesh.loops:
        assert (uv[loop.index].vector - Vector(vertices[loop.vertex_index][3:5])).length < 1e-6
    rgb = mesh.color_attributes["RGB"].data
    assert mesh.color_attributes.active_color.name == "Vista"
    for point, v in zip(mesh.vertices, vertices):
        assert (point.co - Vector(v[:3])).length < 1e-6
        assert max(abs(a-b) for a, b in zip(rgb[point.index].color_srgb, tint(v))) < .5/255
        actual = {obj.vertex_groups[g.group].name: g.weight for g in point.groups}
        expected = {bones[k][0]: w for k, w in weights(v).items()}
        assert actual.keys() == expected.keys()
        assert abs(sum(actual.values())-1.) < 1e-6
        assert all(abs(actual[k]-w) < 1e-6 for k, w in expected.items())
    # Exercise the armature in this disposable verification process.
    hand = max((v.index for v in mesh.vertices
                if any(obj.vertex_groups[g.group].name == "Hand.R" and g.weight == 1 for g in v.groups)),
               key=lambda i: mesh.vertices[i].co.z * -1)
    arm = rig.pose.bones["Arm.R"]
    arm.rotation_mode = "XYZ"
    arm.rotation_euler.z = .32
    bpy.context.view_layer.update()
    moved = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.vertices[hand].co
    assert (moved - mesh.vertices[hand].co).length > .08
    print(f"{obj.name}: {len(vertices)} vertices, {actor['quads']} quads, {actor['triangles']} tris, "
          f"{len(bones)} bones. Topology, UV, RGB, bind pivots, weights, posed hand OK.")


if __name__ == "__main__":
    if "--" not in sys.argv:
        run()
    else:
        import bpy
        from mathutils import Vector
        source, target, mode = sys.argv[sys.argv.index("--")+1:]
        actors = json.loads(Path(source).read_text())
        if mode == "create":
            create(actors, target)
        elif mode == "check":
            assert len(actors) == 2 and __debug__
            for actor in actors:
                verify(actor)
        else:
            raise ValueError(mode)
