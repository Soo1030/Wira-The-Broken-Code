"""Read saved UE local transforms from the 22-bone combat rig. Coordinates are mesh-space
cm, not hit distances. The listed times sample the authored attack clock near contact."""
from pathlib import Path
def mul(q,r):
    x,y,z,w=q
    a,b,c,d=r
    return (w*a+x*d+y*c-z*b,w*b+y*d+z*a-x*c,w*c+z*d+x*b-y*a,w*d-x*a-y*b-z*c)
def compose(t,r):
    p,q,s=t[:3],t[3:7],t[7:]
    a,b,c,d=q
    v=mul(mul(q,[i*j for i,j in zip(s,r[:3])]+[0]),[-a,-b,-c,d])
    return [i+j for i,j in zip(p,v)]+list(mul(q,r[3:7]))+[i*j for i,j in zip(s,r[7:])]
for take,chain in [('Left','LeftHand'),('Right','RightHand'),('Kick','RightFoot'),('Palm','RightHand'),('Brawler','RightHand'),('Collapse','RightFoot'),('Down','RightFoot')]:
    _,names,*frames=Path('Saved/CombatArt/Continuous/A_'+take+'.txt').read_text().splitlines()
    names=names.split()
    paths=['Hips Spine Spine1 Spine2 Neck Head'.split()]
    for side in ['Left','Right']:
        paths+=[['Spine2']+[side+part for part in ('Shoulder','Arm','ForeArm','Hand')],['Hips']+[side+part for part in ('UpLeg','Leg','Foot','ToeBase')]]
    a=[]
    for frame in frames:
        time,*v=map(float,frame.split())
        p={n:v[10*i:10*(i+1)] for i,n in enumerate(names)}
        for path in paths:
            for u,w in zip(path,path[1:]):p[w]=compose(p[u],p[w])
        a.append((time,p[chain][1],p[chain][2],min(p[s+'ToeBase'][2] for s in ('Left','Right'))))
    t,y,z,_=max(a,key=lambda b:b[1])
    impact={'Left':.18,'Right':.18,'Kick':.387,'Palm':1.2,'Brawler':.84}.get(take)
    if impact:
        ix=min(a,key=lambda row:abs(row[0]-impact))
        print(take,'frame near impact',round(ix[0],3),'forward',round(ix[1],1),'peak',round(y,1))
    print('%s %s fwd %.1f -> %.1f cm at %.3fs, Z %.1f cm, lowest toe %.1fcm'%(take,chain,a[0][1],y,t,z,min(b[3] for b in a)))
