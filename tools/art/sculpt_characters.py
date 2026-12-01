"""Profile-authored SD figure anatomy; existing colors, clothes and hair identities.

Body volumes are lofted from deliberately different anatomical sections. They are
not beveled boxes, uniform cylinders, capsules, or a pile of inflated spheres.
Every limb retains the existing runtime motion_group and hip/shoulder pivots.
"""
import bpy, math
from mathutils import Vector
from mathutils.bvhtree import BVHTree

def catmull(a,b,c,d,t):
    return tuple(.5*((2*y)+(-x+z)*t+(2*x-5*y+4*z-w)*t*t+(-x+3*y-3*z+w)*t*t*t)
                 for x,y,z,w in zip(a,b,c,d))

def sections(points,steps=4):
    result=[]
    for j in range(len(points)-1):
        for k in range(steps):
            result.append(catmull(points[max(0,j-1)],points[j],points[j+1],points[min(len(points)-1,j+2)],k/steps))
    return result+[tuple(points[-1])]

def mesh(api,name,verts,faces,material,bone):
    data=bpy.data.meshes.new(name+' sculpt surface');data.from_pydata(verts,[],faces);data.update()
    obj=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(obj)
    api['finish'](obj,name,material,bone)
    obj['surface_method']='authored anatomical sections'
    return obj

def signed_power(v,p):return math.copysign(abs(v)**p,v)

def loft(api,name,profile,material,bone=0,power=2.2,axis='Z',segments=32,displace=None):
    rows=sections(profile);verts=[];faces=[]
    for along,cx,cy,rx,ry in rows:
        for k in range(segments):
            angle=k*math.tau/segments
            x=cx+max(.001,rx)*signed_power(math.cos(angle),2/power)
            y=cy+max(.001,ry)*signed_power(math.sin(angle),2/power)
            p=(x,y,along) if axis=='Z' else (x,along,y)
            verts.append(displace(p,angle) if displace else p)
    for j in range(len(rows)-1):
        for k in range(segments):
            a=j*segments+k;b=j*segments+(k+1)%segments
            face=(a,b,b+segments,a+segments)
            faces.append(face if axis=='Z' else tuple(reversed(face)))
    bottom=tuple(reversed(range(segments)));top=tuple((len(rows)-1)*segments+k for k in range(segments))
    faces.extend((bottom,top) if axis=='Z' else (tuple(reversed(bottom)),tuple(reversed(top))))
    return mesh(api,name,verts,faces,material,bone)

def strand(api,name,controls,widths,depth,material,bone=5):
    # Lenticular cross sections make broad sculpted hair locks with a subtle ridge.
    data=[(*p,w) for p,w in zip(controls,widths)];rows=sections(data,5);verts=[];faces=[];sides=12
    for j,row in enumerate(rows):
        p=Vector(row[:3]);before=Vector(rows[max(0,j-1)][:3]);after=Vector(rows[min(len(rows)-1,j+1)][:3])
        tangent=(after-before).normalized();width=Vector((1,0,0))
        width=(width-tangent*width.dot(tangent)).normalized();normal=tangent.cross(width)
        for k in range(sides):
            a=k*math.tau/sides
            v=p+width*max(.001,row[3])*math.cos(a)+normal*depth*math.sin(a)
            verts.append(tuple(v))
    for j in range(len(rows)-1):
        for k in range(sides):
            a=j*sides+k;b=j*sides+(k+1)%sides;faces.append((a,b,b+sides,a+sides))
    faces.extend((tuple(reversed(range(sides))),tuple((len(rows)-1)*sides+k for k in range(sides))))
    return mesh(api,name,verts,faces,material,bone)

def stroke(api,name,points,radius,material,bone=5):
    curve=bpy.data.curves.new(name,'CURVE');curve.dimensions='3D';curve.resolution_u=10
    curve.bevel_depth=radius;curve.bevel_resolution=2
    spline=curve.splines.new('BEZIER');spline.bezier_points.add(len(points)-1)
    for v,p in zip(spline.bezier_points,points):v.co=p;v.handle_left_type='AUTO';v.handle_right_type='AUTO'
    obj=bpy.data.objects.new(name,curve);bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active=obj;obj.select_set(True)
    bpy.ops.object.convert(target='MESH');obj=bpy.context.object;obj.select_set(False)
    api['finish'](obj,name,material,bone)
    return obj

def build_character(i,api):
    api['begin']('player' if i==0 else 'npc'+str(i-1))
    mat=api['mat'];wood=api['wood'];white=api['white'];dark=api['dark'];stone=api['stone']
    skins=[(.78,.52,.32),(.75,.49,.29),(.86,.63,.42),(.76,.50,.32),(.83,.58,.40),(.71,.47,.31),(.83,.60,.41),(.75,.51,.32)]
    colors=[(.31,.46,.46),(.40,.48,.31),(.32,.48,.51),(.64,.38,.24),(.70,.50,.34),(.29,.42,.48),(.48,.42,.58),(.48,.52,.31)]
    hairs=[(.22,.15,.10),(.30,.29,.24),(.20,.15,.11),(.26,.16,.10),(.24,.17,.12),(.16,.16,.12),(.31,.20,.12),(.50,.49,.41)]
    skin=mat('skin '+str(i),skins[i]);hair=mat('hair '+str(i),hairs[i]);shirt=mat('cloth '+str(i),colors[i])
    pants=mat('trousers '+str(i),(.19+.02*(i%3),.25,.25))
    torso=[(.386,0,.006,.122,.083),(.422,0,.005,.129,.087),(.470,0,.004,.125,.087),
           (.535,0,.002,.145,.104),(.590,0,.004,.151,.100),(.635,0,.010,.131,.085),
           (.663,0,.012,.088,.064),(.673,0,.012,.061,.054)]
    pelvis=[(.332,0,.010,.096,.065),(.355,0,.013,.134,.087),(.386,0,.009,.140,.093),(.420,0,.006,.125,.082)]
    pelvis_obj=loft(api,'pelvis shaped trousers',pelvis,pants,power=2.35)
    torso_obj=loft(api,'shirt chest waist shoulders',torso,shirt,power=2.45)
    loft(api,'neck transition',[(.650,0,.007,.049,.047),(.681,0,.005,.052,.046),(.713,0,.003,.057,.051)],skin,power=2)
    for side,bone in [(-1,1),(1,2)]:
        x=side*.082;suffix='L' if side<0 else 'R'
        loft(api,'trouser thigh knee calf '+suffix,
             [(.094,x,.010,.041,.048),(.130,x,.013,.048,.055),(.185,x,.009,.055,.061),
              (.234,x,-.009,.052,.057),(.278,x,-.003,.058,.064),(.329,x,.004,.064,.073),(.377,x,.008,.065,.075)],pants,bone,power=2.35)
        shoe=[(-.150,x,.035,.020,.015),(-.140,x,.044,.050,.028),(-.108,x,.050,.063,.035),
              (-.055,x,.052,.061,.039),(.002,x,.061,.052,.052),(.048,x,.065,.048,.057),(.080,x,.052,.037,.041),(.084,x,.047,.017,.022)]
        loft(api,'shoe toe instep heel '+suffix,shoe,wood,bone,power=2.4,axis='Y')
        sole=[(p,x,.015,rx+.001,.008) for p,_,_,rx,_ in shoe]
        loft(api,'shoe sole edge '+suffix,sole,wood,bone,power=2.5,axis='Y')
    for side,bone in [(-1,3),(1,4)]:
        suffix='L' if side<0 else 'R'
        loft(api,'sleeve shoulder upper arm '+suffix,
             [(.515,side*.221,-.006,.044,.051),(.540,side*.218,-.003,.051,.058),
              (.581,side*.206,.001,.060,.067),(.620,side*.184,.006,.060,.065),(.647,side*.166,.008,.036,.043)],shirt,bone,power=2.3)
        loft(api,'continuous arm wrist palm fingers '+suffix,
             [(.331,side*.238,-.025,.014,.015),(.341,side*.240,-.030,.030,.022),
              (.360,side*.241,-.031,.042,.026),(.379,side*.240,-.028,.039,.027),
              (.397,side*.238,-.023,.027,.026),(.423,side*.237,-.017,.037,.035),
              (.458,side*.232,-.013,.043,.039),(.492,side*.225,-.010,.040,.038),(.532,side*.215,-.006,.046,.045)],skin,bone,power=2.1)
        loft(api,'hand thumb '+suffix,
             [(.354,side*.215,-.050,.009,.012),(.369,side*.207,-.051,.016,.017),(.389,side*.217,-.036,.017,.018)],skin,bone,power=2)
    face=[(.690,0,-.010,.043,.052),(.710,0,-.012,.094,.092),(.748,0,-.011,.137,.123),
          (.789,0,-.004,.157,.134),(.837,0,.007,.160,.132),(.882,0,.014,.153,.133),
          (.928,0,.022,.133,.118),(.964,0,.024,.087,.078),(.984,0,.023,.018,.019)]
    def facial_volume(p,angle):
        x,y,z=p
        front=max(0,-math.sin(angle))**8
        nose=.016*math.exp(-((x/.024)**2+((z-.807)/.021)**2))*front
        return x,y-nose,z
    head=loft(api,'face cranium cheeks jaw',face,skin,5,power=2.35,segments=48,displace=facial_volume)
    head_tree=BVHTree.FromPolygons([v.co for v in head.data.vertices],[tuple(p.vertices) for p in head.data.polygons])
    def front(x,z):
        hit,_,_,_=head_tree.ray_cast(Vector((x,-1,z)),Vector((0,1,0)),2)
        return hit.y if hit is not None else -.12
    for side in [-1,1]:
        x=side*.055
        api['ball']('eye',(x,front(x,.831)-.002,.831),(.0105,.006,.017),dark,5)
        stroke(api,'soft brow',[(x-side*.016,front(x-side*.016,.864)-.003,.864),
                                (x,front(x,.868)-.003,.868),(x+side*.016,front(x+side*.016,.866)-.003,.866)],.0023,hair)
        loft(api,'ear pinna '+str(side),[(.795,side*.156,.004,.008,.016),(.813,side*.165,.003,.019,.026),
             (.841,side*.163,.006,.022,.028),(.857,side*.155,.010,.009,.018)],skin,5,power=2)
    stroke(api,'small relaxed smile',[(-.017,front(-.017,.766)-.002,.766),(0,front(0,.761)-.002,.761),(.017,front(.017,.766)-.002,.766)],.0017,hair)
    # Existing short, right-swept hair: a fitted skull shell with a variable hairline,
    # four overlapping tapered locks and the same optional tied back hair/grey temples.
    def sample_face(z):
        for a,b in zip(face,face[1:]):
            if a[0]<=z<=b[0]:
                t=(z-a[0])/(b[0]-a[0]);return tuple(a[k]*(1-t)+b[k]*t for k in range(5))
        return face[-1]
    verts=[];faces=[];rows=15;sides=64
    for row in range(rows):
        t=row/(rows-1)
        for k in range(sides):
            phi=k*math.tau/sides;f=max(0,-math.sin(phi));back=max(0,math.sin(phi))
            hairline=.826+.066*f-.048*back+.006*math.sin(3*phi+.2)
            z=.997-(.997-hairline)*t
            height=min(.982,z)
            direction=Vector((math.cos(phi),math.sin(phi),0))
            hit,_,_,_=head_tree.ray_cast(Vector((direction.x*2,direction.y*2,height)),-direction,4)
            if hit is None:
                _,_,cy,rx,ry=sample_face(height)
                hit=Vector((rx*math.cos(phi),cy+ry*math.sin(phi),height))
            crown=math.sqrt(max(.0001,1-((z-.982)/.015)**2)) if z>.982 else 1
            ripple=1+.012*math.sin(phi*5+t*.8)*math.sin(t*math.pi)
            grooves=0
            for path in [-.22+.8*t,2.65+.65*t]:
                delta=math.atan2(math.sin(phi-path),math.cos(phi-path))
                grooves+=.0055*math.exp(-(delta/.105)**2)*math.sin(t*math.pi)**2
            relief=.012-grooves+.0015*math.cos(3*phi+t)*math.sin(t*math.pi)
            verts.append(((hit.x+direction.x*relief)*crown*ripple,
                          .023+(hit.y-.023+direction.y*relief)*crown*ripple,z))
    for row in range(rows-1):
        for k in range(sides):
            a=row*sides+k;b=row*sides+(k+1)%sides;faces.append((a,a+sides,b+sides,b))
    faces.append(tuple(range(sides)))
    shell=mesh(api,'fitted swept hair shell',verts,faces,hair,5)
    solid=shell.modifiers.new('hairline edge','SOLIDIFY');solid.thickness=.003
    for k in range(4):
        x=-.108+k*.057
        controls=[(x-.005,.944),(x,.933),(x+.020,.905),(x+.036,.870+k*.006)]
        strand(api,'swept hair lock '+str(k),[(px,front(px,z)-(.009+j*.0025),z) for j,(px,z) in enumerate(controls)],
               [.025,.040,.029,.0015],.0075,hair)
    if i in (3,4,7):
        loft(api,'tied back hair',[(.778,0,.145,.025,.031),(.804,0,.159,.083,.066),
             (.847,0,.161,.103,.078),(.889,0,.151,.083,.067),(.927,0,.139,.027,.029)],hair,5,power=2.15)
    if i in (1,7):
        for side in [-1,1]:
            strand(api,'grey temple '+str(side),[(side*.143,-.055,.900),(side*.157,-.054,.868),
                   (side*.157,-.045,.835)], [.010,.012,.006],.005,stone)
    # Curved cloth panels follow the torso; they keep the original apron/straps/pocket.
    body_verts=[];body_faces=[]
    for obj in [pelvis_obj,torso_obj]:
        base=len(body_verts);body_verts.extend(v.co for v in obj.data.vertices)
        body_faces.extend(tuple(base+i for i in p.vertices) for p in obj.data.polygons)
    body_tree=BVHTree.FromPolygons(body_verts,body_faces)
    def body_front(x,z):
        hit,_,_,_=body_tree.ray_cast(Vector((x,-1,z)),Vector((0,1,0)),2)
        return hit.y if hit is not None else -.06
    def cloth(name,profile,material,offset=.009):
        verts=[];faces=[];columns=12
        for z,cx,w in sections(profile,3):
            for k in range(columns+1):
                x=cx+w*(2*k/columns-1);verts.append((x,body_front(x,z)-offset,z))
        rows=len(verts)//(columns+1)
        for j in range(rows-1):
            for k in range(columns):
                a=j*(columns+1)+k;faces.append((a,a+1,a+columns+2,a+columns+1))
        obj=mesh(api,name,verts,faces,material,0)
        solid=obj.modifiers.new('cloth edge thickness','SOLIDIFY');solid.thickness=.003
        return obj
    if i in (0,1,3,4,7):
        apron=mat('apron '+str(i),(.59,.59,.40) if i!=4 else (.85,.76,.56))
        cloth('fitted work apron',[(.346,0,.119),(.395,0,.124),(.445,0,.117),(.535,0,.103),(.616,0,.089)],apron)
        for side in [-1,1]:cloth('apron strap '+str(side),[(.548,side*.076,.012),(.602,side*.084,.012),(.655,side*.079,.012),(.666,side*.054,.012)],apron,.012)
        cloth('apron pocket',[(.443,0,.049),(.477,0,.055),(.510,0,.055)],shirt,.016)
    else:
        for side in [-1,1]:
            verts=[(side*.014,-.066,.671),(side*.090,-.068,.651),(side*.063,-.106,.619),(side*.024,-.099,.651)]
            obj=mesh(api,'folded collar '+str(side),verts,[(0,1,2,3)] if side>0 else [(3,2,1,0)],white,0)
            solid=obj.modifiers.new('folded cloth thickness','SOLIDIFY');solid.thickness=.004
    if i==5:
        api['cylinder']('work cap',(0,0,1.0),.176,.07,shirt,32,5)
        loft(api,'work cap visor',[(-.205,0,.979,.025,.006),(-.185,0,.981,.105,.010),
             (-.135,0,.984,.132,.012),(-.078,0,.986,.108,.011)],shirt,5,power=2.6,axis='Y')
