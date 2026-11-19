"""Export the current editable Blender library without rebuilding or overwriting it.
Run: blender Art/StylizedVillage/village_library.blend --background --python tools/art/export_stylized_library.py
"""
import bpy, math, json, struct, pathlib, sys
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from character_rig import BONE_NAMES, weights_for_vertex

def export_assets(models, PACK):
    # Animation preview must never bake an accidental pose into the runtime bind mesh.
    rigs=[o for coll,_,_ in models.values() for o in coll.objects if o.type=='ARMATURE']
    previous=[o.data.pose_position for o in rigs]
    try:
        for o in rigs:o.data.pose_position='REST'
        bpy.context.view_layer.update()
        return _export_rest_assets(models,PACK)
    finally:
        for o,position in zip(rigs,previous):o.data.pose_position=position
        bpy.context.view_layer.update()

def _export_rest_assets(models, PACK):
    deps=bpy.context.evaluated_depsgraph_get()
    catalog=[]
    temporary=PACK.with_suffix(PACK.suffix+'.tmp')
    with temporary.open('wb') as out:
        out.write(b'LL3DPK02');out.write(struct.pack('<I',len(models)))
        for name,(coll,objects,offset) in models.items():
            triangles=[];bvhverts=[];bvhfaces=[]
            for obj in objects:
                if obj.type!='MESH':continue
                evaluated=obj.evaluated_get(deps);mesh=evaluated.to_mesh();mesh.calc_loop_triangles()
                normalmat=obj.matrix_world.to_3x3().inverted().transposed()
                m=obj.data.materials[0]; bsdf=m.node_tree.nodes.get('Principled BSDF') if m.use_nodes else None; material=(bsdf.inputs['Base Color'].default_value if bsdf else m.diffuse_color)[:3];bone=obj.get('motion_group',0)
                for tri in mesh.loop_triangles:
                    triout=[]
                    for vi in tri.vertices:
                        v=mesh.vertices[vi];p=obj.matrix_world@v.co-offset;n=(normalmat@v.normal).normalized()
                        influences=[]
                        for group in v.groups:
                            group_name=obj.vertex_groups[group.group].name
                            if group_name in BONE_NAMES:influences.append((BONE_NAMES.index(group_name),group.weight))
                        if not influences:
                            influences=weights_for_vertex(obj,p) if name=='player' or name.startswith('npc') else [(0,1.0)]
                        influences=sorted([(b,w) for b,w in influences if w>.00001],key=lambda q:q[1],reverse=True)[:4]
                        total=sum(w for _,w in influences)
                        ids=[b for b,_ in influences]+[0]*(4-len(influences));weights=[w/total for _,w in influences]+[0.]*(4-len(influences))
                        triout.append((p,n,material,ids,weights))
                    base=len(bvhverts);bvhverts.extend(v[0] for v in triout);bvhfaces.append((base,base+1,base+2));triangles.append(triout)
                evaluated.to_mesh_clear()
            tree=BVHTree.FromPolygons(bvhverts,bvhfaces,all_triangles=True)
            values=[];ao_cache={}
            for triangle in triangles:
                for p,n,c,ids,weights in triangle:
                    key=tuple(round(a,3) for a in (*p,*n))
                    if key not in ao_cache:
                        tangent=n.cross(Vector((0,0,1)))
                        if tangent.length<.01:tangent=n.cross(Vector((0,1,0)))
                        tangent.normalize();bitangent=n.cross(tangent)
                        occlusion=0
                        for k in range(6):
                            a=k*math.tau/6
                            direction=(n*.7+tangent*math.cos(a)*.7+bitangent*math.sin(a)*.7).normalized()
                            hit,_,_,distance=tree.ray_cast(p+n*.008,direction,.45)
                            if hit is not None:occlusion+=max(0,1-distance/.45)
                        ao_cache[key]=1-min(.36,occlusion/6*.5)
                    values.extend((*p,*n,*c,ao_cache[key],*ids,*weights))
            encoded=name.encode();out.write(struct.pack('<I',len(encoded)));out.write(encoded)
            out.write(struct.pack('<I',len(values)//18));out.write(struct.pack('<%sf'%len(values),*values))
            catalog.append({'name':name,'triangles':len(values)//54,'parts':[o.name for o in objects],'rig_bones':15 if name=='player' or name.startswith('npc') else 0})
            print('EXPORTED',name,len(values)//54,flush=True)

    temporary.replace(PACK)
    return catalog

if __name__ == '__main__':
    root=pathlib.Path(__file__).resolve().parents[2]
    if not bpy.data.filepath:
        bpy.ops.wm.open_mainfile(filepath=str(root/'Art/StylizedVillage/village_library.blend'))
    bpy.context.window.scene=bpy.data.scenes['Scene']
    bpy.context.view_layer.update()
    manifest_path=root/'Art/StylizedVillage/manifest.json'
    manifest=json.loads(manifest_path.read_text(encoding='utf8'))
    models={}
    for item in manifest['models']:
        name=item['name']; collection=bpy.data.collections[name]
        models[name]=(collection,[o for o in collection.all_objects if o.type=='MESH'],collection.instance_offset.copy())
    manifest['models']=export_assets(models,root/'SimpleGame/Art/village.meshpack')
    manifest_path.write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf8')
    print('PASS: exported edited Blender library without rebuilding source',flush=True)
