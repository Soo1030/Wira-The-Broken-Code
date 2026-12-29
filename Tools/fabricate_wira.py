"""WIRA fabrication kit. Run in an isolated Blender --background --factory-startup.
Centimetres, object origin at installation datum. Never open or touch artist files.
"""
from pathlib import Path
import bpy,bmesh,json,math
from mathutils import Matrix,Vector
from math import sin,cos,tau,radians
out=Path(__file__).resolve().parents[1]/'Saved'/'Foundry'
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.scale_length=.01
# Vertex colour encodes finish and metalness in one draw per fabricated mesh.
ink={'coat':(57,79,97,134),'iron':(96,120,136,188),'bright':(178,198,205,190),
 'black':(21,30,41,36),'boot':(37,46,52,0),'ivory':(214,218,196,45),
 'gold':(252,152,40,50),'red':(197,50,33,30),'blue':(35,108,178,50),
 'aqua':(55,214,232,30),'glass':(10,29,41,30),'wire':(214,115,51,205)}
A='iron';B='coat';D='black';S='bright';Y='gold';P='boot';W='ivory';T='aqua'
parts=[]
def box(x,y,z,dx,dy,dz,c=B,bevel=.55,a=0):
    bm=bmesh.new()
    bmesh.ops.create_cube(bm,size=1)
    bm.transform(Matrix.Diagonal((dx,dy,dz,1)))
    if bevel:
        bmesh.ops.bevel(bm,geom=list(bm.edges),offset=min(bevel,min(dx,dy,dz)*.26),segments=1,affect='EDGES')
    bm.transform(Matrix.Translation((x,y,z)) @ Matrix.Rotation(radians(a),4,'X'))
    parts.append((bm,c))
def rod(start,end,r,c=A,n=12):
    p,q=Vector(start),Vector(end);v=q-p
    bm=bmesh.new()
    bmesh.ops.create_cone(bm,cap_ends=True,cap_tris=False,segments=n,radius1=r,radius2=r,depth=v.length)
    bm.transform(Matrix.Translation((p+q)/2) @ v.to_track_quat('Z','Y').to_matrix().to_4x4())
    parts.append((bm,c))
def disc(x,y,z,r,c=A,d=1,n=16):
    rod((x,y,z),(x+d,y,z),r,c,n)
def pipe(points,r,c=P):
    for i,(a,b) in enumerate(zip(points,points[1:])):
        rod(a,b,r,c)
        if i:
            v=(Vector(b)-Vector(a)).normalized()*.65*r
            rod(Vector(a)-v,Vector(a)+v,r*1.18,A)
manifest={}
def save(name):
    mesh=bpy.data.meshes.new(name)
    verts=[];faces=[];paints=[]
    for bm,c in parts:
        bmesh.ops.triangulate(bm,faces=list(bm.faces))
        bm.normal_update()
        bm.verts.index_update()
        if bm.calc_volume(signed=True)<0:bmesh.ops.reverse_faces(bm,faces=list(bm.faces))
        off=len(verts)
        verts.extend((v.co.x,-v.co.y,v.co.z) for v in bm.verts)
        for f in bm.faces:
            faces.append([off+v.index for v in reversed(f.verts)])
            paints.append(c)
        bm.free()
    parts.clear()
    mesh.from_pydata(verts,[],faces)
    mesh.update(calc_edges=True)
    assert not mesh.validate(verbose=True),name
    mesh.uv_layers.new(name='Fabrication')
    col=mesh.color_attributes.new(name='Finish',type='BYTE_COLOR',domain='CORNER')
    uv=mesh.uv_layers['Fabrication']
    for face,c in zip(mesh.polygons,paints):
        axis=max(range(3),key=lambda i:abs(face.normal[i]))
        for idx in face.loop_indices:
            v=mesh.vertices[mesh.loops[idx].vertex_index].co
            uv.data[idx].uv=(v[(axis+1)%3]*.01,v[(axis+2)%3]*.01)
            col.data[idx].color_srgb=[t/255 for t in ink[c]]
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True);bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',
        apply_unit_scale=True,add_leaf_bones=False,bake_anim=False,colors_type='SRGB',use_triangles=False)
    manifest[name]=dict(triangles=len(mesh.loop_triangles),min=[round(min(v[i] for v in verts),2) for i in range(3)],
        max=[round(max(v[i] for v in verts),2) for i in range(3)])
    print('FOUNDRY',name,manifest[name])
def vents(x,y,z,count,w,pitch):
    for j in range(count):
        box(x,y,z+j*pitch,1,w,pitch*.53,D,0)
def screen(w=68):
    box(9,0,11,7,w+6,28,A,2)
    box(13,0,11,2,w+2,24,D,.5)
    for s in (-1,1):
        for z in (0,22):disc(14,s*(w*.5-1),z,.72,S,.68,8)
def foot(width):
    box(-6,0,-84,45,width+6,9,P,2)
    box(-6,0,-78,41,width+3,5,A,1)
def case(w,colour=B):
    foot(w)
    box(-9,0,-30,33,w,98,colour,3)
    for s in [-1,1]:
        box(-6,s*(w*.5-1.5),-30,39,5,93,A,1.2)
        for z in [-70,-15,12]:disc(13,s*(w*.5-1.5),z,1.25,D,1.2,8)
    box(-7,0,21,38,w+4,7,A,1.8)
    screen(w-4)
def keyboard(x,y,z):
    box(x,y,z,17,49,3,A,1)
    for r in range(3):
        for j in range(10):
            box(x-5+r*4,y-20+j*4.45,z+2.1,3.25,3.7,1.7,(Y if j==9 else P if r!=2 else D),0)
def pole():
    foot(46)
    box(-9,0,-40,21,25,75,A,3)
    box(2,0,-45,2,13,56,D)
    for i in [-1,1]:
        rod((-6,i*15,-74),(-6,i*15,-16),2.1,B)
    box(-6,0,-9,38,68,10,'blue',2)
# Patrol, two different police instruments
pole()
box(-4,0,11,29,74,35,'blue',4);screen()
for s in (-1,1):
    box(-3,s*36,9,36,6,38,P,1)
    box(15,s*36,14,1,3,13,W)
box(16,0,-11,15,37,4,P)
for y in (-10,10):box(24,y,-11,1,13,3,'red',0)
disc(14,0,-26,7,S,3)
save('SM_PatrolReader')
pole()
box(-6,0,11,32,67,31,B,3);screen(62)
for s in (-1,1):
    x=-10;y=s*28
    rod((x,y,25),(x,y,36),4,S)
    rod((x,y,36),(x,y,61 if s>0 else 51),1.4,P)
    rod((x,y,36),(x,y,41),1.6,Y)
disc(-14,0,39,16,A,5,24);disc(-8,0,39,13,'blue',2,24);disc(-6,0,39,8,D,1,24);disc(-5,0,39,4,T,8)
pipe([(-9,-32,-7),(-10,-32,-41),(-9,-22,-54),(-9,0,-54)],2.2,'blue')
save('SM_PoliceUplink')
# Relief container with reinforced corners, cross, scan head and sliding shutter
foot(86)
box(-6,0,-47,45,86,64,W,4)
for y in (-40,40):
    for x in (-25,13):box(x,y,-47,10,11,64,B,1.5)
    box(18,y,-47,2,7,23,'gold')
    for z in (-68,-26):disc(18,y,z,1.35,A,1,8)
for z in (-70,-21):
    box(-5,0,z,50,92,6,A,1)
box(16,0,-46,3,62,39,D)
for i in range(7):box(18,-24+i*8,-46,1,5,31,'blue',0)
box(-6,0,-14,51,94,10,B,2)
box(-6,0,-7,48,89,5,W,1)
box(-4,0,9,26,66,30,B,2);screen(60)
box(-3,0,26,25,69,5,'gold',1.4)
box(10,0,29,2,42,4,D)
for i in range(9):box(12,-17+i*4,29,1,1,3,W,0)
save('SM_AidSupply')
box(0,0,0,5,63,38,B,1.5)
box(3,0,0,1,53,32,W)
for w,h in [(7,22),(22,7)]:box(4,0,0,1,w,h,'red',0)
for y in [-26,26]:box(4,y,0,3,4,20,A)
save('SM_AidShutter')
# Distribution enclosure with three independent fuse rails
case(78)
box(9,0,-38,3,68,65,D,1)
for i,y in enumerate([-21,0,21]):
    for z in (-59,-18):
        box(13,y,z,10,15,12,A,1.2)
        disc(18,y,z,3,P,1.5)
    for s in [-1,1]:
        pipe([(12,y+s*4,-59),(11,y+s*7,-67),(10,y+s*7,-76)],1.2,('red','blue',Y)[i])
    if i!=1:
        rod((14,y,-53),(14,y,-24),4,W)
        for z in [-50,-31]:rod((14,y,z),(14,y,z+4),4.7,'wire')
for y in [-41,41]:
    pipe([(-5,y,18),(-5,y*1.11,10),(-5,y*1.11,-66),(-5,y,-76)],2.4,P)
save('SM_GridFault')
rod((0,0,-14),(0,0,14),4,Y)
for z in [-14,10]:rod((0,0,z),(0,0,z+4),4.7,S)
save('SM_FuseLink')
# Data workstation
foot(70)
box(-12,0,-44,34,58,64,B,3)
box(6,0,-48,4,49,48,A)
for i in range(4):
    box(10,0,-66+i*11,7,43,8,D)
    box(14,-17,-66+i*11,1,5,2,Y)
    vents(14,3,-68+i*11,2,27,3)
box(-1,0,-13,61,90,7,A,2);keyboard(19,0,-8)
box(-5,0,15,26,85,43,B,3);screen(76)
for y in [-40,40]:box(10,y,14,6,4,39,S)
box(9,0,30,6,70,6,D)
for i in range(13):box(13,-30+i*5,30,2,3,2,A,0)
save('SM_DispatchDesk')
# Air handler with separate impeller and calibrated dial
case(82)
disc(8,0,-39,32,D,3,32);disc(11,0,-39,30,S,2,32);disc(13,0,-39,27,P,1,32)
for y in (-43,43):
    pipe([(-4,y,-75),(-4,y*1.12,-68),(-4,y*1.12,7),(-4,y,16)],3.2,Y)
for j in range(12):
    y,z=cos(j*tau/12)*29,sin(j*tau/12)*29-39
    disc(13,y,z,.95,D,1,8)
disc(-10,0,37,15,B,12,32);disc(2,0,37,12,W,1,32)
for i in range(11):
    a=tau*(i/15-.08)
    disc(3,10*cos(a),37+10*sin(a),.82,'red' if i>7 else D,.6,8)
save('SM_AirMonitor')
for i in range(7):
    a=i*tau/7
    box(0,14*cos(a),14*sin(a),3,21,8,A,1.4,i*360/7-18)
disc(-3,0,0,6,Y,7,16);disc(4,0,0,2,D,1)
save('SM_Impeller')
# Open junction and severed conductors. The sliding sleeve bridges both ports.
case(90)
box(9,0,-37,3,78,60,D)
for s in [-1,1]:
    pipe([(9,s*30,-75),(13,s*30,-52),(13,s*24,-40),(13,s*14,-40)],5.6,P)
    rod((13,s*23,-40),(13,s*14,-40),8,A)
    rod((13,s*16,-40),(13,s*13,-40),8.3,Y)
    for j,col in enumerate(['red','blue',Y]):
        r=(j-1)*3.3
        rod((13,s*13,-40+r),(13,s*7,-40+r*1.4),1.6,col)
        rod((13,s*7,-40+r*1.4),(13,s*(4-j),-40+r*1.8),.8,'wire')
    box(13,s*24,-15,4,24,7,A)
    vents(16,s*24,-16,2,18,2.7)
box(11,0,-31,2,5,49,B)
save('SM_CableJunction')
box(0,0,0,21,38,20,A,3)
for s in [-1,1]:box(0,s*14,0,22,5,21,Y,1)
box(11,0,0,2,16,4,D)
save('SM_Bypass')
# Twin levers, container hatch and cargo identification terminal
case(84,Y)
box(9,0,-46,4,68,53,B,1.5)
for i in range(-3,4):box(13,i*9,-48,4,5,45,A)
for y in [-24,24]:
    rod((17,y,-69),(17,y,-30),1.65,D)
    box(19,y,-49,4,4,8,Y)
box(8,0,-12,40,86,9,D,1.4)
for y in [-32,32]:
    box(20,y,-6,11,12,4,A)
    rod((20,y,-5),(30,y,9),1.6,P)
    rod((30,y-4,9),(30,y+4,9),3,'red')
for y in range(-3,4):box(19,y*6,-6,6,4,4,S if y!=3 else Y)
save('SM_CargoControl')

# Shell cassette. Fits a 240 cm bay. X+ is the finished face.
box(-6,0,225,12,237,440,D,2)
for z,h in [(58,95),(211,198),(368,101)]:
    box(0,0,z,8,217,h,B,3)
    box(4,0,z,4,192,h-19,A,1.5)
    box(6,0,z,4,180,h-30,B,1.4)
    for y in (-97,97):
        for j in (-1,1):disc(6,y,z+j*(h/2-10),2.25,S,1.7,8)
for s in (-1,1):
    box(10,101*s,216,13,11,354,D,2)
    box(11,101*s,194,14,12,94,A)
    box(11,101*s,140,15,13,9,Y)
box(7,0,49,7,146,56,D,1)
vents(12,0,27,8,137,6.4)
for i in [-1,1]:box(13,i*39,49,4,4,56,A)
for i in range(-3,4):box(11,i*20,357,8,8,32,D,1,-22)
save('SM_Bulkhead')
for y in [-8,8]:
    box(9,y,213,20,10,425,A,1.6)
    box(21,y,195,5,3,323,D)
for z in [37,312,399]:
    box(13,0,z,31,32,38,B,3)
    box(29,0,z,2,21,15,Y,.3)
    for y in [-12,12]:disc(28,y,z,2,D,3,8)
box(20,0,21,48,38,38,P,3)
for z in (76,95,114):box(23,0,z,3,23,8,'gold',.5,-15)
# Inboard diagonal above the player's head
rod((9,0,359),(107,0,463),12,A,8)
rod((17,0,356),(116,0,462),4,B)
save('SM_LoadRib')
for i in [-1,0,1]:
    z=i*14
    rod((7,-120,z),(7,120,z),5.6,A if i else Y)
    for y in [-102,0,102]:rod((7,y-5,z),(7,y+5,z),7.4,D)
for y in (-99,99):box(12,y,0,8,9,51,B)
save('SM_ServiceTrunk')
box(0,0,-5,235,237,10,B,3)
box(0,0,.4,219,220,2,A,1)
box(0,0,1.3,205,206,1.3,B,.3)
for s in [-1,1]:
    for j in [-1,1]:
        rod((97*s,97*j,1.6),(97*s,97*j,2.3),3.4,D,8)
    for j in range(-5,6):box(111*s,15*j,1.68,4,7,.4,D,0)
save('SM_DeckPlate')
# Console armature surrounds the existing world panel. Nothing projects over its hit surfaces.
for s in [-1,1]:
    y=125*s
    box(-8,y,-1,33,26,217,A,4)
    box(8,y,-1,7,19,186,B,1.8)
    for z in [-89,66]:
        box(11,y,z,6,24,35,D)
        vents(15,y,z-13,6,20,5)
    box(-12,y,-123,69,42,26,B,4)
    box(-12,y,-137,75,49,9,A,1)
    for z in range(-42,37,16):box(14,y,z,6,12,6,Y,1,22)
box(-11,0,110,34,272,14,B,2)
box(6,0,111,5,180,7,A,1)
box(-10,0,-113,30,218,16,B)
save('SM_ConsoleYoke')
# World display frame
for s in (-1,1):
    box(0,0,134*s,16,592,19,A,2)
    box(9,0,134*s,4,478,12,D,1)
    box(0,288*s,0,18,19,264,B,2)
    for t in (-1,1):
        box(4,284*s,120*t,21,39,48,A,3)
        for j in [-1,1]:disc(14,s*284,t*120+j*14,3,D,2,8)
        box(15,284*s,120*t,4,26,9,Y)
    for i in range(-3,4):box(10,287*s,i*17,6,12,6,Y,.6,25)
save('SM_AssistFrame')
# Rack with patch bays and coolers
box(0,0,0,44,150,247,A,4)
for y in (-39,39):
    box(21,y,0,9,68,227,D,2)
    for i in range(7):
        z=-90+30*i
        box(25,y,z,9,60,24,B,1.8)
        vents(31,y-8,z-6,4,36,4)
        box(31,y+21,z,3,9,12,A)
        box(33,y+21,z,2,6,6,Y if i%2 else T)
save('SM_ArchiveRack')
# Manifold with paired gauges and pump flanges
box(0,0,0,24,166,234,D,4)
for s in (-1,1):
    y=42*s
    rod((20,y,-120),(20,y,120),16,A,16)
    for z in (-95,-56,66,101):rod((20,y,z),(20,y,z+12),22,Y,16)
    disc(20,y,9,37,B,29,24);disc(48,y,9,31,S,4,24);disc(52,y,9,27,D,1,24)
    for j in range(10):
        a=j*.48-.65
        disc(53,y+23*cos(a),9+23*sin(a),1.75,T if j<7 else 'red',1,8)
    box(55,y-6,17,2,3,23,W,.4,34)
    disc(56,y,9,5,Y)
save('SM_Manifold')
# Surface-mounted kit. Local +X faces the operator. The break/lock is at the datum.
# SM_LinkHalo is skinned by WiraPuzzleVisuals, no extra postprocessing.
for j in range(48):
    t=tau*j/48
    if j%8!=7:
        rod((98*cos(t),98*sin(t),0),(98*cos(t+tau/48),98*sin(t+tau/48),0),1.6,T,6)
    if j%4==0:
        rod((85*cos(t),85*sin(t),0),(95*cos(t),95*sin(t),0),1.5,T,6)
save('SM_LinkHalo')
def studs(x,y,z,r=1.3):
    disc(x,y,z,r,S,1.3,8)
    box(x+1.4,y,z,.22,r*1.25,.35,D,0,32)
def rail(x,y,z,w,h):
    box(x,y,z,8,w,h,B,1.6)
    for s in (-1,1):
        for u in (-1,1):
            studs(x+4,y+s*(w/2-4),z+u*(h/2-4))
def lcd(z,y=0):
    box(4,y,z,15,59,18,P,1.5)
    box(11,y,z,3,56,16,A)
    for k in (-1,1):studs(12.5,y+k*26,z,.85)
def clamp(y,z,x=0):
    box(x-11,y,z,20,6,25,A)
    rod((x,y-3,z),(x,y+3,z),8,S)
    for s in (-1,1):studs(x-1,y,z+s*10)
# Switchgear at the edge of a corrugated freight unit. A clipped feeder
# continues up the second container and around the lip to spotlight 378.
rail(-23,-107,8,71,102)
box(-6,-107,8,28,61,87,A,2)
box(9,-107,8,4,57,82,B)
lcd(23,-107)
vents(12,-107,-22,6,39,4)
for s in (-1,1):box(12,-107+s*26,1,1,3,22,Y,0)
pipe([(-25,-125,139),(-8,-125,139),(-8,-125,51)],4)
pipe([(1,-80,0),(1,-32,0)],6.8)
pipe([(1,32,0),(1,147,0),(1,176,12),(1,189,40),(1,189,97),(1,205,119),
      (1,230,126),(1,676,126),(1,729,132),(-6,750,157),(-6,762,173),
      (-76,787,173),(-131,812,173),(-131,990,173),(-131,1004,134)],6.8)
for y in (-60,55,125):clamp(y,0)
for y in (239,327,399,448,527,640):clamp(y,126)
# Rubber gaiters, braid and copper tips, with a real gap between the tips.
for s in (-1,1):
    def barrel(a,b,r,c):
        rod((1,s*a,0),(1,s*b,0),r,c,20)
    barrel(23,40,9,P)
    for j in range(3):barrel(26+j*4,28+j*4,9.8,A)
    barrel(20,25,10.2,Y)
    barrel(18,21,8.3,D)
    for i,c in enumerate(['red',Y,'blue']):
        h=i-1
        pipe([(2,s*20,h*4.4),(3,s*13,h*6),(4,s*(10+i),h*7)],1.95,c)
        for k in (-1,0,1):
            rod((4+k*.64,s*(11+i),h*7),(5+k*.62,s*(6+i+k*.51),h*8+k*.58),.55,'wire',7)
save('SM_WestFeeder')
rod((0,-24,0),(0,24,0),12.5,B,24)
for s in (-1,1):
    for d,r,c in [(13,13,A),(18,14,Y),(22,12,S)]:rod((0,s*d,0),(0,s*(d+3),0),r,c,20)
box(12,0,0,4,23,12,P,1.1)
for i in (-1,0,1):box(14,6*i,0,1,3,6,T,.2)
save('SM_LineCoupler')
# Duct rises above the west container and turns into the existing rooftop assembly.
rail(-22,0,3,132,111)
box(-10,0,0,26,120,101,B,3)
box(-7,0,53,24,76,7,S)
pipe([(-3,0,45),(-3,0,169),(-3,0,202),(-11,0,221),(-29,0,236),(-83,0,236)],20,A)
for z in (52,82,129,177,196):
    rod((-3,0,z),(-3,0,z+5),22.2,B,24)
for y in (-51,51):
    pipe([(-27,y,-84),(4,y,-84),(5,y,-72),(5,y,66),(3,y,77),(-30,y,77)],5.6,Y)
    for z in (-63,-38,38,58):rod((5,y,z),(5,y,z+4),6.5,S)
box(7,51,4,14,21,27,P,2)
for k in range(6):box(15,51,-4+3*k,2,13,1.3,A,0)
pipe([(8,47,13),(7,42,31),(7,22,36)],2.4,'blue')
disc(3,0,0,33,D,5,40)
disc(8,0,0,31,S,4,40)
disc(12,0,0,27,P,1,40)
for i in range(12):studs(12,29*cos(tau*i/12),29*sin(tau*i/12),1)
for j in range(7):box(22,0,(j-3)*7,1.6,2*math.sqrt(28**2-((j-3)*7)**2),.85,A,.15)
disc(2,0,48,17,P,11,32)
disc(13,0,48,15,S,1,32)
disc(14,0,48,13,W,1,32)
for i in range(13):
    a=radians(-60+10*i)
    disc(15,10.8*sin(a),48+10.8*cos(a),1.25,'red' if i<4 else T if i<10 else D,.6,9)
disc(15,0,48,2,B,3)
lcd(-43)
save('SM_SampleDuct')
# Two hasps grip the existing cargo ribs. Bolt withdraws into the near housing.
for s in (-1,1):
    rail(-19,s*36,3,47,63)
    rod((-8,s*44,-101),(-8,s*44,119),4.5,S,14)
    for h in (-97,-36,36,115):
        box(-14,s*44,h,18,17,8,A)
        studs(-4,s*44,h)
    box(-6,s*32,0,26,27,36,Y,2)
    box(7,s*32,0,4,23,27,B)
    for z in (-10,10):studs(10,s*32,z)
box(-11,0,30,15,85,24,B)
lcd(30)
box(-7,0,-26,18,42,18,D)
for j in range(13):box(3,j*2.6-16,-26,1,.6+j%3*.63,10,W,0)
save('SM_DockHasp')
box(0,0,0,12,80,14,S,2)
box(6,0,0,3,31,11,D)
for k in range(5):box(8,k*5-10,0,1,3,9,Y,0,-20)
save('SM_LatchBar')
# Cart-mounted aid case with a sliding bolt and a receipt roll.
box(-15,0,1,49,76,47,W,3)
box(-15,0,24,53,78,6,'blue',2)
for y in (-33,33):
    box(-13,y,2,55,7,49,B)
    for h in (-18,21):studs(14.5,y,h)
for x in (-33,2):box(x,0,-23,9,73,5,A)
lcd(13)
for y in (-21,21):box(13,y,-8,10,13,18,A)
box(-4,0,28,28,34,5,P)
rod((-4,-16,35),(-4,16,35),5,W)
box(6,0,32,22,26,1,W)
for j in range(5):box(5+j*2,0,32.6,1,14+(j%2)*6,.2,D,0)
for y in (-21,21):
    box(-10,y,28,6,17,2,'red')
    box(-10,y,28,18,6,2,'red')
save('SM_StockSeal')
# Brick wall switchboard. Insulated overhead branch runs to both surveyed lamp columns.
rail(-23,0,2,94,105)
box(-9,0,3,23,84,95,A,2)
box(3,0,-7,4,76,65,D)
lcd(34)
for i,y in enumerate([-24,0,24]):
    for z in (-22,22):
        box(11,y,z,13,15,14,A)
        disc(17,y,z,4,'wire',2)
    if i!=1:
        rod((15,y,-15),(15,y,15),4,W)
        for z in (-15,9):rod((15,y,z),(15,y,z+6),5,Y)
    pipe([(10,y,-29),(11,y,-34),(11,y+6,-44),(11,y+6,-58),(-30,y+6,-58)],2.6,['blue','red',Y][i])
for y in (-24,24):
    pipe([(-1,y,47),(-1,y,142),(-5,y,152),(-5,0,160)],3.6,P)
    for z in (75,122):box(-12,y,z,32,13,6,A)
pipe([(-5,0,160),(-5,0,201),(6,14,212),(39,178,197),(47,225,205),(45,374,182),
      (37,535,177),(30,706,185),(27,845,205)],4,P)
for x,y in ((47,225),(27,845)):
    rod((x,y,192),(x,y,214),11,A,20)
    rod((x,y,202),(x,y,208),12,Y,20)
save('SM_LampRelay')
# Retractable CCTV head, hinged wall bracket and shipment reader.
rail(-24,0,14,73,113)
box(-9,0,-7,24,69,72,B,3)
lcd(4)
box(6,0,-17,16,50,15,A)
box(14,0,-17,4,39,5,D)
for j in range(10):box(4,-24+j*5,-34,2,2,8,P,0)
pipe([(-22,39,0),(-8,45,12),(-8,45,64),(-9,31,78),(-9,0,78)],3,P)
pipe([(-27,0,60),(14,0,60),(26,0,71),(26,0,84)],5,A)
disc(-30,0,60,15,B,14,20)
box(-6,0,85,42,10,8,A)
pipe([(-7,-24,-42),(-7,-24,-74),(-33,-24,-80)],3,P)
save('SM_WatchBracket')
box(8,0,11,57,33,24,W,3)
box(10,0,23,65,39,5,A,1.4)
disc(36,0,11,13,D,3,24)
disc(39,0,11,10,B,4,24)
disc(43,0,11,8,'glass',1,24)
disc(44,1,13,3,T,1,16)
for s in (-1,1):
    box(3,s*17,10,27,2,11,P)
    for j in range(6):box(-8+j*4,s*18,10,1,1,9,A,0)
save('SM_WatchEye')
# Police modules bolt into the facade rail. Continuous signal harness between units.
for radio in (False,True):
    rail(-20,0,0,79,48)
    box(-6,0,0,32,69,39,'blue' if not radio else B,3)
    lcd(4)
    box(10,0,-11,7,45,7,D)
    for s in (-1,1):box(12,31*s,0,2,3,28,T)
    if radio:
        for s in (-1,1):
            rod((-6,s*23,19),(-6,s*23,67+s*9),2,P)
            rod((-6,s*23,19),(-6,s*23,31),3.8,A)
        disc(-14,0,47,19,A,6,24);disc(-8,0,47,15,'blue',2,24);disc(-6,0,47,8,T,6)
        pipe([(-7,0,18),(-7,0,46)],3.2,A)
    else:
        pipe([(-9,28,2),(-9,392,2)],3.2,'blue')
        for y in range(60,390,70):box(-16,y,2,23,5,14,A)
        box(12,0,-18,22,37,5,A)
    save('SM_SealRadio' if radio else 'SM_PoliceSeal')

# A proud bezel clears the outer radius of the elbow. Its ticks face the player.
disc(10,0,48,17.5,P,11,36)
disc(21,0,48,17,S,3,36)
disc(24,0,48,15.3,D,1,36)
disc(25,0,48,14.2,W,1,36)
for i in range(17):
    a=radians(-80+10*i)
    c='red' if i<5 else 'blue' if i>11 else 'aqua'
    y,z=sin(a),cos(a)
    rod((26.2,9.5*y,48+9.5*z),(26.2,13*y,48+13*z),1.04,c,8)
    if not i%2:disc(26,8*y,48+8*z,.64,D,.85,8)
box(26,0,41,1,9,3,A,.15)
disc(26,0,48,2.3,B,3,16)
save('SM_GaugeBezel')
(out/'kit.json').write_text(json.dumps(manifest,indent=1))
