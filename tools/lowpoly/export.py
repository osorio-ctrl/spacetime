"""blender --background --factory-startup --python-exit-code 1 -P tools/lowpoly/export.py"""
import bpy
import json
import struct
import sys
from collections import defaultdict
from pathlib import Path
from mathutils import Quaternion

out=Path('build/v29').absolute()
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.view_settings.view_transform='Standard'
scene.world=bpy.data.worlds.new('Estudio')
scene.world.color=(.15,.17,.23)
mat=bpy.data.materials.new('Tinta plana')
mat.use_nodes=True
nodes=mat.node_tree.nodes
nodes.clear()
vc=nodes.new('ShaderNodeVertexColor')
vc.layer_name='Color'
emit=nodes.new('ShaderNodeEmission')
output=nodes.new('ShaderNodeOutputMaterial')
vc.location=(-430,0)
emit.location=(-180,0)
mat.node_tree.links.new(vc.outputs['Color'],emit.inputs['Color'])
mat.node_tree.links.new(emit.outputs[0],output.inputs['Surface'])

def write_glb(name,parts):
    # Explicit fan diagonals as in Vulkan. The editable file retains quads.
    buf=bytearray()
    views=[]
    access=[]
    def channel(data,kind,ctype,target):
        start=len(buf)
        for p in data:
            buf.extend(struct.pack('<'+('f' if ctype==5126 else 'H')*len(p),*p))
        views.append(dict(buffer=0,byteOffset=start,byteLength=len(buf)-start,target=target))
        buf.extend(b'\0'*(-len(buf)%4))
        item=dict(bufferView=len(views)-1,componentType=ctype,count=len(data),type=kind)
        if kind=='VEC3' and target==34962:
            values=list(zip(*data))
            item.update(min=list(map(min,values)),max=list(map(max,values)))
        access.append(item)
        return len(access)-1
    meshes=[]
    count=0
    for title,faces in parts.items():
        coords=[]
        colors=[]
        idx=[]
        unique={}
        for col,points in faces:
            face=[]
            for point in points:
                key=(*point,*col)
                if key not in unique:
                    unique[key]=len(coords)
                    coords.append(tuple(v*.001 for v in point))
                    colors.append(tuple((v/255/12.92 if v<=10 else ((v/255+.055)/1.055)**2.4) for v in col))
                face.append(unique[key])
            for j in range(2,len(face)):
                idx.extend([(face[0],),(face[j-1],),(face[j],)])
        assert max(idx)[0]<65535
        count+=len(idx)//3
        attrib=dict(POSITION=channel(coords,'VEC3',5126,34962),COLOR_0=channel(colors,'VEC3',5126,34962))
        meshes.append(dict(name=title,primitives=[dict(attributes=attrib,material=0,indices=channel(idx,'SCALAR',5123,34963))]))
    data=dict(asset=dict(version='2.0',generator='SPACETIME'),scene=0,scenes=[dict(name=name,nodes=list(range(len(meshes))))],
              nodes=[dict(name=mesh['name'],mesh=i) for i,mesh in enumerate(meshes)],meshes=meshes,
              extensionsUsed=['KHR_materials_unlit'],materials=[dict(name='Tinta',doubleSided=True,extensions=dict(KHR_materials_unlit={}),
                pbrMetallicRoughness=dict(metallicFactor=0,roughnessFactor=1))],
              buffers=[dict(byteLength=len(buf))],bufferViews=views,accessors=access)
    j=json.dumps(data,separators=(',',':')).encode()
    j+=b' '*(-len(j)%4)
    with (out/(name+'.glb')).open('wb') as f:
        f.write(struct.pack('<4sIII4s',b'glTF',2,28+len(j)+len(buf),len(j),b'JSON'))
        f.write(j)
        f.write(struct.pack('<I4s',len(buf),b'BIN\0'))
        f.write(buf)
    return count

expected={}
sol_only='--sol' in sys.argv
figures=[('Sol',0.)] if sol_only else [('Luna',-.47),('Sol',.47)]
for name,xoffset in figures:
    parts=defaultdict(list)
    for group,c,p in json.loads((out/(name.lower()+'.json')).read_text()):
        parts[group].append((c,p))
    expected[name]=write_glb(name,parts)
    collection=bpy.data.collections.new(name)
    scene.collection.children.link(collection)
    for group,faces in parts.items():
        verts={}
        faces_idx=[]
        for c,points in faces:
            faces_idx.append([verts.setdefault((x*.001,-z*.001,y*.001),len(verts)) for x,y,z in points])
        mesh=bpy.data.meshes.new(group)
        mesh.from_pydata(list(verts),[],faces_idx)
        assert not mesh.validate(),group
        attr=mesh.color_attributes.new(name='Color',type='BYTE_COLOR',domain='CORNER')
        for poly,(c,_) in zip(mesh.polygons,faces):
            for loop in poly.loop_indices:
                attr.data[loop].color_srgb=(*[v/255 for v in c],1)
        mesh.materials.append(mat)
        ob=bpy.data.objects.new(name+' · '+group,mesh)
        ob.location.x=xoffset
        collection.objects.link(ob)
    print(name,expected[name],'triangles',len(parts),'objects')
for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        space=a.spaces.active
        space.overlay.show_overlays=False
        space.shading.type='MATERIAL'
        space.region_3d.view_location=(0,0,.87)
        space.region_3d.view_distance=3.46
        space.region_3d.view_rotation=Quaternion((1,0,0),1.5707963)
        space.region_3d.view_perspective='ORTHO'
target=str(out/('Sol.blend' if sol_only else 'SPACETIME-LowPoly.blend'))
bpy.ops.wm.save_as_mainfile(filepath=target,compress=True)
bpy.ops.wm.open_mainfile(filepath=target)
for name,n in expected.items():
    assert sum(len(o.data.loop_triangles) for o in bpy.data.collections[name].objects)==n
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(out/(name+'.glb')))
    assert len(bpy.data.actions)==0
    assert sum(len(o.data.polygons) for o in bpy.data.objects if o.type=='MESH')==n
    for o in bpy.data.objects:
        if o.type=='MESH':assert o.data.color_attributes
    print('Validated',name,'GLB and Blender')
    bpy.ops.wm.open_mainfile(filepath=target)
