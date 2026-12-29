"""Run from the project root after the five independent UE -game probes.
Example: python Tools/Combat/check.py D --avoid C --assets CombatReloadA
"""
from pathlib import Path
import argparse, math, re, statistics

parser=argparse.ArgumentParser()
parser.add_argument('batch')
parser.add_argument('--avoid',default=None)
parser.add_argument('--assets',default=None)
args=parser.parse_args()

def require(ok,msg):
    if not ok: raise ValueError(str(msg))

def log(name):
    raw=(Path('Saved/Logs')/(name+'.log')).read_text(encoding='utf-8-sig',errors='replace')
    lines='\n'.join(line for line in raw.splitlines() if ' [log]' not in line)
    require(not re.search('Fatal error|Assertion failed|Ensure condition failed|FIGHT_CHECK FAIL|WALK_FAIL|Result=\\{Fail',lines),name)
    return lines

checks={
'Rover':['initial HP','officer HP','slot 2 locked','miss no damage','no damage on input','left 10 once','right 10','kick 10','safe push 80 cm','stun 15 once','electrical stun','stun resistance','device 50 once','retreat without cover','scanner tracking','downed not counted','one E arrest'],
'Boss':['initial HP','deliberate rifle pickup','20 live damage','boss normal 15','palm no early damage','palm 50 once','shield at 70 percent','scanner weakness','shield blocks live shot','stun disrupts','disruption opens vulnerability','phase three at 30 percent','nonlethal cannot finish VIP','live finish','VIP holds pose and rejects arrest','boss mission separate completion','VIP retry reset','phase three burst 50 once'],
'Avoid':['ambush hit 10','walk outside device radius','missed voltage no stack','grounding and cooldown','one second release and grace','voltage decays after eight seconds']}
for key,tests in checks.items():
    name='Duel'+key+((args.avoid or args.batch) if key=='Avoid' else args.batch)
    data=log(name)
    require('Result={Success} Name={CombatLab}' in data,name)
    for t in tests: require('FIGHT_CHECK PASS '+t in data,(name,t))
    if key=='Boss':require(data.count('WIRA_VIP_RESOLVED after=')==1,'Expected one lethal event')
    print('PASS',name,len(tests),'required checks')
for key,expected in [('Main',[('40','0'),('0','0')]),('Lvl2',[('30','1'),('30','2'),('30','3')])]:
    name='Duel'+key+args.batch
    data=log(name)
    require('Result={Success} Name={MainRoute}' in data,name)
    shots=re.findall(r'DUEL stage=\d round=\d loss=(\d+) stacks=(\d+)',data)
    require(shots==expected,(name,shots))
    require('hp=200 normal=10 special='+expected[0][0] in data,name)
    print('PASS',name,shots)
clips=sorted(Path('Saved/CombatArt/Continuous').glob('A_*.txt'))
require(len(clips)>=19,'missing takes')
assets=log(args.assets) if args.assets else ''
if args.assets:require('RIG_RELOAD_OK clips='+str(len(clips)) in assets,'Asset reload not verified')
for clip in clips:
    path,names,*frames=clip.read_text(encoding='utf8').splitlines()
    bones=names.split()
    times=[]
    for line in frames:
        t,*pose=map(float,line.split())
        require(len(pose)==len(bones)*10 and all(map(math.isfinite,pose)),clip)
        for j in range(3,len(pose),10):require(abs(sum(x*x for x in pose[j:j+4])-1)<.002,clip)
        times.append(t)
    diffs=[b-a for a,b in zip(times,times[1:]) if b>a]
    require(len(diffs)>4 and times==sorted(times) and times[-1]>.12,clip)
    if args.assets:require('RIG_RELOAD '+clip.stem+' ' in assets,clip)
    print('PASS',clip.stem,'frames',len(times),'duration',round(times[-1],2),'mean dt / worst ms',round(statistics.mean(diffs)*1000,2),round(max(diffs)*1000,2))
