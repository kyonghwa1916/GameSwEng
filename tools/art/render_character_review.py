"""Render actual before/after geometry under identical cameras and lights.
No generated concept image, retouching, or downloaded textures are used.
Run with Blender --background --factory-startup --python this_file.py.
"""
import bpy, pathlib, subprocess, math, sys
from mathutils import Vector
ROOT=pathlib.Path(__file__).resolve().parents[2]
OUT=ROOT/'build'/'figure-review';OUT.mkdir(parents=True,exist_ok=True)
before=OUT/'before.blend'
before.write_bytes(subprocess.run(['git','-c','safe.directory='+ROOT.as_posix(),'show','5a84e13:Art/StylizedVillage/village_library.blend'],cwd=ROOT,capture_output=True,check=True).stdout)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
def load(path,name='player'):
    with bpy.data.libraries.load(str(path),link=False) as (source,target):
        target.collections=[name]
    return target.collections[0]
old=load(before);new=load(ROOT/'Art/StylizedVillage/village_library.blend')
scene=bpy.context.scene
def inst(coll,x,y,yaw):
    o=bpy.data.objects.new('review instance',None);o.instance_type='COLLECTION';o.instance_collection=coll
    o.location=(x,y,.012);o.rotation_euler[2]=yaw;scene.collection.objects.link(o)
for coll,y in [(old,1.2),(new,-1.2)]:
    for x,yaw in [(-1.6,0),(0,-.65),(1.6,-math.pi/2)]:inst(coll,x,y,yaw)
def label(text,p,size=.14):
    curve=bpy.data.curves.new(text,'FONT');curve.body=text;curve.size=size;curve.align_x='CENTER';curve.extrude=0
    obj=bpy.data.objects.new(text,curve);scene.collection.objects.link(obj);obj.location=p;obj.rotation_euler=(math.pi/2,0,0)
    m=bpy.data.materials.get('review lettering')
    if not m:
        m=bpy.data.materials.new('review lettering');m.diffuse_color=(.08,.10,.09,1);m.use_nodes=True
        m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.08,.10,.09,1)
    obj.data.materials.append(m)
label('BEFORE  |  previous beveled primitives',(0,1.2,1.18))
label('AFTER  |  authored figure anatomy',(0,-1.2,1.18))
for x,text in [(-1.6,'FRONT'),(0,'THREE QUARTER'),(1.6,'SIDE')]:label(text,(x,-1.2,-.12),.11)
lineup='--lineup' in sys.argv
if lineup:
    for obj in list(scene.objects):bpy.data.objects.remove(obj,do_unlink=True)
    for i,name in enumerate(['player']+[f'npc{j}' for j in range(7)]):
        coll=load(ROOT/'Art/StylizedVillage/village_library.blend',name)
        x=-2.4+(i%4)*1.6;y=1.2 if i<4 else -1.2
        inst(coll,x,y,-.35);label(name.upper(),(x,y,1.15),.12)
bpy.ops.mesh.primitive_plane_add(size=200)
floor=bpy.context.object;floor.name='neutral review floor'
m=bpy.data.materials.new('review floor');m.diffuse_color=(.79,.80,.73,1);m.use_nodes=True
m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.79,.80,.73,1)
m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.9
floor.data.materials.append(m);floor.location.z=-.018
scene.world.use_nodes=True;scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.79,.82,.77,1)
scene.world.node_tree.nodes['Background'].inputs[1].default_value=.6
for p,power,size in [((-3,-4,7),550,5),((4,-1,4),230,4),((0,4,5),350,4)]:
    bpy.ops.object.light_add(type='AREA',location=p);light=bpy.context.object;light.data.energy=power;light.data.shape='DISK';light.data.size=size
    light.rotation_euler=(Vector((0,0,.5))-light.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(0,-9,5.6));camera=bpy.context.object
camera.rotation_euler=(Vector((0,0,.5))-camera.location).to_track_quat('-Z','Y').to_euler()
camera.data.type='ORTHO';camera.data.ortho_scale=6.8 if lineup else 5.8;scene.camera=camera
scene.render.engine='CYCLES';scene.cycles.samples=32;scene.cycles.use_denoising=True
scene.render.resolution_x=1920;scene.render.resolution_y=1300;scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.render.filepath=str(OUT/('character_lineup.png' if lineup else 'character_before_after.png'))
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'character_review.blend'))
bpy.ops.render.render(write_still=True)
