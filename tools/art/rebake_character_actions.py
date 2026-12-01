"""Update clips in the existing library without regenerating geometry or weights."""
import bpy,sys,pathlib
ROOT=pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from character_rig import bake_character_actions
bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Art/StylizedVillage/village_library.blend'))
bpy.context.preferences.filepaths.save_version=0
bpy.context.window.scene=bpy.data.scenes['Scene']
for name in ['player']+[f'npc{i}' for i in range(7)]:
    arm=next(o for o in bpy.data.collections[name].objects if o.type=='ARMATURE')
    bake_character_actions(arm,name)
    print('REBAKED',name,flush=True)
bpy.context.scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Art/StylizedVillage/village_library.blend'))
