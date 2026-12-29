"""Derive the PC view mesh from the unbent Wira export, in cm. No game data writes."""
from pathlib import Path
import sys,math
sys.path.insert(0,str(Path(__file__).parent))
from topology import *
from mathutils import Vector as V,Quaternion as Q
o,r,p=load('Hero')
o.name='SkinVisor'
r.name='Armature'
bm=bmesh.new();bm.from_mesh(o.data)
# Cut in the upper sleeve, away from the elbow. Keep the boots for kicks.
def crop(v):
 x,y,z=p[v.index]
 return (abs(x)>26 and 82<z<149) or (z<78 and abs(x)<27)
bmesh.ops.delete(bm,geom=[v for v in bm.verts if not crop(v)],context='VERTS')
# Trim stranded shells at the cut and close the new boundaries.
pool=set(bm.verts)
while pool:
 g=set();q=[next(iter(pool))]
 while q:
  v=q.pop()
  if v not in pool:continue
  g.add(v);pool.remove(v);q.extend(e.other_vert(v) for e in v.link_edges)
 if len(g)<100 and any(e.is_boundary for v in g for e in v.link_edges):bmesh.ops.delete(bm,geom=list(g),context='VERTS')
edges=[e for e in bm.edges if e.is_boundary]
caps=bmesh.ops.holes_fill(bm,edges=edges,sides=0)['faces']
print('CAPS',len(edges),len(caps))
bmesh.ops.triangulate(bm,faces=list(caps))
bm.to_mesh(o.data);bm.free()
fingers={
'Thumb':[(49,-7.5,100),(47.9,-8.8,97),(48,-8.9,94),(48.3,-9,90.9)],
'Index':[(54.2,-7.3,95.4),(55,-7.25,91.9),(55.2,-7.5,88.9),(54.7,-7.5,85.9)],
'Middle':[(54.7,-4.3,95.1),(55,-4.2,91.6),(54.7,-4.3,88.5),(54.1,-4.3,85.7)],
'Ring':[(54.5,-1.4,95.3),(54.6,-1.25,92),(53.9,-1.35,89.4),(52.9,-1.5,86.8)],
'Pinky':[(53.4,.9,95.7),(52.8,.85,92.9),(52.2,.7,90.5),(51.5,.6,88.5)]}
sides=[('Left',1),('Right',-1)]
bpy.context.view_layer.objects.active=r
bpy.ops.object.mode_set(mode='EDIT')
for s,k in sides:
 for d,chain in fingers.items():
  b=r.data.edit_bones[s+'Hand']
  for i in range(3):
   a=b;b=r.data.edit_bones.new(s+'Hand'+d+str(i+1))
   b.parent=a
   b.head,b.tail=[r.matrix_world.inverted()@V((x*k,y,z)) for x,y,z in chain[i:i+2]]
   b.use_connect=i>0
bpy.ops.object.mode_set(mode='OBJECT')
for b in r.data.bones:
 if not o.vertex_groups.get(b.name):o.vertex_groups.new(name=b.name)
def smooth(x):
 t=max(0,min(1,x));return t*t*(3-2*t)
def paint(v,w):
 for g in list(v.groups):o.vertex_groups[g.group].remove([v.index])
 for n,a in w.items():
  if a>.00001:o.vertex_groups[n].add([v.index],a,'REPLACE')
for v in o.data.vertices:
 x,y,z=o.matrix_world@v.co
 s,k=sides[x<0];x*=k
 if z<80:continue
 hand=s+'Hand'
 if x<37 or z>117:
  # Isolate sleeve from residual torso weights.
  w={o.vertex_groups[g.group].name:g.weight for g in v.groups if o.vertex_groups[g.group].name in (s+'Arm',s+'ForeArm')}
  paint(v,{n:a/sum(w.values()) for n,a in w.items()} if sum(w.values())>.02 else {s+'Arm':1})
  continue
 if z>102:
  a=smooth((3.6+.45*(x-47.78)-.89*(z-105.7))/7.2)
  paint(v,{hand:a,s+'ForeArm':1-a})
  continue
 # Separate digit columns below the webs, interpolate weights along each phalanx.
 d='Thumb' if x<51 and y<-4.8 and z>90 else ('Index' if y<-5.71 else 'Middle' if y<-2.77 else 'Ring' if y<-.18 else 'Pinky')
 w={};rem=1;prev=hand
 for i,(_,_,h) in enumerate(fingers[d][:3]):
  width=1.55 if i==0 else 1.12
  a=smooth((h-z+width)/(2*width))
  w[prev]=rem*(1-a);rem*=a
  prev=hand+d+str(i+1)
 w[prev]=rem
 paint(v,w)
# Diffuse the web seam on connected triangles only. Distal pads stay on their digit.
nbr=[set() for v in o.data.vertices]
for e in o.data.edges:
 i,j=e.vertices;nbr[i].add(j);nbr[j].add(i)
for iteration in range(3):
 patch={}
 for v in o.data.vertices:
  x,y,z=o.matrix_world@v.co
  if abs(x)<40 or not (90<z<102) or not nbr[v.index]:continue
  w={}
  for j in [v.index,*nbr[v.index]]:
   for g in o.data.vertices[j].groups:
    n=o.vertex_groups[g.group].name
    w[n]=w.get(n,0)+g.weight*(.42 if j==v.index else .58/len(nbr[v.index]))
  w=dict(sorted(w.items(),key=lambda t:-t[1])[:4])
  patch[v.index]={n:a/sum(w.values()) for n,a in w.items()}
 for j,w in patch.items():paint(o.data.vertices[j],w)
counts={b.name:0 for b in r.data.bones}
for v in o.data.vertices:
 assert abs(sum(g.weight for g in v.groups)-1)<.001
 for g in v.groups:
  if g.weight>.4:counts[o.vertex_groups[g.group].name]+=1
print('WEIGHTS',counts)
assert min(c for n,c in counts.items() if n[-1].isdigit() and 'Hand' in n)>8
bpy.ops.object.select_all(action='DESELECT');o.select_set(True);r.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(out/'SK_Visor.fbx'),use_selection=True,object_types={'MESH','ARMATURE'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',use_armature_deform_only=True,add_leaf_bones=False,axis_forward='-Y',axis_up='Z',bake_anim=False,use_mesh_modifiers=False,mesh_smooth_type='FACE',path_mode='STRIP')
# Curl in reference anatomical space. Thumb opposition uses a separate plane.
poses={'Relaxed':([17,19,11],[12,12,8]),'Guard':([60,67,39],[17,33,24]),'Fist':([69,79,43],[25,45,23]),'Stun':([56,65,33],[17,37,28]),'Rifle':([61,69,35],[20,39,25]),'Support':([43,42,26],[14,30,18]),'Hit':([9,16,9],[7,8,6])}
data={}
for j,(name,(angles,opp)) in enumerate(poses.items()):
 data[name]={}
 for s,k in sides:
  for d in fingers:
   for i in range(3):
    n=s+'Hand'+d+str(i+1)
    bend=angles[i]
    if d=='Index' and name in ['Stun','Rifle']:bend=[17,30,26][i]
    if d in ['Ring','Pinky']:bend-=[7,3,3][i]
    q=Q((0,1,0),math.radians(k*bend)) if d!='Thumb' else Q((1,0,0),math.radians(opp[i]))@Q((0,1,0),math.radians(k*[21,1,-10][i]))
    data[name][n]=list(q)
    pb=r.pose.bones[n];ref=r.data.bones[n].matrix_local.to_quaternion()
    pb.rotation_quaternion=ref.inverted()@q@ref
    pb.keyframe_insert('rotation_quaternion',frame=1+10*j)
 bpy.context.scene.timeline_markers.new(name,frame=1+10*j)
(out/'poses.json').write_text(json.dumps(data,indent=1))
scene=bpy.context.scene;scene.frame_end=61;scene.frame_set(21)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Wira_Hands.blend'))
scene.render.engine='BLENDER_WORKBENCH'
scene.display.shading.light='STUDIO';scene.display.shading.color_type='SINGLE'
scene.display.shading.show_cavity=True;scene.display.shading.cavity_type='BOTH'
scene.render.resolution_x=416;scene.render.resolution_y=390;scene.render.resolution_percentage=100
data=bpy.data.cameras.new('Check');cam=bpy.data.objects.new('Check',data);scene.collection.objects.link(cam)
scene.camera=cam;data.type='ORTHO';data.ortho_scale=19;data.clip_start=.1;data.clip_end=70
for i,vec in enumerate([(42,-25,4),(-34,-26,-8),(-16,11,-37)]):
 point=V((51,-3,98))
 cam.location=point+V(vec)
 cam.rotation_euler=(point-cam.location).to_track_quat('-Z','Y').to_euler()
 scene.render.filepath=str(out/('fist%d.png'%i))
 bpy.ops.render.render(write_still=True)
