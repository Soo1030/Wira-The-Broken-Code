"""Offline sanity checks before UE import. Run at project root."""
import math, json
from pathlib import Path
root=Path('Saved/Finale')
results={}
for f in sorted((root/'Keys').glob('A_Fin_*.txt')):
    tag=f.stem.split('_')[2]
    base,*bones=(root/'Rigs'/(tag+'.txt')).read_text().splitlines()
    path,names,*rows=f.read_text().splitlines()
    assert base==path and names.split()==[b.split()[0] for b in bones]
    prev=-1
    frames=[]
    for row in rows:
        t,*pose=map(float,row.split())
        assert t>prev and len(pose)==len(bones)*10 and all(map(math.isfinite,pose)),f
        prev=t
        for i,line in enumerate(bones):
            x,y,z,a,b,c,d,s,u,v=pose[i*10:i*10+10]
            assert abs(a*a+b*b+c*c+d*d-1)<.0001 and min(s,u,v)>.98,f
            if i:assert math.dist([x,y,z],list(map(float,line.split()[2:5])))<.002,f
        frames.append(pose)
    assert max(max(abs(a-b) for a,b in zip(frames[0],r)) for r in frames[1:])>.0001,f
    results[f.stem]=[len(rows),round(prev,3),len(bones)]
assert len(results)==77
(root/'takes.json').write_text(json.dumps(results,indent=2))
print('KEYS_OK',len(results),'frames',sum(r[0] for r in results.values()),'bone transforms',sum(r[0]*r[2] for r in results.values()))
