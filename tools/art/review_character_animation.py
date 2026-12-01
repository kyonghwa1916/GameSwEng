"""Validate editable skin rigs and render actual saved walk actions at four phases."""
import bpy,sys,pathlib,math,json
from mathutils import Vector
ROOT=pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from character_rig import BONE_NAMES,PARENTS,pose_matrices
OUT=ROOT/'build/animation-review';OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Art/StylizedVillage/village_library.blend'))
bpy.context.window.scene=bpy.data.scenes['Scene']
report=[]
for name in ['player']+[f'npc{i}' for i in range(7)]:
    coll=bpy.data.collections[name];arm=next(o for o in coll.objects if o.type=='ARMATURE')
    assert len(arm.data.bones)==15
    for i,n in enumerate(BONE_NAMES):
        b=arm.data.bones[n];assert b.use_deform
        assert (b.parent.name if b.parent else None)==(BONE_NAMES[PARENTS[i]] if PARENTS[i]>=0 else None)
    for obj in coll.objects:
        if obj.type!='MESH':continue
        assert any(m.type=='ARMATURE' and m.object==arm for m in obj.modifiers),obj.name
        for v in obj.data.vertices:
            assert abs(sum(g.weight for g in v.groups)-1)<.00001,(obj.name,v.index)
    for mode in ['Idle','Walk_InPlace']:
        action=bpy.data.actions[name+'_'+mode];assert action.use_fake_user
        assert tuple(action.frame_range)==(1.,25.)
        arm.data.pose_position='POSE';arm.animation_data_create();arm.animation_data.action=action
        if hasattr(action,'slots'):arm.animation_data.action_slot=action.slots[0]
        for frame in [1,7,13,19,25]:
            bpy.context.scene.frame_set(frame);bpy.context.view_layer.update()
            expected=pose_matrices((frame-1)/24,0 if mode=='Idle' else 1,0 if mode=='Idle' else .625,(frame-1)/24*3.696)
            for i,n in enumerate(BONE_NAMES):
                skin=arm.pose.bones[n].matrix@arm.data.bones[n].matrix_local.inverted()
                error=max(abs(skin[r][c]-expected[i][r][c]) for r in range(4) for c in range(4))
                assert error<.0002,(name,mode,frame,n,error)
                if i>=9:
                    rotation=skin.to_3x3()
                    rigid_error=max(abs(rotation.col[c].dot(rotation.col[d])-(1 if c==d else 0)) for c in range(3) for d in range(3))
                    # Blender float32 rest-matrix inversion accumulates about 2e-5 error.
                    assert rigid_error<.0001,('stretched leg',name,mode,frame,n,rigid_error)
                    assert max(abs(s-1) for s in arm.pose.bones[n].scale)<.000001,('scaled keyframe',name,n)
        arm.animation_data_clear();arm.data.pose_position='REST'
    report.append({'character':name,'bones':15,'clips':['Idle','Walk_InPlace'],'weights':'normalized','baked_matrices':'verified'})
print('PASS: eight real armatures, skin weights and 16 sampled animation actions match the shared rig',flush=True)
(OUT/'rig-validation.json').write_text(json.dumps(report,indent=2))
if '--validate-only' in sys.argv:sys.exit(0)
# Freeze evaluated source action geometry in separate review collections. No source edits.
scene=bpy.data.scenes.new('Animation review');bpy.context.window.scene=scene
for row,name in enumerate(['player','npc2']):
    coll=bpy.data.collections[name];arm=next(o for o in coll.objects if o.type=='ARMATURE')
    arm.data.pose_position='POSE';arm.animation_data_create();action=bpy.data.actions[name+'_Walk_InPlace'];arm.animation_data.action=action
    if hasattr(action,'slots'):arm.animation_data.action_slot=action.slots[0]
    for col,frame in enumerate([1,7,13,19]):
        bpy.context.window.scene=bpy.data.scenes['Scene'];bpy.context.scene.frame_set(frame);bpy.context.view_layer.update()
        deps=bpy.context.evaluated_depsgraph_get()
        for obj in coll.objects:
            if obj.type!='MESH':continue
            mesh=bpy.data.meshes.new_from_object(obj.evaluated_get(deps));copy=bpy.data.objects.new('review '+obj.name,mesh)
            scene.collection.objects.link(copy);copy.matrix_world=obj.matrix_world.copy()
            copy.location-=coll.instance_offset;copy.location+=Vector((-2.1+col*1.4,1.0-row*2.0,0))
            copy.rotation_euler[2]=-.25
    arm.animation_data_clear();arm.data.pose_position='REST'
bpy.context.window.scene=scene
bpy.ops.mesh.primitive_plane_add(size=200);floor=bpy.context.object
mat=bpy.data.materials.new('review floor');mat.diffuse_color=(.65,.70,.58,1);floor.data.materials.append(mat);floor.location.z=-.015
scene.world=bpy.data.worlds.new('review light');scene.world.use_nodes=True;scene.world.node_tree.nodes['Background'].inputs[1].default_value=.7
for p,power,size in [((-3,-4,7),550,5),((4,-1,4),230,4)]:
    bpy.ops.object.light_add(type='AREA',location=p);light=bpy.context.object;light.data.energy=power;light.data.size=size
    light.rotation_euler=(Vector((0,0,.5))-light.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(0,-9,5));camera=bpy.context.object
camera.rotation_euler=(Vector((0,0,.5))-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=6.5;scene.camera=camera
scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.render.resolution_x=1600;scene.render.resolution_y=1100;scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX';scene.render.filepath=str(OUT/'walk-phases.png')
bpy.ops.render.render(write_still=True)
