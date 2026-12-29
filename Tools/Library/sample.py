"""UE animation evaluation in the source project. Store mesh-space landmarks only."""
import unreal as u
import json
from pathlib import Path
out=Path('E:/Wira_Clean_Project/Saved/Library')
catalog=json.loads((out/'catalog.json').read_text())
reg=u.AssetRegistryHelpers.get_asset_registry()
reg.search_all_assets(True)
opts=u.AssetRegistryDependencyOptions(include_soft_package_references=True,include_hard_package_references=True)
deps={}
fx={}
def collect(p,seen):
    if p in seen or not p.startswith('/Game/'):return
    seen.add(p)
    if p not in deps:deps[p]=list(map(str,reg.get_dependencies(p,opts) or []))
    for child in deps[p]:collect(child,seen)
for pack in catalog.values():
    for p in pack['paths']['ParticleSystem']+pack['paths']['NiagaraSystem']:
        seen=set()
        collect(p,seen)
        fx[p]=sorted(seen)
(out/'fx.json').write_text(json.dumps(fx))
u.log('FX_MIGRATION '+str(u.AssetToolsHelpers.get_asset_tools().migrate_packages.__doc__))
folder=out/'Samples'
folder.mkdir(exist_ok=True)
wanted={
'Crunch':'Idle_Combat Ability_Combo_01 Ability_Combo_02 Ability_Combo_03 Ability_Combo_04 Ability_GutPunch Ability_Hook Ability_DashingCross Ability_Uppercut HitReact_Front',
'Steel':'Steel_Attack_Melee_A Steel_Attack_Melee_B Steel_Attack_Melee_C Steel_Ability_Bash Steel_Ability_Block_Idle Steel_Ability_ShieldBlock_Deploy Steel_Attack_GuardBreak_A Steel_Idle_Combat Steel_Jog_Fwd',
'Riktor':'Ability_ShockingPunch_v3 Ability_Hook_Cast Idle_Combat Jog_Fwd',
'Kwang':'Ability_Q_Throw Ability_R_Intro Jog_Fwd_noWep',
'Khaimera':'E_Ability_Throw Jog_Bwd Jog_Fwd Idle',
'Shinbi':'Ability_AttackWolves_Cast_L Jog_Bwd',
'FengMao':'Jog_Fwd HitReact_Fwd Dash_Attack Walk_Fwd'}
ext=u.AnimPoseExtensions
opts=u.AnimPoseEvaluationOptions()
targets='root pelvis spine_01 spine_02 spine_03 spine_04 neck_01 head'.split()
targets+=[n+'_'+s for s in 'lr' for n in 'clavicle upperarm lowerarm hand thigh calf foot ball index_01 middle_01 thumb_01'.split()]
for tag,clips in wanted.items():
    for name in clips.split():
        file=folder/(tag+'__'+name+'.json')
        paths=[p for p in catalog[tag]['paths']['AnimSequence'] if p.split('/')[-1].lower()==name.lower()]
        if not paths:
            u.log('NO_CLIP '+tag+' '+name)
            continue
        if file.exists():continue
        seq=u.load_asset(paths[0])
        if not seq: continue
        length=seq.get_play_length()
        count=max(1,round(length*30))
        frames=[]
        for i in range(count+1):
            pose=ext.get_anim_pose_at_time(seq,length*i/count,opts)
            if i==0:
                raw={str(b).lower():b for b in ext.get_bone_names(pose)}
                use=[k for k in targets if k in raw]
            row=[]
            for k in use:
                v=ext.get_bone_pose(pose,raw[k],u.AnimPoseSpaces.WORLD).translation
                row.append([round(f,4) for f in (v.x,v.y,v.z)])
            frames.append(row)
        payload=dict(source=paths[0],length=length,bones=list(raw),use=use,frames=frames,additive=str(seq.get_editor_property('additive_anim_type')))
        file.write_text(json.dumps(payload))
        u.log('MOTION '+file.stem+' '+str((len(use),count,payload['additive'])))
u.log('MOTION_DONE')
