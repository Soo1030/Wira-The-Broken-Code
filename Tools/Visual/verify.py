"""Portable, read-only integrity checks. Does not evaluate the Unreal renderer."""
import json,math,hashlib,re
from pathlib import Path
v=Path('Saved/Visual')
a=Path('Content/Wira/Campaign/Combat')
d=json.loads((v/'mapping.json').read_text())
base=json.loads((v/'prior.json').read_text())
def sha(f):return hashlib.sha256(Path(f).read_bytes()).hexdigest()
assert len(d)==41
for path,digest in base['hash'].items():assert digest==sha(path),path
print('Unchanged pre-existing packages',len(base['hash']),'maps',sum(p.endswith('.umap') for p in base['hash']))
all_frames=0
for n,desc in d.items():
 path,keys,*frames=(v/'Keys'/(n+'.txt')).read_text().splitlines()
 tag,action=n.split('_')[2:]
 rig=(v if tag=='Visor' else v.parent/'Finale')/'Rigs'/(tag+'.txt')
 mesh,*ref=rig.read_text().splitlines()
 assert mesh==path and [r.split()[0] for r in ref]==keys.split()
 assert len(frames)==desc['frames']
 assert all((a/'Takes'/(k+n+'.uasset')).is_file() for k in ('','M_'))
 all_frames+=len(frames)
 for j,row in enumerate(frames):
  t,*values=map(float,row.split())
  assert abs(t-j/30)<1e-5 and len(values)==len(ref)*10 and all(map(math.isfinite,values))
  for i,b in enumerate(ref):
   val=values[10*i:10*i+10]
   if i:assert math.dist(val[:3],list(map(float,b.split()[2:5])))<.0001
   assert abs(sum(c*c for c in val[3:7])-1)<.00001
 if action!='Cuff':assert desc['max_step_deg'][0]<=33.05,(n,desc)
 if tag=='Visor':
  assert len(ref)==52
  for s in ('Left','Right'):
   for digit in ['Thumb','Index','Middle','Ring','Pinky']:
    parent=s+'Hand'
    for k in (1,2,3):
     bone=s+'Hand'+digit+str(k)
     assert int(ref[keys.split().index(bone)].split()[1])==keys.split().index(parent)
     parent=bone
 if n=='A_Vis_Visor_Cuff':
  _,old,*before=Path('Saved/Finale/Keys/A_Fin_Guard_Cuff.txt').read_text().splitlines()
  for x,y in zip(before,frames,strict=True):
   for i,b in enumerate(old.split()):
    k=keys.split().index(b)
    p=list(map(float,x.split()[10*i+4:10*i+8]));q=list(map(float,y.split()[10*k+4:10*k+8]))
    assert abs(abs(sum(x*y for x,y in zip(p,q)))-1)<.00001
print('Frame count',all_frames,'matching reference lengths, normalized keys, mirrored digit hierarchy, transferred cuff rotations')
for name,kind in json.loads((v/'migrated.json').read_text()).items():
 assert (Path('Content')/(name[6:]+'.uasset')).is_file()
 assert name.startswith('/Game/Paragon') and '/FX/' in name
 assert kind not in ('World','Skeleton','SkeletalMesh','Blueprint')
print('Local FX packages present')
for path in ['Source/Wira/AI/WiraSignatures.cpp','Source/Wira/Combat/WiraCombatComponent.cpp']:
 s=Path(path).read_text()
 assert 'M_Field' not in s and '4,.28,.02' not in s and 'TEXT("Cube")' not in s
print('No legacy solid attack warning paths in signatures or player shot')
