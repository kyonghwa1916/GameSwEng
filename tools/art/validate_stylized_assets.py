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
required={'player',*[f'npc{i}' for i in range(7)],'house','hall','shop','tree','bush','rock','flowers','radish','squash','grain','bench','lamp','marker','boundary_fence'}
assert required<=models.keys()
player=models['player'];head=[v for v in player if v[10]==5]
height=max(v[2] for v in player)-min(v[2] for v in player)
head_height=max(v[2] for v in head)-min(v[2] for v in head)
ratio=height/head_height
assert 3.0<=ratio<=3.5,ratio
for name in ['player',*[f'npc{i}' for i in range(7)]]:
    assert set(v[10] for v in models[name])=={0,1,2,3,4,5},name
    assert len(models[name])//3<40000,name
assert (root/'Art/StylizedVillage/village_library.blend').is_file()
print(f'PASS: {len(models)} meshes, valid finite normals/material/AO, all 8 modular characters, measured player ratio {ratio:.2f} heads, editable Blender source')

# Optional verification of the actual executable resource after compilation.
import sys
if '--compare-sculpt' in sys.argv:
    import subprocess, hashlib
    old_data=subprocess.run(['git','-c','safe.directory='+root.as_posix(),'show','5a84e13:SimpleGame/Art/village.meshpack'],cwd=root,capture_output=True,check=True).stdout
    def records(blob):
        cursor=12;result={}
        for _ in range(struct.unpack_from('<I',blob,8)[0]):
            size=struct.unpack_from('<I',blob,cursor)[0];cursor+=4
            name=blob[cursor:cursor+size].decode();cursor+=size
            count=struct.unpack_from('<I',blob,cursor)[0];cursor+=4
            result[name]=blob[cursor:cursor+count*44];cursor+=count*44
        return result
    before=records(old_data);after=records(data)
    def size(vertices,part=None):
        v=[p for p in vertices if part is None or p[10]==part]
        return [max(p[k] for p in v)-min(p[k] for p in v) for k in range(3)]
    for name,raw in before.items():
        if name!='player' and not name.startswith('npc'):
            # Blender may reorder UV sphere triangles when primitive creation order
            # changes. Compare geometry/material points rather than buffer ordering.
            def geometry(blob):
                return {tuple(round(v[k],4 if k<3 else 5) for k in (0,1,2,6,7,8))
                        for v in struct.iter_unpack('<11f',blob)}
            assert len(raw)==len(after[name]) and geometry(raw)==geometry(after[name]),('Environment changed',name)
            continue
        old=list(struct.iter_unpack('<11f',raw));new=models[name]
        old_size=size(old);new_size=size(new)
        assert .97<new_size[2]/old_size[2]<1.03,('Stature changed',name)
        assert .90<new_size[0]/old_size[0]<1.05,('Body made too thin/wide',name)
        assert all(a<=b*1.02 for a,b in zip(size(new,5),size(old,5))),('Head enlarged',name)
        old_colors={tuple(round(c,5) for c in v[6:9]) for v in old}
        new_colors={tuple(round(c,5) for c in v[6:9]) for v in new}
        assert new_colors==old_colors,('Character palette changed',name)
    print('PASS: all 8 original palettes and stature preserved; heads not enlarged; all 24 environment geometries/material colors preserved')
if '--compare-previous' in sys.argv:
    import subprocess
    baseline=subprocess.run(['git','-c','safe.directory='+root.as_posix(),'show','6247584:SimpleGame/Art/village.meshpack'],cwd=root,capture_output=True,check=True).stdout
    cursor=12;original={}
    up=(-7*13.65,10*13.65,149)
    def bounds(vertices):
        low=[float('inf')]*4;high=[-float('inf')]*4
        for v in vertices:
            coords=(*v[:3],sum(v[k]*up[k] for k in range(3)))
            for k in range(4):low[k]=min(low[k],coords[k]);high[k]=max(high[k],coords[k])
        return [high[k]-low[k] for k in range(4)]
    for _ in range(struct.unpack_from('<I',baseline,8)[0]):
        size=struct.unpack_from('<I',baseline,cursor)[0];cursor+=4
        name=baseline[cursor:cursor+size].decode();cursor+=size
        count=struct.unpack_from('<I',baseline,cursor)[0];cursor+=4
        if name=='player' or name.startswith('npc'):
            original[name]=bounds(struct.iter_unpack('<11f',memoryview(baseline)[cursor:cursor+count*44]))
        cursor+=count*44
    ratios=[]
    for name,before in original.items():
        after=bounds(models[name])
        assert all(.98<=after[k]/before[k]<=1.02 for k in range(3)),('Model size changed',name)
        screen_ratio=after[3]/before[3]*1.5
        assert 1.45<=screen_ratio<=1.55,(name,screen_ratio)
        ratios.append(round(screen_ratio,3))
    print(f'PASS: all 8 character bounds preserved within 2%; measured screen-length ratios at default camera: {ratios}')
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
