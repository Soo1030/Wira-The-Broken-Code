"""Offline mesh-space retarget, using the project's exported bind transforms.
Run from Blender in background after sample.py. Never writes UE packages."""
import sys,math,json
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Finale'))
from motion import Rig,curve,orient,turn,sides,X,Y,Z,V,Q,root
out=root.parent/'Library'
keys=out/'Keys'
keys.mkdir(exist_ok=True)
clips={}
def clip(name):
    if name not in clips:
        o=json.loads((out/'Samples'/(name+'.json')).read_text())
        assert 'AAT_NONE' in o['additive']
        frames=[dict(zip(o['use'],map(V,f))) for f in o['frames']]
        clips[name]=o['source'],frames
    return clips[name]
def bounded(x,lo,hi):return max(lo,min(hi,x))
def angle(d):return math.degrees(math.atan2(d.y,d.x))
def at(frames,n):
    n=bounded(n,0,len(frames)-1)
    i=int(n)
    return {k:v.lerp(frames[min(i+1,len(frames)-1)][k],n-i) for k,v in frames[i].items()}
def plan(tag):
    actions={'Left':('Crunch__Ability_Combo_01',7,21,.7),'Right':('Crunch__Ability_Combo_02',6,20,.7)}
    if tag in ('Hero','Guard'):
        actions.update(Guard=('Crunch__Idle_Combat',0,275,275/30))
    elif tag=='VIP':
        actions.update(Rest=('Steel__Steel_Idle_Combat',0,149,149/30),Walk=('Steel__Steel_Jog_Fwd',0,24,1.05),
            Palm=('Steel__Steel_Attack_Melee_A',5,25,2.5),Charge=('Riktor__Ability_Hook_Cast',14,46,1.8),
            Brace=('Steel__Steel_Ability_ShieldBlock_Deploy',0,6,1.2))
    elif tag=='Rover':
        actions.update(Throw=('Khaimera__E_Ability_Throw',12,32,1.1),Walk=('Khaimera__Jog_Fwd',0,60,2.65),
                       Retreat=('Shinbi__Jog_Bwd',0,19,.72))
    elif tag=='Cable':
        actions.update(Charge=('Riktor__Ability_ShockingPunch_v3',10,30,1.8),Rest=('Riktor__Idle_Combat',0,151,151/30),
                       Walk=('Riktor__Jog_Fwd',0,46,2.35))
    elif tag=='MatRempit':
        actions['Left']=('Crunch__Ability_DashingCross',14,33,.7)
    return actions

class Target(Rig):
    def pose(self,action,t):
        source,peak,end,duration=plan(self.tag)[action]
        _,frames=clip(source)
        assert end<len(frames)
        player=self.tag in ('Guard','Hero')
        walk=action in ('Walk','Retreat')
        brace=action=='Brace'
        palm=action=='Palm'
        throw=action=='Throw'
        charge=action=='Charge'
        punch=action in ('Left','Right')
        active=1 if action=='Left' else -1
        contact=curve(t,[(0,0),(.29,0),(.4,1),(.5 if palm else .43,1),(.64,0),(1,0)]) if peak else 0
        # Remap only time. Source reach coincides with the existing combat clock.
        if peak:
            hold=.49 if palm else .4
            n=t/.4*peak if t<.4 else peak+max(0,t-hold)/(1-hold)*(end-peak)
            blend=curve(t,[(0,0),(.11,1),(.59,1),(.97,0)])
        elif brace:
            n=min(end,t*end/.46)
            blend=curve(t,[(0,.05),(.16,.82),(.67,1),(1,.1)])
        else:
            n=end*t
            blend=1
        # Smooth short stylized one-frame reversals before applying the constraints.
        a=at(frames,n)
        if peak:
            step=.68 if punch or palm else .4
            left,right=at(frames,n-step),at(frames,n+step)
            for k,v in a.items():a[k]=v*.60+(left[k]+right[k])*.20
        if charge and self.tag=='Cable':
            a={k[:-2]+('_l' if k.endswith('_r') else '_r') if k.endswith(('_l','_r')) else k:V((-v.x,v.y,v.z)) for k,v in a.items()}
        scale=self.size
        h,rot=super().pose('Rest' if walk else action,t)
        guide,_=self.fk(h,rot)
        old={k:v/scale for k,v in guide.items()}
        def put(j,q):
            nonlocal pts,w
            par=self.parent[j]
            rot[j]=(w[par].inverted()@q if par else q).normalized()
            pts,w=self.fk(h,rot)
        def aim(j,k,d):put(j,orient(pts[k]-pts[j],d)@w[j])
        def reach(j,k,l,dest,pole):
            axis=dest*scale-pts[j]
            r,s=self.loc[k].length,self.loc[l].length
            d=bounded(axis.length,abs(r-s)+.08,r+s-.10)
            axis.normalize()
            u=(d*d+r*r-s*s)/(2*d)
            v=(pole-axis*axis.dot(pole)).normalized()
            aim(j,k,axis*u+v*math.sqrt(max(0,r*r-u*u)))
            aim(k,l,pts[j]+axis*d-pts[k])
        # Translation of a travelling clip is in-place. Preserve the source load, lean and twist.
        hip=a['pelvis']
        upper=a['upperarm_l']-a['upperarm_r']
        lower=a['thigh_l']-a['thigh_r']
        spine=a['neck_01']-hip
        yaw=bounded(angle(upper),-65,65)
        yaw0=bounded(angle(lower),-42,42)
        lean=bounded(math.degrees(math.atan2(spine.y,spine.z)),0,34)
        roll=bounded(math.degrees(math.atan2(spine.x,spine.z)),-20,20)
        weight=blend*(.43 if player and not peak else .74)
        if peak:
            h.x+=scale*blend*bounded(hip.x*.18,-4,4)
            h.y+=scale*blend*bounded((hip.y-frames[0]['pelvis'].y)*.11,-3,6)
            h.z+=scale*blend*bounded((hip.z-frames[0]['pelvis'].z)*.12,-4,3)
        else:
            h.x+=scale*bounded(hip.x*.32,-5,5)
            h.z+=scale*bounded((hip.z-frames[0]['pelvis'].z)*.56,-9,8)
        pts,w=self.fk(h,rot)
        for j,f in [('Hips',0),('Spine',.35),('Spine1',.7),('Spine2',1),('Neck',.12)]:
            heading=yaw0+(yaw-yaw0)*f if j!='Neck' else yaw*.14
            q=turn(Z,heading)@turn(Y,roll*f)@turn(X,-lean*f)@self.world[j]
            put(j,w[j].slerp(q,weight))
        for side,k in sides:
            suffix='_l' if k>0 else '_r'
            def src(name):return a[name+suffix]
            leg,knee,foot,toe=[side+n for n in ('UpLeg','Leg','Foot','ToeBase')]
            if walk:
                for j,l,b,c in [(leg,knee,'thigh','calf'),(knee,foot,'calf','foot'),(foot,toe,'foot','ball')]:
                    aim(j,l,src(c)-src(b))
            else:
                # Keep both soles planted through wind-up; use source knee plane.
                pole=Y+X*(k*.25)+.45*(src('calf')-src('thigh')).normalized()
                reach(leg,knee,foot,V((k*18,k*12,9)),pole)
                aim(foot,toe,Y+X*(k*.10)-Z*.45)
            shoulder,arm,elbow,hand=[side+n for n in ('Shoulder','Arm','ForeArm','Hand')]
            clav=src('upperarm')-src('clavicle')
            clavGoal=(pts[arm]-pts[shoulder]).normalized().lerp(clav.normalized(),weight*.56)
            aim(shoulder,arm,clavGoal)
            length=(self.loc[elbow].length+self.loc[hand].length)/scale
            fore=src('hand')-src('lowerarm')
            upperarm=src('lowerarm')-src('upperarm')
            ratio=length/(fore.length+upperarm.length)
            wrist=pts[arm]/scale+(fore+upperarm)*ratio
            guideHand=old[hand]
            reachWeight=.82 if walk else .68
            if player and not peak:reachWeight=.14
            if peak:
                reachWeight=.61 if k==active else (.15 if player else .45)
                if palm or throw:reachWeight=.46
                # Lock the wrist in the game's contact corridor. The other hand stays up.
                reachWeight*=1-contact*.97
                if k==active and (punch or palm):
                    guideHand=guideHand.lerp(V((k*5,91,151 if player else 138)),contact)
                if k==active and throw:
                    guideHand=guideHand.lerp(V((-8,67,151)),contact)
            target=guideHand.lerp(wrist,blend*reachWeight)
            if player:
                target.x=k*bounded(target.x*k,4,32)
                target.z=bounded(target.z,125,155)
                target.y=max(19,target.y)
            pole=V((k*.68,-.8,-1)).lerp(upperarm.normalized()-fore.normalized(),blend*.36)
            reach(arm,elbow,hand,target,pole)
            if self.tag=='MatRempit':
                for digit in ('Index','Middle','Ring','Pinky'):
                    for j in range(1,4):
                        key=hand+digit+str(j)
                        if key in rot:rot[key]=rot[key]@turn(X,-43)
        if walk:
            low=min([pts[s+'ToeBase'].z-3*scale for s,_ in sides]+[pts[s+'Foot'].z-7*scale for s,_ in sides])
            h.z-=low
        return h,rot

if __name__=='__main__':
    manifest={}
    for f in sorted((root/'Rigs').glob('*.txt')):
        rig=Target(f)
        for action,(name,peak,end,duration) in plan(rig.tag).items():
            rig.export(action,duration,keys,'A_Lib_')
            item=dict(source=clip(name)[0],source_peak=peak,source_end=end)
            if peak:
                h,q=rig.pose(action,.4)
                pts,_=rig.fk(h,q)
                hit=pts['LeftHand' if action=='Left' else 'RightHand']/rig.size
                item.update(contact=.4,normalized_wrist_cm=[round(v,1) for v in hit])
                print('CONTACT',rig.tag,action,hit)
                if action in ('Left','Right','Palm','Throw'):
                    assert hit.y>45 and hit.z>105,(rig.tag,action,hit)
            manifest['A_Lib_'+rig.tag+'_'+action]=item
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2))
