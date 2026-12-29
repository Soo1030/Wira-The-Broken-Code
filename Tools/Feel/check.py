"""Read-only regression checks for isolated Wira development run logs and pre-change controls."""
from pathlib import Path
import sys,json,re,hashlib,collections
base=json.loads(Path('Saved/Feel/baseline.json').read_text())
assert all(hashlib.sha256(Path(p).read_bytes()).hexdigest()==v for p,v in base["maps"].items())
for path,v in base['files'].items():
    if path.startswith(('Content/','Config/','Saved/Wira_PC_20261227_VisualD/')):
        assert hashlib.sha256(Path(path).read_bytes()).hexdigest()==v,path
def source(t):
    return Path('Source/Wira',t).read_text()
def old(t):
    return Path('WiraPatchBackups',base['backup'],'Source/Wira',t).read_text()
for f,pat in [('AI/WiraSignatures.cpp',r'static constexpr FDefaults Table\[\]=\{.*?\};'),('Combat/WiraCombatComponent.h',r'float (?:KickInterval|KickTravel|StunInterval|VoltageDecay|ShockSeconds|OverloadSeconds|KickDamage|MeleeInterval|PunchDamage|StunGunDamage|PulseRifleDamage|FireCooldown)\s*=[^;]+;')]:
    a,b=(re.findall(pat,x,re.S) for x in (source(f),old(f)))
    assert a==b and len(a)>=(1 if 'Table' in pat else 12),(f,a,b)
print('unchanged maps, config, prior Combat packages, VisualD, combat defaults')
assets=json.loads(Path('Saved/Feel/audio.json').read_text())
bank={k.split('/')[-1]:v for k,v in assets.items() if v['kind']=='SoundWave'}
def check_surge_frames(run,s):
    # UE frame numbers wrap. Inspect consecutive frame blocks, not rounded
    # timestamps, so a millisecond rollover cannot hide a double trigger.
    import itertools
    rows=re.findall(r'^\[[\d.:-]+\]\[ *(\d+)\]LogTemp: Display: (.*)$',s,re.M)
    layers=0
    for frame,group in itertools.groupby(rows,key=lambda item:item[0]):
        data='\n'.join(row for _,row in group)
        calls=re.findall(r'FEEL_SOUND S_Surge gain=([.\d]+) pitch=([.\d]+) follow=(\d+)',data)
        if len(calls)<2:continue
        # AdvanceBossPhases plays the arrival once. The independent forearm
        # fault has a different gain, pitch and an accompanying charge FX.
        assert sorted(calls)==[('0.17','1.52','0'),('0.60','1.00','0')],(run,frame,calls)
        assert 'FIN_CLIP A_Vis_VIP_Brace' in data and 'WIRA_FX P_Steel_EmoteFX_ShieldSparks' in data,(run,frame,data)
        layers+=1
    return layers
for run in sys.argv[1:]:
    assert re.fullmatch(r'\w+',run)
    s=Path('Saved/Logs',run+'.log').read_text(errors='replace')
    assert 'Result={Success}' in s and not re.search(r'(?:Fatal error:|Ensure condition failed|FIGHT_CHECK FAIL|WALK_FAIL|Result=\{Fail|LogAutomationController: Error:)',s),run
    s=s.split('LogAutomationController: Display: Test Completed')[0]
    hits=re.findall('COMBAT_IMPACT kind=(\d+) move=(\d+) applied=([.\d]+)',s)
    events=re.findall(r'^\[([\d.:-]+)\]\[ *(\d+)\]LogTemp: Display: FEEL_SOUND (\w+) gain=([.\d]+) pitch=([.\d]+) follow=(\d+)',s,re.M)
    voices=collections.Counter()
    layers=check_surge_frames(run,s)
    for stamp,frame,clip,gain,rate,follow in events:
        assert clip in bank,(run,clip)
        assert bank[clip]['looping'] is False,(run,clip,'loop')
        if clip.startswith('S_'):
            assert int(bank[clip]['num_channels'])==1
            if clip=='S_Rev':assert follow=='1'
        voices[clip]+=1
    for kind,move,dmg,hp in re.findall(r'COMBAT_IMPACT kind=(\d+) move=(\d+) applied=([.\d]+) hp=([.\d]+)',s):
        expected=(15 if kind=='3' else 10) if move=='0' else {'0':50,'1':40,'2':30,'3':50}[kind]
        assert float(dmg)==expected or (float(hp)==0 and 0<float(dmg)<expected),(run,kind,move,dmg,hp)
    print(run,'phase+fault',layers,'sound starts',len(events),'rev',voices['S_Rev'],'skid',voices['S_Skid'],'impact',len(hits),'kick cm',re.findall('PUSH distance=([.\d]+)',s))
