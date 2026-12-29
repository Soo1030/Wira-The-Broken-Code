import bpy,sys,bmesh,numpy as np,json
from pathlib import Path
root=Path(__file__).resolve().parents[2]
out=root/'Saved/Visual'
def load(name):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.context.scene.unit_settings.system='METRIC'
 bpy.context.scene.unit_settings.scale_length=.01
 bpy.ops.import_scene.fbx(filepath=str(root/('Saved/CombatArt/Build/SK_'+name+'.fbx')),use_anim=False,ignore_leaf_bones=False)
 o=next(i for i in bpy.context.scene.objects if i.type=='MESH')
 r=next(i for i in bpy.context.scene.objects if i.type=='ARMATURE')
 p=np.array([tuple(o.matrix_world@v.co) for v in o.data.vertices])
 return o,r,p
if __name__=='__main__':
 for name in ['Guard','Hero']:
  o,r,p=load(name)
  print(name,len(p),len(o.data.polygons),len(r.data.bones),p.min(0),p.max(0),list(o.scale),list(r.scale))
  print('HAND',[(b.name,tuple(round(v,2) for v in r.matrix_world@b.head_local)) for b in r.data.bones if 'Hand' in b.name])
  print('groups',[v.name for v in o.vertex_groups])
  if name=='Hero':
   for k in [1,-1]:
    a=p[(p[:,0]*k>40)&(p[:,2]<112)&(p[:,2]>68)]
    if not len(a):continue
    a[:,0]*=k
    print('BOUNDS',len(a),a.min(0),a.max(0))
    np.save(out/('hand%d.npy'%k),a)
    for z in range(109,74,-1):
     d=a[abs(a[:,2]-z)<.51]
     if not len(d):continue
     def proj(samples,start,n):
      q=np.bincount(np.clip(np.int32((samples-start)*2),0,n-1),minlength=n)
      return ''.join(' .-+*#@'[min(6,t)] for t in q)
     print(z,proj(d[:,0],40,40),proj(d[:,1],-17,60))
