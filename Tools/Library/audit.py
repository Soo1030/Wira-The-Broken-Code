"""Check actual test markers, never infer a pass from the editor exit code."""
import re,sys
from pathlib import Path
def log(name):
    assert re.fullmatch(r'[A-Za-z0-9_]+',name)
    raw=Path('Saved/Logs',name+'.log').read_text(encoding='utf8',errors='replace')
    assert not re.search('FIGHT_CHECK FAIL|WALK_FAIL|Fatal error|Ensure condition failed|Assertion failed|: Error:|Result=\\{Fail',raw),name
    assert 'Result={Success} Name={' in raw,name
    return raw
actors={}
fx=set()
for name in sys.argv[1:]:
    raw=log(name)
    clips=set(re.findall(r'FIN_CLIP (\w+)',raw))
    impacts=set(re.findall(r'WIRA_FX (P_\w+)',raw))
    for clip in clips:actors.setdefault(clip,[]).append(name)
    fx.update(impacts)
    print(name,'checks',len(re.findall('LogTemp: Display: FIGHT_CHECK PASS',raw)),len(clips),'clips',sorted(impacts))
for prefix,suffixes in {'A_Lib_Guard':'Guard Left Right','A_Lib_Hero':'Guard Left Right',
             'A_Fin_Guard':'KickR Cuff Fire Stun Rifle Aim Hurt Shock',
             'A_Lib_VIP':'Right Palm Brace Charge','A_Fin_VIP':'Fall',
             'A_Lib_Rover':'Throw Walk','A_Fin_Rover':'Kneel Cuffed Impact',
             'A_Fin_MatRempit':'Ride Rush Brake','A_Lib_Cable':'Charge'}.items():
    for suffix in suffixes.split():
        assert prefix+'_'+suffix in actors,(prefix,suffix)
assert {'P_ShieldBashImpact','P_Chains_ShockPunch_Impact_Burst','P_LightStrikeImpact','P_Crunch_Primary_Impact'}<=fx,fx
print('OBSERVED',len(actors),'distinct clips')
print('LIBRARY',sorted(k for k in actors if k.startswith('A_Lib_')))
print('NOT OBSERVED',sorted(p.stem for p in Path('Saved/Library/Keys').glob('*.txt') if p.stem not in actors))
