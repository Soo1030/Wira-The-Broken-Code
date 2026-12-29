"""Offline retarget pass. All coordinates in UE mesh-space cm. The original takes remain loadable."""
import math,sys,json
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parents[1]/'Library'))
import retarget as rt
from motion import Rig,curve,axes,orient,turn,sides,X,Y,Z,V,Q,root
vis=root.parent/'Visual'
keys=vis/'Keys';keys.mkdir(exist_ok=True)
digits=json.loads((vis/'poses.json').read_text())
catalog={}
base_plan=rt.plan
def plans(tag):
 d=base_plan(tag)
 if tag=='VIP':d.update(Left=('Steel__Steel_Attack_GuardBreak_A',5,30,.7),Right=('Steel__Steel_Attack_Melee_C',8,26,.7))
 if tag=='Cable':d.update(Left=('Riktor__Ability_ShockingPunch_v3',11,30,.7),Right=('Riktor__Ability_Hook_Cast',18,44,.7))
 if tag=='Rover':d.update(Rest=('Khaimera__E_Ability_Throw',0,4,2.6),Left=('Shinbi__Ability_AttackWolves_Cast_L',6,26,.7),Right=('Khaimera__E_Ability_Throw',12,26,.7))
 if tag=='MatRempit':d.update(Right=('Crunch__Ability_Combo_04',7,23,.7),Walk=('FengMao__Jog_Fwd',0,26,.82))
 return d
rt.plan=plans
def angle(a,b):return math.degrees(2*math.acos(min(1,abs(a.normalized().dot(b.normalized())))))
def sample(file):
 _,bones,*data=file.read_text().splitlines()
 for line in data:
  t,*v=map(float,line.split())
  yield V(v[:3]),{n:Q((v[10*i+6],*v[10*i+3:10*i+6])).normalized() for i,n in enumerate(bones.split())}
def pose(name,n,rig):
 w,x,y,z=digits[name][n]
 if 'Thumb' in n and name in ('Fist','Guard'):
  i=int(n[-1])-1
  w,x,y,z=turn(X,[15,40,23][i])@turn(Y,[9,-7,-15][i]*(1 if n.startswith('Left') else -1))
 # axial vector when mirroring Blender Y
 # The Blender pose delta follows the imported local bind rotation. Dropping
 # the bind here straightens off-axis phalanges when UE evaluates the track.
 return rig.bind[n]@rig.world[n].inverted()@Q((w,-x,y,-z))@rig.world[n]
def adjust(rig,action,t,h,q):
 tag=rig.tag;view=tag=='Visor';ride=action in ('Ride','Rush','Brake')
 aiming=action in ('Rifle','Aim','Fire','Stun','StunAim','StunFire')
 strike=action in ('Left','Right','Palm')
 if ride:h.z=89.5+.35*math.sin(t*math.tau)
 if view and action in ('Hurt','Shock','KickL','KickR'):
  h.z=rt.bounded(h.z,86,99)
 # Crunch's body twist can carry the striking shoulder past camera centre.
 # Keep the source arm curve, but fit the torso to the camera-space shoulder span.
 source_targets=rig.fk(h,q)[0]
 if view and action in ('Left','Right','Guard'):
  for n in ('Hips','Spine','Spine1','Spine2'):
   q[n]=rig.bind[n].slerp(q[n],.20)
  h.x*=.22;h.y*=.34
 pts,w=rig.fk(h,q)
 def put(b,r):
  nonlocal pts,w
  q[b]=(w[rig.parent[b]].inverted()@r).normalized()
  pts,w=rig.fk(h,q)
 def reach(a,b,c,target,pole):
  u,v=rig.loc[b].length,rig.loc[c].length
  axis=target-pts[a];d=rt.bounded(axis.length,abs(u-v)+.2,u+v-.24)
  axis.normalize()
  x=(d*d+u*u-v*v)/(2*d)
  low=(pole-axis*axis.dot(pole)).normalized()
  for n,goal in [(a,axis*x+low*math.sqrt(max(0,u*u-x*x))),(b,None)]:
   if goal is None:goal=pts[a]+axis*d-pts[b]
   ref=rig.rest[b if n==a else c]-rig.rest[n]
   put(n,orient(ref,goal)@rig.world[n])
 for s,k in sides:
  a,b,c=[s+v for v in ('Arm','ForeArm','Hand')]
  active=(k==1)==(action=='Left')
  pulse=curve(t,[(0,0),(.17,0),(.39,1),(.49,1),(.8,0),(1,0)]) if strike and active else 0
  if view:
   # keep the off-hand out of the attack corridor and the camera outside both sleeves
   guard=V((k*18,31,140))
   tgt=source_targets[c].copy()
   if action in ('Guard','Left','Right'):
    sh=s+'Shoulder'
    toward=V((k*.89,.35+.33*pulse,-.26))
    put(sh,orient(rig.rest[a]-rig.rest[sh],toward)@rig.world[sh])
   if action in ('Guard','Left','Right'):
    # Reproject the authored arc into view space. Preserve the authored shoulder and impact frames.
    if active and strike:
     tgt=tgt.lerp(curve(t,[(0,guard),(.17,V((k*25,23,133))),(.29,V((k*18,39,142))),(.4,V((k*6,77,151))),(.49,V((k*6,74,150))),(.69,V((k*23,34,136))),(1,guard)]),.66)
    else:tgt=tgt.lerp(guard,.59)
   elif aiming:
    stun=action.startswith('Stun')
    tgt=V(((-10 if stun else -7) if k>0 else -18, (39 if stun else 47) if k>0 else (36 if stun else 30),135 if stun else 131))
    if action.endswith('Aim'):tgt+=V((12,0,6))
    if action.endswith('Fire'):tgt+=curve(t,[(0,0),(.16,1),(.55,.32),(1,0)])*V((0,-5,3))
   elif action in ('Hurt','Shock','KickL','KickR','Walk'):
    v=pts[c]-pts[a]
    tgt=guard+V((k*5,0,-7))+v*.18
   if action not in ('Fall','Cuff'):
    if not aiming:
     tgt.x=k*rt.bounded(k*tgt.x,6,34)
     tgt.y=max(18,tgt.y)
    reach(a,b,c,tgt,V((k*.72,-.94,-1)))
  elif ride:
   reach(s+'UpLeg',s+'Leg',s+'Foot',V((k*21,-19,36)),V((k*.38,1,0)))
   put(s+'Foot',orient(rig.rest[s+'ToeBase']-rig.rest[s+'Foot'],V((k*.15,1,-.28)))@rig.world[s+'Foot'])
   reach(a,b,c,V((k*28,36,99)),V((k*.97,-1,-.23)))
  elif action=='Palm' and k<0:
   preload=curve(t,[(0,0),(.18,.78),(.26,.75),(.4,0),(1,0)])
   goal=pts[c].lerp(V((-70,-5,163)),preload)
   reach(a,b,c,goal,V((-1,-1,-.8)))
  if view and action=='Cuff':continue
  axis=(pts[c]-pts[b]).normalized()
  # Anatomical neutral hand frame. Wira's open glove tangent differs from the forearm in bind pose.
  if view:
   forward=rig.rest[c+'Middle1']-rig.rest[c]
   normal=V((k,0,.59))
   if aiming:
    goal=V((-.35*k,1,.09)) if k<0 else V((-.45,1,.12))
    dorsal=V((k,0,-.82 if k>0 else 0))
   else:
    goal=axis.lerp(V((-k*.26,1,.3)),.48+.4*pulse)
    dorsal=V((k*(.77-.64*pulse),0,.92+.08*pulse))
   want=axes(dorsal,goal)@axes(normal,forward).inverted()@rig.world[c]
   # Share pronation with forearm about its own axis. No change to the wrist target.
   neutral=orient(rig.rest[c]-rig.rest[b],axis)@rig.world[b]
   diff=want@(neutral@rig.bind[c]).inverted()
   if diff.w<0:diff.negate()
   roll=2*math.atan2(V((diff.x,diff.y,diff.z)).dot(axis),diff.w)
   put(b,Q(axis,rt.bounded(roll*.64,-1.34,1.34))@neutral)
   put(c,want)
  elif ride:
   want=axes(Z,Y-.21*Z)@axes(Z,rig.rest[c+'Middle1']-rig.rest[c]).inverted()@rig.world[c]
   put(c,want)
  elif action not in ('Shock','Hurt','Impact'):
   # Remove inherited axial spin from the old FK solver. Maintain the palm-thrust extension.
   q[c]=rig.bind[c].copy()
   if action=='Palm' and k<0:
    tilt=turn(X,53*pulse)
    q[c]=w[b].inverted()@tilt@w[b]@q[c]
  if view:
   style=('Support' if k>0 else ('Stun' if action.startswith('Stun') else 'Rifle')) if aiming else ('Hit' if action in ('Shock','Hurt','Fall') else 'Relaxed' if action in ('Cuff','Walk','Ready') else 'Guard')
   for n in digits[style]:
    if n.startswith(c):
     curl=.78 if style=='Guard' else (.55 if style in ('Rifle','Stun') and 'Index' in n else .24 if style=='Support' else 0)
     q[n]=pose(style,n,rig).slerp(pose('Fist',n,rig),max(pulse,curl))
 return h,q
def refine(rig,action,frames):
 # Parallel transport the elbow plane, then distribute the remaining roll through recovery.
 N=len(frames)-1
 if rig.tag!='Visor' and action not in ('Ride','Rush','Brake'):
  for side,k in sides:
   a,b,c=[side+n for n in ('Arm','ForeArm','Hand')]
   old=frames[-1][1][a],frames[-1][1][b]
   for i in range(1,len(frames)):
    q=frames[i][1];prev=frames[i-1][1]
    wrist=q[a]@q[b]@rig.loc[c]
    q[a]=(orient(prev[a]@rig.loc[b],q[a]@rig.loc[b])@prev[a]).normalized()
    q[b]=(orient(prev[b]@rig.loc[c],q[a].inverted()@wrist)@prev[b]).normalized()
   for bone,end in zip((a,b),old):
    delta=frames[-1][1][bone].inverted()@end
    for j,(_,q) in enumerate(frames):
     q[bone]=q[bone]@Q().slerp(delta,curve(j/N,[(0,0),(.5,0),(1,1)]))
 contact=round(N*.4)
 if action!='Cuff':
  for j in range(2):
   for n in rig.names:
    if not n.endswith(('Arm','Hand','Shoulder','Spine2')):continue
    src=[q[n] for _,q in frames]
    for i in range(1,N):
     if contact==i and action in ('Left','Right','Throw','Palm'):continue
     frames[i][1][n]=src[i].slerp(src[i-1].slerp(src[i+1],.5),.4)
  for step in [1,-1]:
   for i in range(contact+step,N+1 if step>0 else -1,step):
    a=frames[i-step][1];b=frames[i][1]
    for n in rig.names:
     d=angle(a[n],b[n])
     if d>33:b[n]=a[n].slerp(b[n],33/d)
 return frames
def run():
 for tag in ('Visor','VIP','Rover','Cable','MatRempit'):
  view=tag=='Visor'
  rig=Rig((vis if view else root)/'Rigs'/(tag+'.txt'))
  base='Guard' if view else tag
  target=rt.Target(root/'Rigs'/(base+'.txt'))
  plan=plans(base)
  actions=list(plan)
  if view:actions+=['Stun','StunAim','Rifle','Aim','Fire','StunFire','Ready','KickL','KickR','Hurt','Shock','Cuff','Fall','Walk']
  if tag=='MatRempit':actions+=['Ride','Rush','Brake']
  for action in actions:
   src={'StunAim':'Aim','StunFire':'Fire'}.get(action,action)
   if src in plan:
    clip,peak,end,secs=plan[src]
    count=round(secs*30)
    raw=[target.pose(src,math.sin(math.pi*i/count)**2 if tag=='Rover' and src=='Rest' else i/count) for i in range(count+1)]
    meta=dict(source=rt.clip(clip)[0],peak=peak,end=end)
   else:
    f=root/'Keys'/('A_Fin_'+base+'_'+src+'.txt')
    raw=list(sample(f));count=len(raw)-1
    meta=dict(source='/Game/Wira/Campaign/Combat/Takes/'+f.stem)
   frames=[]
   for i,(h,q) in enumerate(raw):
    q={**rig.bind,**q}
    if action=='Cuff':frames.append((h,q))
    else:frames.append(adjust(rig,action,i/count,h,q))
   frames=refine(rig,action,frames)
   rig.pose=lambda _,t:frames[round(t*count)]
   rig.export(action,count/30,keys,'A_Vis_')
   worst=max((round(angle(a[n],b[n]),2),i,n) for i,((_,a),(_,b)) in enumerate(zip(frames,frames[1:])) for n in rig.names)
   wrist='LeftHand' if action=='Left' else 'RightHand'
   p=rig.fk(*frames[round(.4*count)])[0][wrist]
   print('CHECK',tag,action,worst,tuple(round(v,1) for v in p))
   catalog['A_Vis_'+tag+'_'+action]=dict(**meta,frames=count+1,max_step_deg=worst,wrist_at_40pct=list(p))
 (vis/'mapping.json').write_text(json.dumps(catalog,indent=2))
if __name__=='__main__':run()
