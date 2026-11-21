"""Shared 15-bone bind skeleton, smooth weights and editable Blender locomotion clips.
Bind joints match SimpleGame/CharacterRig.cpp. Export is always in REST position.
"""
import bpy, math
from mathutils import Vector, Matrix

BONE_NAMES=['pelvis','spine','head','upper_arm.L','forearm.L','hand.L','upper_arm.R','forearm.R','hand.R',
            'thigh.L','shin.L','foot.L','thigh.R','shin.R','foot.R']
PARENTS=[-1,0,1,1,3,4,1,6,7,0,9,10,0,12,13]
def smooth(a,b,x):
    t=max(0,min(1,(x-a)/(b-a)));return t*t*(3-2*t)
def weights_for_vertex(obj,p):
    part=int(obj.get('motion_group',0));z=p.z;name=obj.name.lower()
    if part==5:return [(2,1.0)]
    if part==0:
        spine=smooth(.42,.60,z)
        return [(0,1-spine),(1,spine)]
    if part in (1,2):
        base=9 if part==1 else 12
        if 'shoe' in name:return [(base+2,1.0)]
        foot=1-smooth(.105,.14,z);thigh=smooth(.205,.285,z)
        return [(base,thigh),(base+1,max(0,1-thigh-foot)),(base+2,foot)]
    base=3 if part==3 else 6
    if 'sleeve' in name:return [(base,1.0)]
    hand=1-smooth(.38,.414,z);upper=smooth(.485,.525,z)
    return [(base,upper),(base+1,max(0,1-upper-hand)),(base+2,hand)]

def joints():
    h=[(0,0,.405),(0,0,.475),(0,.005,.69)]
    t=[(0,0,.475),(0,.005,.675),(0,.005,.98)]
    for side in [-1,1]:
        h.extend([(side*.183,.005,.630),(side*.225,-.010,.490),(side*.238,-.020,.397)])
        t.extend([(side*.225,-.010,.490),(side*.238,-.020,.397),(side*.240,-.030,.34)])
    for side in [-1,1]:
        h.extend([(side*.082,.008,.405),(side*.082,-.009,.234),(side*.082,.010,.094)])
        t.extend([(side*.082,-.009,.234),(side*.082,.010,.094),(side*.082,-.13,.035)])
    return [Vector(v) for v in h],[Vector(v) for v in t]

def pivot(p,axis,angle):return Matrix.Translation(p)@Matrix.Rotation(angle,4,axis)@Matrix.Translation(-p)
def segment(bind,direction,posed,target):
    rotation=direction.normalized().rotation_difference(target.normalized()).to_matrix().to_4x4()
    return Matrix.Translation(posed)@rotation@Matrix.Translation(-bind)


def pose_matrices(phase,amount,speed,time=0):
    head,tail=joints();a=phase*math.tau;brisk=max(0,min(1,speed/2.1))
    pelvis=Matrix.Translation((0,0,-(.012+.035*brisk)*amount+math.sin(2*a)*.0025*amount))
    lean=(.025+.065*brisk)*amount
    spine=pelvis@pivot(head[1],'X',lean)@pivot(head[1],'Y',math.sin(a)*.018*amount)
    skull=spine@pivot(head[2],'X',-lean*.55)
    if amount==0:spine=spine@pivot(head[1],'X',math.sin(time*1.7)*.006)
    output=[Matrix.Identity(4) for _ in BONE_NAMES];output[:3]=[pelvis,spine,skull]
    for i,side in enumerate([-1,1]):
        arm=3+i*3
        upper=spine@pivot(head[arm],'X',-math.cos(a)*side*(.20+.15*brisk)*amount)
        fore=upper@pivot(head[arm+1],'X',-(.09+.16*brisk)*amount)
        hand=fore@pivot(head[arm+2],'Y',math.sin(a)*side*.035*amount)
        output[arm:arm+3]=[upper,fore,hand]
        p=(phase+i*.5)%1;stride=.50
        if amount==0:y=-.032;z=.015;pitch=0
        elif p<.5:y=-.032+(p-.25)*stride;z=.015;pitch=0
        else:
            t=(p-.5)*2;e=t*t*(3-2*t)
            y=-.032+stride*.25-e*stride*.5;z=.015+math.sin(math.pi*t)*.045;pitch=-.08*math.sin(math.tau*t)
        bind=Vector((side*.082,-.032,.015));foot=Matrix.Translation((side*.082,y,z))@Matrix.Rotation(pitch,4,'X')@Matrix.Translation(-bind)
        leg=9+i*3;hip=pelvis@head[leg];ankle=foot@head[leg+2];d=ankle-hip;distance=d.length;direction=d.normalized()
        l1=(head[leg+1]-head[leg]).length;l2=(head[leg+2]-head[leg+1]).length
        reachable=max(abs(l1-l2)+.0001,min(l1+l2-.0001,distance))
        correction=direction*(reachable-distance)
        ankle+=correction;foot=Matrix.Translation(correction)@foot;distance=reachable
        along=(l1*l1-l2*l2+distance*distance)/(2*distance);height=math.sqrt(max(0,l1*l1-along*along))
        forward=Vector((0,-1,0));bend=(forward-direction*forward.dot(direction)).normalized()
        knee=hip+direction*along+bend*height
        output[leg]=segment(head[leg],head[leg+1]-head[leg],hip,knee-hip)
        output[leg+1]=segment(head[leg+1],head[leg+2]-head[leg+1],knee,ankle-knee)
        output[leg+2]=foot
    return output

def add_character_rig(collection,objects,offset,name):
    data=bpy.data.armatures.new(name+' humanoid skeleton');arm=bpy.data.objects.new(name+'_Rig',data)
    collection.objects.link(arm);arm.location=offset;arm.show_in_front=True
    bpy.ops.object.select_all(action='DESELECT');arm.select_set(True);bpy.context.view_layer.objects.active=arm
    bpy.ops.object.mode_set(mode='EDIT');heads,tails=joints()
    for i,bone_name in enumerate(BONE_NAMES):
        bone=data.edit_bones.new(bone_name);bone.head=heads[i];bone.tail=tails[i]
        if PARENTS[i]>=0:bone.parent=data.edit_bones[BONE_NAMES[PARENTS[i]]]
        bone.use_deform=True
    bpy.ops.object.mode_set(mode='OBJECT')
    for obj in objects:
        if obj.type!='MESH':continue
        groups=[obj.vertex_groups.new(name=n) for n in BONE_NAMES]
        for v in obj.data.vertices:
            p=obj.matrix_world@v.co-offset
            for bone,w in weights_for_vertex(obj,p):
                if w>.00001:groups[bone].add([v.index],w,'REPLACE')
        modifier=obj.modifiers.new('shared humanoid skin rig','ARMATURE');modifier.object=arm
    bake_character_actions(arm,name)
    return arm

def bake_character_actions(arm,name):
    data=arm.data;data.pose_position='POSE'
    for mode in ['Idle','Walk_InPlace']:
        old=bpy.data.actions.get(name+'_'+mode)
        if old:bpy.data.actions.remove(old)
        arm.animation_data_clear()
        for frame in range(1,26):
            phase=(frame-1)/24
            matrices=pose_matrices(phase,0 if mode=='Idle' else 1,0 if mode=='Idle' else .625,phase*3.696)
            for i,bone_name in enumerate(BONE_NAMES):
                p=arm.pose.bones[bone_name];p.rotation_mode='QUATERNION'
                p.matrix=matrices[i]@data.bones[bone_name].matrix_local
                p.rotation_quaternion.normalize();p.scale=(1,1,1)
                bpy.context.view_layer.update()
                p.keyframe_insert('location',frame=frame);p.keyframe_insert('rotation_quaternion',frame=frame);p.keyframe_insert('scale',frame=frame)
        action=arm.animation_data.action;action.name=name+'_'+mode
        action.use_fake_user=True;action['loop']=True;action['stride_metres']=0 if mode=='Idle' else .5
        # The first and last frame match; artists may edit any joint or repaint weights.
        if hasattr(action,'layers'):
            for layer in action.layers:
                for strip in layer.strips:
                    if hasattr(strip,'channelbags'):
                        for bag in strip.channelbags:
                            for curve in bag.fcurves:
                                for key in curve.keyframe_points:key.interpolation='LINEAR'
                                curve.modifiers.new('CYCLES')
    arm.animation_data_clear();data.pose_position='REST'
    for p in arm.pose.bones:p.matrix_basis=Matrix.Identity(4)
    arm['runtime_bones']=' | '.join(BONE_NAMES);arm['preview']='Set Pose Position to POSE, select matching Idle/Walk_InPlace action; 1-25 at 30 fps'
    return arm
