"""Validate the actual exported vertices, rather than relying on the art manifest."""
import math, pathlib, struct
root=pathlib.Path(__file__).resolve().parents[2]
data=(root/'SimpleGame/Art/village.meshpack').read_bytes()
assert data[:8]==b'LL3DPK01'
at=8
def integer():
    global at
    value=struct.unpack_from('<I',data,at)[0];at+=4;return value
models={}
for _ in range(integer()):
    size=integer();name=data[at:at+size].decode('ascii');at+=size
    count=integer();assert count>0 and count%3==0
    values=struct.unpack_from('<%sf'%(count*11),data,at);at+=count*44
    assert all(math.isfinite(v) for v in values),name
    vertices=[values[i:i+11] for i in range(0,len(values),11)]
    assert all(.90<sum(x*x for x in v[3:6])<1.10 for v in vertices),('normal',name)
    assert all(all(0<=c<=1 for c in v[6:10]) for v in vertices),('color/AO',name)
    models[name]=vertices
assert at==len(data)
required={'player',*[f'npc{i}' for i in range(7)],'house','hall','shop','tree','bush','rock','flowers','radish','squash','grain','bench','lamp','marker'}
assert required<=models.keys()
player=models['player'];head=[v for v in player if v[10]==5]
height=max(v[2] for v in player)-min(v[2] for v in player)
head_height=max(v[2] for v in head)-min(v[2] for v in head)
ratio=height/head_height
assert 3.0<=ratio<=3.5,ratio
for name in ['player',*[f'npc{i}' for i in range(7)]]:
    assert set(v[10] for v in models[name])=={0,1,2,3,4,5},name
    assert len(models[name])//3<10000,name
assert (root/'Art/StylizedVillage/village_library.blend').is_file()
print(f'PASS: {len(models)} meshes, valid finite normals/material/AO, all 8 modular characters, measured player ratio {ratio:.2f} heads, editable Blender source')

# Optional verification of the actual executable resource after compilation.
import sys
if '--verify-exe' in sys.argv:
    import ctypes
    k=ctypes.WinDLL('kernel32',use_last_error=True)
    k.LoadLibraryExW.argtypes=[ctypes.c_wchar_p,ctypes.c_void_p,ctypes.c_ulong];k.LoadLibraryExW.restype=ctypes.c_void_p
    k.FindResourceW.argtypes=[ctypes.c_void_p,ctypes.c_wchar_p,ctypes.c_void_p];k.FindResourceW.restype=ctypes.c_void_p
    k.LoadResource.argtypes=[ctypes.c_void_p,ctypes.c_void_p];k.LoadResource.restype=ctypes.c_void_p
    k.SizeofResource.argtypes=[ctypes.c_void_p,ctypes.c_void_p];k.SizeofResource.restype=ctypes.c_ulong
    k.LockResource.argtypes=[ctypes.c_void_p];k.LockResource.restype=ctypes.c_void_p
    k.FreeLibrary.argtypes=[ctypes.c_void_p]
    module=k.LoadLibraryExW(str(root/'build/Release/SimpleGame.exe'),None,2)
    assert module,'Cannot open built executable'
    try:
        resource=k.FindResourceW(module,'STYLIZED_MESHES',ctypes.c_void_p(10))
        assert resource,'Blender resource absent from executable'
        size=k.SizeofResource(module,resource)
        pointer=k.LockResource(k.LoadResource(module,resource))
        assert ctypes.string_at(pointer,size)==data,'Executable embeds an outdated/different mesh pack'
        print(f'PASS: built executable embeds the exact validated {size}-byte Blender mesh pack')
    finally:k.FreeLibrary(module)
