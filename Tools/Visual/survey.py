from pathlib import Path
import bpy,sys,numpy as np
sys.path.insert(0,str(Path(__file__).parents[1]/'Finale'))
from motion import Rig,root
for tag in ('Visor','MatRempit','Rover','Cable','VIP'):
 rig=Rig((root.parent/'Visual' if tag=='Visor' else root)/'Rigs'/(tag+'.txt'))
 print(tag,{n:tuple(round(x,1) for x in p) for n,p in rig.rest.items() if n.startswith('Left') and ('Hand' not in n or n.endswith(('Hand','Thumb1','Index1','Middle1','Pinky1')))})
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.scale_length=.01
bpy.ops.import_scene.fbx(filepath=str(root/'Build/SM_FinFrame.fbx'))
for o in bpy.context.scene.objects:
 if o.type!='MESH':continue
 p=np.array([tuple(o.matrix_world@v.co) for v in o.data.vertices])
 print(o.name,len(p),p.min(0),p.max(0))
 a=p[(p[:,2]>80)&(p[:,0]>15)&(p[:,0]<60)&(p[:,1]>21)]
 if len(a):print('GRIP',len(a),a.min(0),a.max(0),np.median(a,0))
 for x in [-25,-20,32,40]:
  a=p[(abs(p[:,0]-x)<3)&(abs(p[:,1])<15)]
  if len(a):print(x,a[:,2].max())
