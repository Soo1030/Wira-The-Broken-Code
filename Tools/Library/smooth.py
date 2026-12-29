"""Second pass over authored attacks. Parallel transport the elbow plane without changing limb lengths."""
from pathlib import Path
import math,json,sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Finale'))
from motion import V,Q,Rig,root,orient
out=root.parent/'Library'
folder=out/'Refine'
folder.mkdir(exist_ok=True)
def angular(a,b):return math.degrees(2*math.acos(min(1,abs(a.dot(b)))))
def worst(data,rig):
    return max((round(angular(p[n],q[n]),1),i,n) for i,(p,q) in enumerate(zip(data,data[1:])) for n in rig.names)
def ease(A,B,C):
    return B.slerp(A.slerp(C,.5),.48)
def process(file):
    path,names,*rows=file.read_text().splitlines()
    rig=Rig(root/'Rigs'/(file.stem.split('_')[2]+'.txt'))
    poses=[]
    for line in rows:
        t,*vals=map(float,line.split())
        poses.append({n:Q((vals[i*10+6],*vals[i*10+3:i*10+6])).normalized() for i,n in enumerate(rig.names)})
    initial=worst(poses,rig)
    if initial[0]<65:return
    # The bone axis is fixed in its own local basis. Only twist about that axis is free.
    # Transport the previous arm rotation to the current target direction, then carry
    # the elbow using the same frame so its bend remains continuous.
    for side in ['Left','Right']:
        b,e,h=[side+n for n in ('Arm','ForeArm','Hand')]
        previous=None
        for q in poses:
            arm,elbow=q[b],q[e]
            target=(arm@elbow)@rig.loc[h]
            if previous is not None:
                arm=orient(previous[b]@rig.loc[e],arm@rig.loc[e])@previous[b]
                elbow=orient(previous[e]@rig.loc[h],arm.inverted()@target)@previous[e]
            q[b]=arm.normalized()
            q[e]=elbow.normalized()
            previous=q
        # Distribute residual end-roll over recovery, keeping the original attack arc.
        raw=list(map(float,rows[-1].split()))[1:]
        for bone in (b,e):
            j=rig.names.index(bone)*10
            last=Q((raw[j+6],*raw[j+3:j+6])).normalized()
            twist=poses[-1][bone].inverted()@last
            if twist.w<0:twist.negate()
            for i,q in enumerate(poses):
                t=max(0,(i/(len(poses)-1)-.50)*2)
                q[bone]=(q[bone]@Q().slerp(twist,t*t*(3-2*t))).normalized()
    contact=round(.4*(len(poses)-1))
    # Preserve the sampled wrist and arm vectors at the contact anchor.
    anchor=dict(poses[contact])
    for _ in range(3):
        if worst(poses,rig)[0]<56:break
        smooth=[dict(x) for x in poses]
        for j in range(1,len(poses)-1):
            for n in rig.names:
                if n.endswith(('Arm','Hand','Shoulder')):
                    smooth[j][n]=ease(poses[j-1][n],poses[j][n],poses[j+1][n]).normalized()
        poses=smooth
        poses[contact]=anchor
    i=round(.4*(len(poses)-1))
    # Bound any remaining singularity on either side of the keyed contact.
    # Work outward so no filter can pull a strike off its impact frame.
    for order in [range(i-1,-1,-1),range(i+1,len(poses))]:
        prev=poses[i]
        for j in order:
            for n in rig.names:
                ang=angular(prev[n],poses[j][n])
                if ang>44:poses[j][n]=prev[n].slerp(poses[j][n],44/ang).normalized()
            prev=poses[j]
    final=worst(poses,rig)
    hand='LeftHand' if file.stem.endswith('Left') else 'RightHand'
    point=rig.fk(V(tuple(map(float,rows[i].split()[1:4]))),poses[i])[0][hand]/rig.size
    print('REFINED',file.stem,initial,final,point)
    assert final[0]<75 and point.y>44 and point.z>104,file.stem
    data=[path,names]
    for j,(q,line) in enumerate(zip(poses,rows)):
        values=line.split()
        for i,n in enumerate(rig.names):
            if j and q[n].dot(poses[j-1][n])<0:q[n].negate()
            v=q[n]
            values[i*10+4:i*10+8]=['%.8g'%f for f in (v.x,v.y,v.z,v.w)]
        data.append(' '.join(values))
    (folder/file.name).write_text('\n'.join(data))
    return dict(before=initial,after=final,contact=[round(f,1) for f in point])
review={}
for f in sorted((out/'Keys').glob('A_Lib_*.txt')):
    entry=process(f)
    if entry:review[f.stem]=entry
(out/'smooth.json').write_text(json.dumps(review,indent=2))
