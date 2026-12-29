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
    print('fallback',sorted(set(re.findall(r'WIRA_POSE_FALLBACK (\w+)',raw))))
    assert 'P_Crunch_Primary_Impact' not in impacts
for tag,names in {'Visor':'Guard Left Right KickR Cuff Stun StunFire Rifle Fire Hurt Shock',
                 'VIP':'Palm Charge Brace Left Right',
                 'Rover':'Throw Rest Walk Retreat',
                 'Cable':'Charge'}.items():
    for key in names.split():
        name='A_Vis_'+tag+'_'+key
        assert name in actors,name
assert 'A_Fin_VIP_Fall' in actors
assert 'A_Fin_Rover_Cuffed' in actors
if any(name.startswith('VisualDuel') for name in sys.argv[1:]):
    for key in ('Ride','Rush','Brake'):
        assert 'A_Vis_MatRempit_'+key in actors,key
    assert 'P_FengMao_Ultimate_JumpDust' in fx
assert {'P_Mudang_Primary_Impact','P_Kwang_Sword_Bolts','P_Steel_EmoteFX_ShieldSparks',
        'P_Chains_ShockPunch_Activation','P_Chains_ShockPunch_Impact_Burst',
        'P_ShieldBashImpact','P_LightStrikeImpact'} <= fx
print('OBSERVED',len(actors),'distinct clips',len([k for k in actors if k.startswith('A_Vis_')]),'visual')
print('NOT OBSERVED',sorted(p.stem for p in Path('Saved/Visual/Keys').glob('*.txt') if p.stem not in actors))
