from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).parent))
from perform import *
rig=Rig(vis/'Rigs/Visor.txt')
for action in ('Guard','Left','Right','Aim','Rifle','Stun','KickR'):
 arr=list(sample(keys/('A_Vis_Visor_'+action+'.txt')))
 for t in ([.18,.32,.40,.54,.72] if action in ('Left','Right') else [0]):
  pts,w=rig.fk(*arr[round((len(arr)-1)*t)])
  print(action,t,[[tuple(round(x,1) for x in pts[s+n]) for n in ['Arm','ForeArm','Hand']] for s,k in sides])
  if action=='Guard':
   for n in rig.names:
    if n.startswith('LeftHand'):print(n,[round(x,1) for x in pts[n]])
