"""Offline, 30 Hz, UE mesh coordinates. Bakes retargeted takes with original blocking and IK.
Run survey.py and Wira.ExportRigs first. No content package is changed by this script."""
from pathlib import Path
import json,math
from mathutils import Vector as V,Quaternion as Q,Matrix
root=Path(__file__).resolve().parents[2]/'Saved/Finale'
keys=root/'Keys'
keys.mkdir(exist_ok=True)
X,Y,Z=[V(a) for a in [(1,0,0),(0,1,0),(0,0,1)]]
def turn(axis,d):return Q(axis,math.radians(d))
def curve(t,points):
    # Smooth tangents at the action beats.
    for i in range(1,len(points)):
        b,q=points[i];a,p=points[i-1]
        if t<=b:
            v=max(0,(t-a)/(b-a))
            return p+(q-p)*v*v*(3-2*v)
    return points[-1][1]
def axes(x,z):
    y=z.cross(x).normalized()
    return Matrix([y.cross(z).normalized(),y,z.normalized()]).transposed().to_quaternion()
def orient(x,y):
    return x.normalized().rotation_difference(y.normalized()) if min(x.length,y.length)>.0001 else Q()
def sample(name,t):
    if name not in cache:
        data=json.loads((root/(name+'.json')).read_text())
        cache[name]=[dict(zip(data['ids'],[V((x*100,-y*100,z*100)) for x,y,z in row])) for row in data['frames']]
    arr=cache[name]
    k=min(len(arr)-1,max(t,0))
    i=int(k)
    return {b:p.lerp(arr[min(i+1,len(arr)-1)][b],k-i) for b,p in arr[i].items()}
cache={}
sides=[('Left',1),('Right',-1)]
class Rig:
    def __init__(self,file):
        self.tag=file.stem
        path,*bones=file.read_text().splitlines()
        self.path=path;self.names=[];self.parent={};self.loc={};self.bind={};self.sc={}
        for line in bones:
            n,j,*vals=line.split();j=int(j);a=list(map(float,vals))
            self.parent[n]=self.names[j] if j>=0 else None
            self.names.append(n)
            self.loc[n]=V(a[:3]);self.bind[n]=Q((a[6],*a[3:6])).normalized();self.sc[n]=a[7:]
        self.size=self.loc['Hips'].z/96.835
        self.rest,self.world=self.fk(self.loc['Hips'],self.bind)
    def fk(self,h,rot):
        pts={};w={}
        for n in self.names:
            p=self.parent[n]
            pts[n]=h if not p else pts[p]+w[p]@self.loc[n]
            w[n]=rot[n] if not p else w[p]@rot[n]
        return pts,w
    def pose(self,action,t):
        size=self.size;player=self.tag in ('Hero','Guard')
        rot=dict(self.bind)
        h=self.loc['Hips'].copy()
        def update():
            nonlocal pts,w
            pts,w=self.fk(h,rot)
        def globalq(n,q):
            p=self.parent[n]
            rot[n]=(w[p].inverted()@q if p else q).normalized()
            update()
        def aim(n,b,d):
            globalq(n,orient(pts[b]-pts[n],d)@w[n])
        def reach(a,b,c,target,pole):
            axis=target*size-pts[a]
            l,m=self.loc[b].length,self.loc[c].length
            d=max(abs(l-m)+.05,min(l+m-.05,axis.length))
            axis.normalize()
            along=(d*d+l*l-m*m)/(2*d)
            side=(pole-axis*axis.dot(pole)).normalized()
            aim(a,b,axis*along+side*math.sqrt(max(0,l*l-along*along)))
            aim(b,c,pts[a]+axis*d-pts[b])
        pts={};w={};update()
        breath=math.sin(t*math.tau)
        src={'Walk':('Standard Walk',t*35),'Hurt':('Reaction',6+32*t),'Impact':('Hit Reaction',t*22),
             'Shock':('Being Electrocuted',9+52*t),'Fall':('Dying',60+98*t),
             'Aim':('Idle Aiming',t*63),'Rifle':('Idle Aiming',t*63),'Stun':('Idle Aiming',t*63),
             'Fire':('Idle Aiming',20+10*t),'Ready':('Idle Aiming',t*63),
             'KickL':('Kicking',24+31*t),'KickR':('Kicking',24+31*t)}.get(action)
        if src:
            a=sample(*src)
            if action=='KickL':
                a={k.replace('Left','~').replace('Right','Left').replace('~','Right'):V((-p.x,p.y,p.z)) for k,p in a.items()}
            kick=action.startswith('Kick')
            h.z=(a['Hips'].z*.94 if not kick else 90+6*breath)*size
            update()
            for j,b,lr in [('Hips','Spine','UpLeg'),('Spine','Spine1',None),('Spine1','Spine2',None),('Spine2','Neck','Arm'),('Neck','Head',None)]:
                if lr:
                    l,r='Left'+lr,'Right'+lr
                    delta=axes(a[l]-a[r],a[b]-a[j])@axes(self.rest[l]-self.rest[r],self.rest[b]-self.rest[j]).inverted()
                    globalq(j,delta@self.world[j])
                else:aim(j,b,a[b]-a[j])
            for s,sign in sides:
                for chain in [('Shoulder','Arm','ForeArm','Hand'),('UpLeg','Leg','Foot','ToeBase')]:
                    for j,b in zip(chain,chain[1:]):
                        aim(s+j,s+b,a[s+b]-a[s+j])
                if kick:
                    foot=s+'Foot'
                    active=(s=='Left')==(action=='KickL')
                    target=V((sign*13,0,10))
                    if active:
                        target=curve(t,[(0,V((sign*15,-15,10))),(.25,V((sign*11,20,70))),(.43,V((sign*7,84,143))),(.51,V((sign*7,80,140))),(.72,V((sign*10,30,61))),(1,target)])
                    reach(s+'UpLeg',s+'Leg',foot,target,Y+Z*.7)
                    aim(foot,s+'ToeBase',Y-Z*(.86 if active else .5))
            if action in ('Walk','Hurt','Impact','Shock','Fall') or kick:
                low=min([pts[s+'ToeBase'].z-3*size for s,_ in sides]+[pts[s+'Foot'].z-7*size for s,_ in sides])
                if action=='Fall':
                    low=min(low,h.z-10*size,pts['Head'].z-10*size,*[pts[s+'Hand'].z-4*size for s,_ in sides])
                h.z-=low
                return h,rot
        punch=action in ('Left','Right','Palm','Throw')
        grip=action in ('Aim','Stun','Rifle','Fire','Ready')
        ride=action in ('Ride','Rush','Brake')
        down=action in ('Kneel','Cuffed')
        active=1 if action=='Left' else -1
        shift=curve(t,[(0,0),(.18,-.6),(.4,1),(.52,.88),(.86,.08),(1,0)]) if punch else 0
        brace=curve(t,[(0,0),(.19,1),(.5,.65),(1,0)]) if action=='Brace' else 0
        fall=curve(t,[(0,0),(.34,.38),(.78,1),(.9,.96),(1,1)]) if down else 0
        if action=='Cuffed':fall=1
        power=curve(t,[(0,0),(.17,.6),(.35,.94),(.4,1),(.52,.35),(1,0)]) if action=='Charge' else 0
        recoil=curve(t,[(0,0),(.18,1),(.41,.72),(.72,.21),(1,0)]) if action=='Fire' else 0
        lean=8+shift*15+power*6+fall*21+brace*16
        twist=active*shift*34
        h=V((-active*shift*5,shift*9-fall*8,92+.92*breath-50*fall-6*brace-5*abs(shift)-power*5))*size
        if action=='Hide':h.z-=26*size;lean=24
        if ride:
            h=V((0,-21,84+.75*breath))*size
            lean={'Ride':34,'Rush':52,'Brake':22+24*(1-t)}[action]
        if grip:
            lean=12-8*recoil;twist=15 if action!='Stun' else -9
        update()
        globalq('Hips',turn(Z,twist*.4)@self.world['Hips'])
        globalq('Spine',turn(Z,twist*.64)@turn(X,-lean*.64)@self.world['Spine'])
        globalq('Spine2',turn(Z,twist)@turn(X,-lean)@self.world['Spine2'])
        globalq('Neck',turn(X,-lean*.18)@self.world['Neck'])
        for s,k in sides:
            foot=V((k*19,k*13,9))
            if ride:foot=V((k*22,-18,35))
            if down:foot=foot.lerp(V((k*18,-50 if k==-1 else 28,10)),fall)
            reach(s+'UpLeg',s+'Leg',s+'Foot',foot,V((k*.35,1,0)))
            aim(s+'Foot',s+'ToeBase',V((k*.08,1,-.42)))
            hand=V((k*21,38+breath*.8,145+breath)) if player else V((k*28,25,119+breath))
            if action=='Rest':hand=V((k*29,13+breath,99+breath))
            if action=='Cuff':
                hand=curve(t,[(0,hand),(.3,V((k*17,49,118))),(.58,V((k*5,53,128))),(.74,V((k*6,45,126))),(1,hand)])
            if action=='Brace':hand=hand.lerp(V((k*10,40,153)),brace)
            if action=='Charge':hand=curve(t,[(0,hand),(.29,V((k*38,29,165))),(.4,V((k*24,54,142))),(.7,V((k*46,10,98))),(1,hand)])
            if punch:
                if k==active:
                    load=V((k*32,4,131));attack=V((k*6,86,155 if player else 140))
                    if action=='Throw':load=V((k*23,-16,183));attack=V((k*6,61,157))
                    if action=='Palm':load=V((k*69,-12,146));attack=V((k*4,92,138))
                    hand=curve(t,[(0,hand),(.19,load),(.32,load.lerp(attack,.39)),(.4,attack),(.48,attack),(.7,V((k*26,37,138))),(1,hand)])
                else:hand=hand.lerp(V((k*18,30,151)),abs(shift))
            if grip:
                ads=action=='Aim'
                hand=V((-15 if not ads else -4,36-6*recoil,133+recoil*3+(4 if ads else 0))) if k<0 else V((-13 if not ads else -3,52-6*recoil,133+recoil*3+(4 if ads else 0)))
                if action=='Stun':hand=V((-12 if k>0 else -17,44 if k>0 else 36,137+breath))
                if action=='Ready':hand.z-=curve(t,[(0,0),(.5,43),(1,0)])
            if ride:hand=V((k*25,36,99))
            if down:hand=hand.lerp(V((k*7,31,49)),fall)
            pole=V((k*.68,-.8,-1))
            if ride:pole=V((k*.9,-1,-.4))
            if grip or punch or ride:
                aim(s+'Shoulder',s+'Arm',V((k,.45+max(0,shift)*.28,-.08)))
            reach(s+'Arm',s+'ForeArm',s+'Hand',hand,pole)
            if action=='Palm' and k==active:
                globalq(s+'Hand',turn(X,66*max(0,shift))@w[s+'Hand'])
            if ride:
                for digit in ('Index','Middle','Ring','Pinky'):
                    for j in range(1,4):
                        n=s+'Hand'+digit+str(j)
                        if n in rot:rot[n]=rot[n]@turn(X,-34)
        return h,rot
    def export(self,name,duration,output=keys,prefix='A_Fin_'):
        count=round(duration*30)
        out=[self.path,' '.join(self.names)]
        last={}
        for i in range(count+1):
            h,rot=self.pose(name,i/count)
            values=[i/30]
            for n in self.names:
                q=rot[n].normalized()
                if n in last and q.dot(last[n])<0:q.negate()
                last[n]=q
                values.extend([*(h if n=='Hips' else self.loc[n]),q.x,q.y,q.z,q.w,*self.sc[n]])
            assert all(math.isfinite(v) for v in values)
            out.append(' '.join('%.7g'%v for v in values))
        (output/(prefix+self.tag+'_'+name+'.txt')).write_text('\n'.join(out))
        print('TAKE',self.tag,name,len(out)-2)
if __name__=='__main__':
    for f in (root/'Rigs').glob('*.txt'):
        rig=Rig(f)
        actions=dict(Left=.7,Right=.7,Hurt=.48,Shock=1.75,Walk=1.12)
        if rig.tag in ('Guard','Hero'):
            actions.update(Guard=2.4,KickL=.93,KickR=.93,Cuff=.68,Stun=2,Rifle=2,Aim=2,Fire=.26,Ready=.32,Fall=2.12)
        else:
            actions.update(Rest=2.1,Impact=.52,Brace=1.2)
            if rig.tag!='VIP':actions.update(Kneel=.7,Cuffed=.85)
            if rig.tag=='VIP':actions.update(Palm=2.5,Charge=2.1,Fall=2.15)
            if rig.tag=='MatRempit':actions.update(Ride=1.1,Rush=.78,Brake=.59)
            if rig.tag=='Rover':actions.update(Throw=1.2,Hide=1)
            if rig.tag=='Cable':actions.update(Charge=1.8)
        for name,duration in actions.items():rig.export(name,duration)
