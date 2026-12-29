"""Audit a single complete campaign log. Read only. Do not use for isolated tests."""
from pathlib import Path
from collections import Counter,defaultdict
import datetime, re,sys,statistics
run=sys.argv[1]
assert re.fullmatch('[A-Za-z0-9_]+',run)
log=Path('Saved/Logs')/(run+'.log')
s=log.read_text(encoding='utf8',errors='replace')
assert not re.search(r'WALK_FAIL|Fatal error|Ensure condition failed|Assertion failed|Result=\{Fail\}|: Error:',s)
assert 'WALK_SUCCESS START' in s and 'Result={Success} Name={MainRoute}' in s
assert 'WALK_CLICK START ' in s
solved=Counter(map(int,re.findall(r'WALK_SOLVED kind=(\d+)',s)))
assert set(solved)==set(range(9)),solved
for i in (1,2,3):
    found=set(re.findall(rf'WALK_COLLECT stage={i} ID=(\w+)',s))
    assert len(found)==3,(i,found)
    assert f'WIRA_UNLOCK stage={i} arrests=1 codex=3' in s
    print(f'Stage {i}',sorted(found))
events=['WIRA_UNLOCK stage=3','WALK_CLICK CONTINUE EXPLORING','WALK_CLICK FINAL ENCOUNTER','FINALE_DECK clear=1 nav=1','FINALE_READY hp=100 vip=500 codex=3 arrest=1','FINALE_ARMED','WALK_CLICK RETRY','FINALE_DECK clear=1 nav=1','FINALE_READY hp=100 vip=500 codex=3 arrest=1','FINALE_ARMED','A_Fin_VIP_Fall','WIRA_VIP_RESOLVED','WIRA_SAVE verified','FINALE_WON','WALK_CLICK MAIN MENU','WALK_SUCCESS START']
pos=0
for e in events:
    idx=s.find(e,pos)
    assert idx>=0,e
    pos=idx+len(e)
for e,n in [('FINALE_WON',1),('WIRA_VIP_RESOLVED',1),('FINALE_ARMED',2),('FINALE_READY',2),('WALK_CLICK NEXT LEVEL',2),('WALK_CLICK FINAL ENCOUNTER',1)]:
    assert s.count(e)==n,(e,s.count(e))
print('Puzzle counts including replays',sorted(solved.items()))
clips=Counter(re.findall('FIN_CLIP (\\w+)',s))
print('Runtime selections',len(clips),'distinct')
print(' '.join(sorted(clips)))
positions=defaultdict(list)
fmt='%Y.%m.%d-%H.%M.%S:%f'
for date,frame,level in re.findall(r'\[(\d{4}.\d\d.\d\d-\d\d.\d\d.\d\d:\d+)\]\[ *(\d+)\]LogTemp: Display: WALK_POS map=(\d+)',s):
    positions[level].append((datetime.datetime.strptime(date,fmt),int(frame)))
for level,data in sorted(positions.items()):
    rates=[]
    for (t0,i),(t1,j) in zip(data,data[1:]):
        dt=(t1-t0).total_seconds()
        if 1<=dt<=2.25:rates.append((j-i)%1000/dt)
    if rates:
        print('map',level,'intervals',len(rates),'median frames/s',round(statistics.median(rates),1),'slowest',round(min(rates),1))
print('PASS',run)
