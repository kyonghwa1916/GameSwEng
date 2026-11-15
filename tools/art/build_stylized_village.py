"""Blender-only, reproducible original models; no reference image pixels are used.
Run: blender --background --factory-startup --python tools/art/build_stylized_village.py
Writes an editable collection library and a small, embedded runtime mesh pack.
Coordinates: metres, Z up, character fronts face -Y. All materials are matte.
"""
import bpy, bmesh, math, json, struct, pathlib
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / 'Art' / 'StylizedVillage'
OUT.mkdir(parents=True, exist_ok=True)
PACK = ROOT / 'SimpleGame' / 'Art' / 'village.meshpack'
PACK.parent.mkdir(parents=True, exist_ok=True)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.context.preferences.filepaths.save_version=0
materials = {}
def mat(name, color):
    if name in materials: return materials[name]
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*color, 1)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get('Principled BSDF')
    bsdf.inputs['Base Color'].default_value = (*color,1)
    bsdf.inputs['Roughness'].default_value = .88
    bsdf.inputs['Metallic'].default_value = 0
    bsdf.inputs['Specular IOR Level'].default_value = .16
    materials[name] = m
    return m

cream=mat('limewashed cream',(.83,.77,.59)); wood=mat('honey timber',(.48,.29,.13))
lightwood=mat('cut timber',(.67,.45,.23)); roof=mat('terracotta',(.55,.25,.14))
sage=mat('sage painted wood',(.31,.44,.31)); blue=mat('dusty indigo',(.22,.36,.44))
dark=mat('warm dark',(.10,.12,.09)); glass=mat('quiet blue window',(.36,.57,.59))
leaf=mat('leaf jade',(.24,.47,.23)); leaflight=mat('leaf sunlit',(.42,.59,.25))
stone=mat('warm limestone',(.57,.57,.47)); soil=mat('garden loam',(.38,.24,.12))
grass=mat('meadow',(.46,.60,.28)); pathmat=mat('ochre gravel',(.71,.59,.38))
flower=mat('butter petals',(.94,.76,.30)); white=mat('linen',(.93,.89,.72))
red=mat('garden radish',(.70,.23,.12)); green=mat('vegetable leaf',(.25,.51,.22))
orange=mat('squash',(.85,.49,.13)); wet=mat('watered loam',(.25,.20,.11))
models={}; parts=[]; current=''; origin=Vector()
def begin(name):
    global current, parts, origin
    current=name; parts=[]
    index=len(models)
    origin=Vector(((index%6)*12, (index//6)*12, 0))
    coll=bpy.data.collections.new(name)
    coll.instance_offset=origin
    bpy.context.scene.collection.children.link(coll)
    models[name]=(coll,parts,origin.copy())
def finish(obj,name,material,bone=0):
    obj.name=current+'/'+name
    for c in list(obj.users_collection): c.objects.unlink(obj)
    models[current][0].objects.link(obj)
    obj.location+=origin
    obj.data.materials.append(material)
    obj['motion_group']=bone
    for p in obj.data.polygons: p.use_smooth=True
    parts.append(obj)
    return obj
def box(name,p,s,m,bevel=.035,bone=0):
    bpy.ops.mesh.primitive_cube_add(size=1,location=p)
    o=bpy.context.object; o.scale=s
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bevel:
        is_character=current=='player' or current.startswith('npc')
        b=o.modifiers.new('soft crafted edges','BEVEL'); b.width=bevel; b.segments=5 if is_character else 2
        if is_character and min(s)>.045:
            sub=o.modifiers.new('soft SD silhouette','SUBSURF');sub.levels=1;sub.render_levels=1
        n=o.modifiers.new('weighted soft normals','WEIGHTED_NORMAL'); n.keep_sharp=True
    return finish(o,name,m,bone)
def ball(name,p,s,m,bone=0,segments=12):
    is_character=current=='player' or current.startswith('npc')
    bpy.ops.mesh.primitive_uv_sphere_add(segments=max(32,segments) if is_character else segments,ring_count=16 if is_character else 8,radius=1,location=p)
    o=bpy.context.object; o.scale=s
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    return finish(o,name,m,bone)
def cylinder(name,p,r,depth,m,verts=10,bone=0):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts,radius=r,depth=depth,location=p)
    o=bpy.context.object
    b=o.modifiers.new('rounded end grain','BEVEL');b.width=min(r*.22,.025);b.segments=2
    return finish(o,name,m,bone)
def beam(name,a,b,r,m):
    a,b=Vector(a),Vector(b); o=cylinder(name,(a+b)*.5,r,(b-a).length,m)
    o.rotation_mode='QUATERNION';o.rotation_quaternion=(b-a).to_track_quat('Z','Y')
    return o
def roofmesh(width,depth,z,center_y):
    verts=[(-width/2,-depth/2,z),(width/2,-depth/2,z),(-width/2,depth/2,z),(width/2,depth/2,z),
           (-width/2,0,z+.52),(width/2,0,z+.52)]
    faces=[(0,1,5,4),(4,5,3,2),(0,4,2),(1,3,5),(2,3,1,0)]
    verts=[(x,y+center_y,h) for x,y,h in verts]
    mesh=bpy.data.meshes.new('gable roof');mesh.from_pydata(verts,[],faces);mesh.update()
    o=bpy.data.objects.new('roof',mesh);bpy.context.collection.objects.link(o)
    bevel=o.modifiers.new('soft roof edges','BEVEL');bevel.width=.04;bevel.segments=2
    finish(o,'gable roof',roof)
def character(i):
    begin('player' if i==0 else 'npc'+str(i-1))
    skins=[(.78,.52,.32),(.75,.49,.29),(.86,.63,.42),(.76,.50,.32),(.83,.58,.40),(.71,.47,.31),(.83,.60,.41),(.75,.51,.32)]
    colors=[(.31,.46,.46),(.40,.48,.31),(.32,.48,.51),(.64,.38,.24),(.70,.50,.34),(.29,.42,.48),(.48,.42,.58),(.48,.52,.31)]
    haircolors=[(.22,.15,.10),(.30,.29,.24),(.20,.15,.11),(.26,.16,.10),(.24,.17,.12),(.16,.16,.12),(.31,.20,.12),(.50,.49,.41)]
    skin=mat('skin '+str(i),skins[i]); hair=mat('hair '+str(i),haircolors[i]); shirt=mat('cloth '+str(i),colors[i])
    pants=mat('trousers '+str(i),(.19+.02*(i%3),.25,.25))
    # Total stature .99 m, head .30 m: 3.30 heads; adult SD, never two-head chibi.
    for side,bone in [(-1,1),(1,2)]:
        x=side*.082
        box('shoe', (x,-.032,.056),(.135,.235,.112),wood,.035,bone)
        box('trouser leg',(x,.005,.24),(.126,.15,.29),pants,.045,bone)
    box('waist',(0,0,.398),(.29,.18,.13),pants,.055)
    box('shirt body',(0,0,.53),(.31,.20,.29),shirt,.065)
    cylinder('neck',(0,0,.694),.062,.105,skin)
    for side,bone in [(-1,3),(1,4)]:
        box('sleeve',(side*.208,.005,.57),(.128,.17,.19),shirt,.045,bone)
        ball('forearm',(side*.23,-.012,.457),(.055,.065,.102),skin,bone)
        ball('hand',(side*.235,-.025,.383),(.058,.065,.064),skin,bone)
    ball('head',(0,-.005,.835),(.163,.145,.15),skin,5,20)
    for side in [-1,1]:
        ball('ear',(side*.157,0,.826),(.032,.032,.046),skin,5)
        ball('eye',(side*.055,-.144,.835),(.011,.009,.019),dark,5)
        box('eyebrow',(side*.055,-.142,.869),(.032,.012,.008),hair,.003,5)
    ball('nose',(0,-.155,.812),(.018,.022,.018),skin,5)
    box('small smile',(0,-.146,.777),(.027,.008,.005),hair,.002,5)
    # A continuous hemispherical cap and simple swept fringe, separate reusable hair module.
    verts=[];faces=[]
    for row in range(11):
        theta=(row/10)*1.65
        for col in range(40):
            a=col/40*math.tau
            verts.append((.169*math.sin(theta)*math.cos(a),.007+.151*math.sin(theta)*math.sin(a),.85+.15*math.cos(theta)))
    for row in range(10):
        for col in range(40):
            n=row*40+col;q=row*40+(col+1)%40;faces.append((n,q,q+40,n+40))
    mesh=bpy.data.meshes.new('hair cap');mesh.from_pydata(verts,[],faces);mesh.update()
    editable=bmesh.new();editable.from_mesh(mesh)
    bmesh.ops.remove_doubles(editable,verts=list(editable.verts),dist=.00001)
    editable.to_mesh(mesh);editable.free()
    o=bpy.data.objects.new('hair cap',mesh);bpy.context.collection.objects.link(o);finish(o,'hair cap',hair,5)
    for x in [-.10,-.045,.015,.075]:
        o=box('swept fringe',(x,-.115,.917+abs(x)*.08),(.071,.064,.077),hair,.025,5)
        o.rotation_euler[1]=-.25
    if i in (3,4,7):
        ball('tied hair',(0,.147,.86),(.11,.085,.10),hair,5)
    if i in (1,7):
        for side in [-1,1]:
            # Gentle adult age cues, with neither exaggerated wrinkles nor childlike eyes.
            box('temple grey',(side*.15,-.04,.86),(.022,.09,.08),stone,.01,5)
    if i in (0,1,3,4,7):
        apron=mat('apron '+str(i),(.59,.59,.40) if i!=4 else (.85,.76,.56))
        box('work apron',(0,-.114,.48),(.24,.027,.28),apron,.025)
        for x in [-.09,.09]: box('apron strap',(x,-.12,.618),(.023,.025,.13),apron,.009)
        box('apron pocket',(0,-.135,.48),(.11,.018,.08),shirt,.014)
    else:
        for x in [-.06,.06]:box('folded collar',(x,-.105,.661),(.078,.03,.04),white,.012)
    if i==5:
        cylinder('work cap',(0,0,1.0),.176,.07,shirt,16,5)
        box('cap brim',(0,-.14,.98),(.25,.13,.024),shirt,.018,5)

for i in range(8): character(i)
begin('ground');box('soil island',(0,0,-.13),(1,1,.24),soil,.035);box('turf',(0,0,-.017),(1,1,.045),grass,.025)
begin('path');box('gravel',(0,0,.008),(1,1,.025),pathmat,.025)
begin('grass_patch')
verts=[(0,0,.008)]+[(math.cos(k*math.tau/16)*(.46+.035*math.sin(k*2.4)),math.sin(k*math.tau/16)*(.46+.035*math.cos(k*1.7)),.008) for k in range(16)]
mesh=bpy.data.meshes.new('organic meadow color region');mesh.from_pydata(verts,[],[(0,k+1,(k+1)%16+1) for k in range(16)]);mesh.update()
o=bpy.data.objects.new('meadow pigment',mesh);bpy.context.collection.objects.link(o);finish(o,'meadow pigment',mat('meadow pigment',(.43,.57,.27)))
begin('tree')
cylinder('trunk',(0,0,.65),.13,1.3,wood)
for a in [0,2.1,4.2]:beam('branch',(0,0,.8),(.35*math.cos(a),.35*math.sin(a),1.5),.06,wood)
for j,(p,s) in enumerate([((0,0,1.8),(.69,.59,.66)),((-.4,0,1.55),(.43,.44,.43)),((.36,.05,1.6),(.46,.44,.50)),((0,.25,2.06),(.47,.46,.46))]):
    ball('crown',p,s,leaf if j%2 else leaflight,segments=10)
begin('bush')
for x,y,z in [(-.2,0,.20),(.18,.03,.23),(0,-.05,.29)]:ball('leaf mound',(x,y,z),(.28,.26,.28),leaf if x<0 else leaflight)
begin('rock');ball('rounded stone',(0,0,.14),(.26,.21,.21),stone,segments=8)
begin('flowers')
for x,y,z in [(-.15,.05,.16),(.06,-.1,.22),(.17,.1,.18)]:
    cylinder('stem',(x,y,z/2),.012,z,leaf,6)
    for k in range(5):ball('petal',(x+.045*math.cos(k*math.tau/5),y+.045*math.sin(k*math.tau/5),z),(.04,.04,.018),white if x<0 else flower,segments=8)
    ball('pollen',(x,y,z+.012),(.025,.025,.017),flower,segments=8)
begin('house')
box('foundation',(0,.45,.08),(1.24,.90,.16),stone)
box('limewash',(0,.45,.68),(1.19,.85,1.15),cream,.045)
box('front timber',(0,-.001,.56),(1.22,.04,.06),lightwood,.01)
for x in [-.565,.565]:box('corner post',(x,0,.67),(.07,.07,1.2),wood,.02)
roofmesh(1.5,1.16,1.25,.45)
box('chimney',(.39,.69,1.65),(.20,.23,.55),cream,.025)
box('door',(0,-.016,.43),(.27,.065,.75),sage,.025)
ball('handle',(.09,-.061,.43),(.018,.02,.018),lightwood)
for x in [-.38,.38]:
    box('frame',(x,-.02,.77),(.27,.06,.33),wood,.02)
    box('window',(x,-.058,.77),(.22,.012,.28),glass,.008)
    box('mullion',(x,-.071,.77),(.018,.02,.28),cream,.004)
    box('sill',(x,-.05,.59),(.32,.12,.055),lightwood,.015)
box('doorstep',(0,-.11,.035),(.43,.22,.07),stone,.02)
begin('hall')
box('plinth',(0,.75,.08),(4.05,1.5,.16),stone)
box('main walls',(0,.75,.96),(3.99,1.45,1.76),cream,.06)
roofmesh(4.3,1.72,1.87,.75)
for x in [-1.75,-1.05,1.05,1.75]:
    box('window frame',(x,0,1.1),(.42,.07,.66),lightwood,.035)
    box('window',(x,-.045,1.1),(.33,.02,.56),glass,.02)
    box('crossbar',(x,-.064,1.1),(.018,.02,.56),cream,.005)
box('double door',(0,-.035,.65),(.65,.08,1.1),sage,.04)
box('porch beam',(0,-.27,1.5),(1.25,.64,.13),wood,.035)
for x in [-.52,.52]:cylinder('porch post',(x,-.48,.73),.05,1.46,lightwood)
begin('shop')
box('wall',(0,.75,.84),(3.99,1.45,1.6),cream,.06)
box('base',(0,.75,.07),(4.05,1.5,.14),stone)
roofmesh(4.3,1.72,1.67,.75)
for x in [-1.1,1.1]:
    box('shop window',(x,-.015,.87),(.85,.06,.71),glass,.035)
    box('window ledge',(x,-.08,.47),(.98,.20,.09),wood,.02)
    for j in [-1,0,1]:box('awning stripe',(x+j*.28,-.28,1.43),(.28,.65,.08),sage if j%2 else white,.02)
box('door',(0,-.04,.62),(.48,.07,1.08),wood,.025)
begin('bench')
for x in [-.34,.34]:
    box('leg',(x,0,.19),(.085,.35,.38),wood,.018)
    box('back support',(x,.10,.48),(.06,.06,.7),wood,.015)
for y in [-.13,0,.13]:box('seat plank',(0,y,.39),(.9,.11,.065),lightwood,.018)
for z in [.57,.72]:box('back plank',(0,.10,z),(.9,.07,.105),lightwood,.025)
begin('lamp')
cylinder('post',(0,0,.65),.036,1.3,sage)
box('lantern',(0,0,1.27),(.16,.16,.20),cream,.03)
box('cap',(0,0,1.40),(.22,.22,.06),wood,.025)
begin('crate');box('box',(0,0,.18),(.48,.42,.36),lightwood,.025)
for x in [-.20,.20]:box('strap',(x,-.221,.18),(.035,.02,.34),wood,.008)
begin('sign')
for x in [-.34,.34]:box('post',(x,0,.40),(.07,.08,.8),wood,.015)
box('noticeboard',(0,0,.71),(.92,.11,.55),sage,.045)
box('paper',(0,-.064,.73),(.67,.012,.33),white,.02)
begin('marker');cylinder('round waystone',(0,0,.04),.23,.08,stone,16)
box('travel sign',(0,0,.32),(.3,.09,.47),sage,.04)
box('inset',(0,-.055,.35),(.17,.012,.19),white,.02)
begin('soil');box('raised bed',(0,0,.035),(.88,.48,.07),wood,.035);box('earth',(0,0,.08),(.81,.41,.05),soil,.025)
begin('soil_wet');box('raised bed',(0,0,.035),(.88,.48,.07),wood,.035);box('earth',(0,0,.08),(.81,.41,.05),wet,.025)
for crop in ['sprout','radish','squash','grain']:
    begin(crop)
    if crop=='grain':
        for x,y in [(-.06,0),(.06,.04),(0,-.04)]:
            beam('stalk',(x,y,0),(x+.04,y,.56),.012,flower)
            for z in [.34,.40,.46,.52]:ball('ear',(x+.04,y,z),(.045,.026,.04),flower,segments=8)
    else:
        if crop!='sprout':ball('crop',(0,0,.13),(.15,.13,.14),red if crop=='radish' else orange,segments=12)
        for k in range(5):
            a=k*math.tau/5
            o=ball('broad leaf',(.105*math.cos(a),.105*math.sin(a),.20 if crop!='sprout' else .08),(.14,.057,.026),green,segments=8)
            o.rotation_euler[2]=a
begin('water');box('quiet water',(0,0,0),(1,1,.015),mat('pond blue',(.29,.53,.55)),.02)
begin('clock');cylinder('post',(0,0,.9),.09,1.8,wood)
box('clock housing',(0,0,1.78),(.55,.22,.57),cream,.065)
box('dial',(0,-.13,1.8),(.40,.018,.41),white,.04)
box('hour hand',(.045,-.15,1.8),(.12,.025,.022),wood,.006)
box('minute hand',(0,-.15,1.9),(.022,.025,.20),wood,.006)
begin('boundary_fence')
for x in [-1,1]:cylinder('fence post',(x,0,.34),.055,.68,lightwood)
for z in [.27,.51]:box('fence rail',(0,0,z),(2.03,.065,.085),wood,.022)

# Save the true editable models, modular parts, material nodes and a reference camera.
scene=bpy.context.scene
scene.world.color=(.35,.42,.28)
bpy.ops.object.light_add(type='SUN',location=(0,-6,12))
bpy.context.object.name='warm afternoon sun';bpy.context.object.data.energy=2.0
bpy.context.object.rotation_euler=(.45,-.5,-.4);bpy.context.object.data.angle=.15
bpy.ops.object.camera_add(location=(4,-7,8))
camera=bpy.context.object;camera.name='orthographic 3-4 camera'
camera.rotation_euler=(Vector((0,0,.5))-camera.location).to_track_quat('-Z','Y').to_euler()
camera.data.type='ORTHO';camera.data.ortho_scale=5
scene.camera=camera
scene.render.engine='CYCLES';scene.cycles.samples=32
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'village_library.blend'))

# Export evaluated Blender geometry, soft normals, matte base colors and local AO.
import sys
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from export_stylized_library import export_assets
catalog=export_assets(models,PACK)
(OUT/'manifest.json').write_text(json.dumps({'style':'original warm matte 2.5D','camera':'orthographic quarter view','character_head_ratio':3.3,'metallic':0,'roughness':.88,'local_ao_rays':6,'models':catalog},ensure_ascii=False,indent=2),encoding='utf8')
print('DONE',PACK,PACK.stat().st_size,flush=True)

# A second editable scene assembles the existing village layout with collection instances.
# The library scene remains available for artists to edit the individual modules.
preview=bpy.data.scenes.new('Village Art Preview')
preview.world=bpy.data.worlds.new('warm open sky');preview.world.use_nodes=True
preview.world.node_tree.nodes['Background'].inputs[0].default_value=(.68,.77,.58,1)
preview.world.node_tree.nodes['Background'].inputs[1].default_value=.7
def instance(name,p=(0,0,0),scale=(1,1,1)):
    o=bpy.data.objects.new(name+' instance',None);o.instance_type='COLLECTION';o.instance_collection=models[name][0]
    o.location=p;o.scale=scale;preview.collection.objects.link(o)
instance('ground',scale=(12.2,9.4,1));instance('path',scale=(11.8,.76,1));instance('path',scale=(.76,8.8,1))
instance('hall',(-2.775,1.55,0));instance('shop',(2.775,1.55,0))
instance('house',(-3.2,-2.9,0));instance('house',(3.2,-2.9,0))
instance('player',(0,-.6,0));instance('npc0',(-1.6,.8,0));instance('npc1',(1.6,.8,0))
instance('soil',(-.95,-.9,0));instance('bench',(.95,-.9,0));instance('clock',(0,2.6,0))
for side in [-1,1]:
    for y in [-3.5,-1.1,1.3,3.7]:instance('tree',(side*5.9,y,0),(.85,.85,.9))
    for x in [.8,2.15,3.5,4.85]:instance('tree',(side*x,4.65,0),(.75,.8,.9))
    for k in range(3):instance('flowers',(side*(1.6+k*.33),-1.6,0),(.6,.6,.6))
camera_data=bpy.data.cameras.new('quarter orthographic');camera_data.type='ORTHO';camera_data.ortho_scale=16
camera_obj=bpy.data.objects.new('quarter orthographic',camera_data);preview.collection.objects.link(camera_obj)
camera_obj.location=(7,-10,14);camera_obj.rotation_euler=(Vector((0,0,.35))-camera_obj.location).to_track_quat('-Z','Y').to_euler();preview.camera=camera_obj
sun_data=bpy.data.lights.new('soft warm sun','SUN');sun_data.energy=2;sun_data.angle=.12
sun=bpy.data.objects.new('soft warm sun',sun_data);preview.collection.objects.link(sun)
sun.location=(-8,-10,16);sun.rotation_euler=(-sun.location).to_track_quat('-Z','Y').to_euler()
preview.render.engine='CYCLES';preview.cycles.samples=32
preview.render.resolution_x=1280;preview.render.resolution_y=720;preview.render.resolution_percentage=100
bpy.context.window.scene=preview
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'village_library.blend'))
