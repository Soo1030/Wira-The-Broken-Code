from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).parent))
from topology import *
o,r,p=load('Hero')
edges=[e.vertices[:] for e in o.data.edges]
for k in [1,-1]:
 a=p.copy();a[:,0]*=k
 for z in [102,100,98,97,96,95,94,93,92,90,89,88,87]:
  active=np.flatnonzero((a[:,0]>42)&(a[:,2]<z))
  sets={i:[] for i in active}
  for i,j in edges:
   if i in sets and j in sets:sets[i].append(j);sets[j].append(i)
  comps=[]
  while sets:
   q=[next(iter(sets))];group=[]
   while q:
    i=q.pop()
    if i in sets:group.append(i);q.extend(sets.pop(i))
   if len(group)<5:continue
   v=a[group]
   line=v[v[:,2]>z-1.15]
   if len(line):
    comps.append([len(group),*[round(float(b),1) for b in line[:,:2].mean(0)],round(float(v[:,2].min()),1)])
  print(k,z,comps)
from mathutils import Vector
scene=bpy.context.scene
scene.render.engine='BLENDER_WORKBENCH'
scene.display.shading.light='STUDIO'
scene.display.shading.color_type='SINGLE'
scene.display.shading.show_cavity=True
scene.display.shading.cavity_type='BOTH'
scene.render.resolution_x=540;scene.render.resolution_y=640;scene.render.resolution_percentage=100
data=bpy.data.cameras.new('Check');cam=bpy.data.objects.new('Check',data);scene.collection.objects.link(cam)
scene.camera=cam;data.type='ORTHO';data.ortho_scale=26;data.clip_start=.1;data.clip_end=55
for i,vec in enumerate([(45,-5,15),(-37,-21,-9),(22,-40,10)]):
 point=Vector((51,-2,97))
 cam.location=point+Vector(vec)
 cam.rotation_euler=(point-cam.location).to_track_quat('-Z','Y').to_euler()
 scene.render.filepath=str(out/('source%d.png'%i))
 bpy.ops.render.render(write_still=True)
