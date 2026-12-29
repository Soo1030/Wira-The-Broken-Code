"""Original patrol interceptor, wheel and authorized sidearm barrel, centimetres, mounted facing +X."""
import bpy,math,sys,random,wave,struct
from pathlib import Path
from mathutils import Vector
dest=Path(__file__).resolve().parents[2]/'Saved/CombatArt/Build'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=.01
mats=[bpy.data.materials.new(n) for n in ('Carbon','Steel','Blue','Gold')]
def tint(i):
    o=bpy.context.object
    o.data.materials.append(mats[i])
    return o
def hull(loc,size,i,angle=0,bevel=2):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc)
    o=tint(i);o.scale=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    o.rotation_euler.y=math.radians(angle)
    b=o.modifiers.new('chamfer','BEVEL');b.width=bevel;b.segments=3
    bpy.ops.object.modifier_apply(modifier=b.name)
def bar(a,b,r,i):
    v=Vector(b)-Vector(a)
    bpy.ops.mesh.primitive_cylinder_add(vertices=14,radius=r,depth=v.length,location=(Vector(a)+Vector(b))*.5)
    o=tint(i);o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
def ring(R,r,i,y=0):
    bpy.ops.mesh.primitive_torus_add(major_radius=R,minor_radius=r,major_segments=40,minor_segments=12,rotation=(math.pi/2,0,0),location=(0,y,0))
    tint(i)
def emit(name):
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.join()
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    bpy.context.object.name=name
    bpy.ops.export_scene.fbx(filepath=str(dest/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
    bpy.ops.object.delete()
ring(24,8,0);ring(17,3,1)
for s in (-1,1):ring(19,1.2,2,s*5)
bar((0,-10,0),(0,10,0),7,1)
for i in range(8):bar((0,0,0),(16*math.sin(i*.785),0,16*math.cos(i*.785)),1.5,1)
emit('SM_RushWheel')
hull((-4,0,42),(92,29,35),0,-5,6);hull((7,0,36),(54,32,19),1,0,4)
hull((25,0,63),(42,36,28),0,-14,8);hull((-15,0,68),(52,31,10),0,1,4)
hull((-51,0,74),(41,25,12),1,12,4);hull((-71,0,78),(4,20,4),3,10)
hull((56,0,77),(43,35,20),1,20,5);hull((47,0,91),(33,25,6),0,36)
hull((77,0,72),(5,29,6),2,18)
for s in (-1,1):
    bar((-65,11*s,32),(-8,11*s,43),4,1);bar((-62,11*s,33),(-34,11*s,69),2,2)
    bar((65,11*s,32),(43,11*s,88),3,1);bar((65,11*s,32),(55,11*s,58),3.2,2)
    bar((45,0,86),(35,29*s,92),2.4,1);bar((35,19*s,92),(35,32*s,92),3,0)
    hull((19,18*s,59),(48,4,9),2,-21);hull((-38,s*17,34),(42,7,9),0,10)
    bar((-4,11*s,31),(-4,27*s,31),2,1)
    hull((27,18*s,50),(34,5,7),0,-21)
emit('SM_RushBike')
hull((0,0,0),(38,8,9),0,0,1.4);hull((5,0,4),(32,7,3),1)
hull((-10,0,-8),(7,5,15),0,16,1)
bar((14,0,0),(29,0,0),3,1);bar((26,0,0),(31,0,0),3.6,0)
hull((-4,0,7),(9,4,3),0)
for s in (-1,1):
    hull((3,s*4.1,1),(23,.5,1),3,0,.16)
    for i in range(5):hull((7+i*2,s*3.8,-2),(1,1,3.5),1,-16,.2)
emit('SM_PulseKit')
rng=random.Random(48)
for name,length in [('Rev',1.5),('Skid',.58),('Arc',1.8),('Punch',.21),('Surge',.54),('Blast',.29)]:
    with wave.open(str(dest/('S_'+name+'.wav')),'wb') as f:
        f.setparams((1,2,24000,0,'NONE','NONE'))
        phase=0;buf=[];noise=0
        for i in range(round(length*24000)):
            t=i/24000;q=t/length;k=math.sin
            noise=.75*noise+.25*rng.uniform(-1,1)
            phase+=math.tau*(42+q*96+9*k(t*23))/24000
            a={'Rev':(.2+.6*q)*(k(phase)+.55*k(phase*2.02)+.65*k(phase*4)+noise*.8),
                'Arc':(.12+.36*q)*(k(phase*5)+k(phase*5.11)+noise*1.8),
                'Skid':(.4*k(phase*9)+noise*2)*(1-q),
                'Punch':(k(t*(780-q*320))+noise*2)*math.exp(-q*5),
                'Surge':(k(phase*4)*k(t*112)+noise*3)*(1-q),
                'Blast':(k(phase*2)+noise*4+k(phase*14)*.6)*math.exp(-q*5)}[name]
            buf.append(int(math.tanh(a)*min(1,100*q,20-20*q)*20000))
        f.writeframes(struct.pack('<%dh'%len(buf),*buf))
