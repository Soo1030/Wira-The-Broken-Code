import bpy,json,numpy as np
from pathlib import Path
out=Path('Saved/Finale').resolve()
d=Path('D:/Downloads')
def wipe():bpy.ops.wm.read_factory_settings(use_empty=True)
def motion(f):
 wipe()
 bpy.ops.import_scene.fbx(filepath=str(f),ignore_leaf_bones=False)
 obj=next(a for a in bpy.context.scene.objects if a.type=='ARMATURE')
 act=obj.animation_data.action
 a,b=map(int,act.frame_range)
 sk=list(obj.pose.bones)
 ids=[x.name.split(':')[-1] for x in sk]
 frames=[]
 for i in range(a,b+1):
  bpy.context.scene.frame_set(i)
  frames.append([list(obj.matrix_world@x.head) for x in sk])
 data=dict(name=f.stem,first=a,last=b,fps=bpy.context.scene.render.fps,ids=ids,frames=frames,bind=[list(obj.matrix_world@x.bone.head_local)for x in sk])
 (out/(f.stem+'.json')).write_text(json.dumps(data))
 print('MOTION',f.stem,len(frames),len(ids),ids[:5],flush=True)
for k in ['Idle Aiming','Hit Reaction','Reaction','Dying','Kicking','Being Electrocuted','Brutal Assassination','Standard Walk']:
 try:motion(d/(k+'.fbx'))
 except Exception as e:print('FAIL',k,e,flush=True)
for name,f in [('suzuki',d/'2017_suzuki_gsx-r_600.glb'),('rifle',next((out/'Source').glob('*.fbx')))]:
 wipe()
 if name=='rifle':bpy.ops.import_scene.fbx(filepath=str(f))
 else:bpy.ops.import_scene.gltf(filepath=str(f))
 info=[]
 for o in bpy.context.scene.objects:
  if o.type!='MESH':continue
  v=np.array([list(o.matrix_world@p.co) for p in o.data.vertices])
  info.append([o.name,len(v),len(o.data.polygons),[s.name for s in o.material_slots],v.min(0).round(4).tolist(),v.max(0).round(4).tolist()])
  np.save(out/(name+str(len(info)-1)+'.npy'),v)
 (out/(name+'.json')).write_text(json.dumps(info))
 print('SURVEY',name,len(info),flush=True)
