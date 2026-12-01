"""Review actual C++ locomotion matrices on existing meshes, including fast turns."""
import bpy,sys,pathlib,json,math
from mathutils import Matrix,Vector
ROOT=pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from character_rig import BONE_NAMES
samples=json.loads((ROOT/'build/runtime-walk-review.json').read_text())
bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Art/StylizedVillage/village_library.blend'))
source=bpy.data.scenes['Scene'];scene=bpy.data.scenes.new('Native locomotion review')
rows=[sorted([s for s in samples if s['speed']>2 and s['frame']<200],key=lambda s:s['frame']),
      sorted([s for s in samples if s['speed']>2 and s['frame']>200],key=lambda s:s['frame']),
      sorted([s for s in samples if s['speed']<1],key=lambda s:s['frame'])]
for row,poses in enumerate(rows):
    assert len(poses)==4
    name='player' if row<2 else 'npc2';coll=bpy.data.collections[name]
    arm=next(o for o in coll.objects if o.type=='ARMATURE');arm.data.pose_position='POSE';arm.animation_data_clear()
    for col,sample in enumerate(poses):
        bpy.context.window.scene=source
        for i,n in enumerate(BONE_NAMES):
            values=sample['bones'][i*16:(i+1)*16]
            skin=Matrix([[values[c*4+r] for c in range(4)] for r in range(4)])
            arm.pose.bones[n].matrix=skin@arm.data.bones[n].matrix_local
            bpy.context.view_layer.update()
            realized=arm.pose.bones[n].matrix@arm.data.bones[n].matrix_local.inverted()
            assert max(abs(realized[r][c]-skin[r][c]) for r in range(4) for c in range(4))<.00005,(name,n)
        deps=bpy.context.evaluated_depsgraph_get()
        instance=bpy.data.objects.new('runtime pose',None);scene.collection.objects.link(instance)
        for obj in coll.objects:
            if obj.type!='MESH':continue
            mesh=bpy.data.meshes.new_from_object(obj.evaluated_get(deps))
            copy=bpy.data.objects.new('runtime '+obj.name,mesh);scene.collection.objects.link(copy)
            copy.matrix_world=obj.matrix_world.copy();copy.location-=coll.instance_offset;copy.parent=instance
        instance.location=(-2.1+col*1.4,2.4-row*2.4,0)
        instance.rotation_euler[2]=sample.get('heading',0)-.25
    arm.data.pose_position='REST'
bpy.context.window.scene=scene
bpy.ops.mesh.primitive_plane_add(size=200);floor=bpy.context.object;floor.location.z=-.014
mat=bpy.data.materials.new('neutral matte floor');mat.diffuse_color=(.67,.72,.61,1);floor.data.materials.append(mat)
scene.world=bpy.data.worlds.new('soft review sky');scene.world.use_nodes=True
scene.world.node_tree.nodes['Background'].inputs[1].default_value=.65
for p,power,size in [((-3,-4,7),550,5),((4,-1,4),230,4)]:
    bpy.ops.object.light_add(type='AREA',location=p);light=bpy.context.object;light.data.energy=power;light.data.size=size
    light.rotation_euler=(Vector((0,0,.5))-light.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(0,-10,7));camera=bpy.context.object
camera.rotation_euler=(Vector((0,0,.4))-camera.location).to_track_quat('-Z','Y').to_euler()
camera.data.type='ORTHO';camera.data.ortho_scale=7.3;scene.camera=camera
lettering=bpy.data.materials.new('review labels');lettering.diffuse_color=(.055,.075,.055,1)
for row,text in enumerate(['PLAYER 2.1m/s | WALK','PLAYER 2.1m/s | TURN','NPC 0.42m/s | WALK']):
    curve=bpy.data.curves.new(text,'FONT');curve.body=text;curve.size=.13;curve.align_x='CENTER';curve.materials.append(lettering)
    label=bpy.data.objects.new(text,curve);scene.collection.objects.link(label)
    label.location=(0,2.4-row*2.4,1.14);label.rotation_euler=camera.rotation_euler
scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.render.resolution_x=1500;scene.render.resolution_y=1400;scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.render.filepath=str(ROOT/'build/animation-review/runtime-walk-fixed-length.png')
bpy.ops.render.render(write_still=True)
print('PASS: rendered actual C++ fast walk / turn / NPC poses without leg scaling',flush=True)
