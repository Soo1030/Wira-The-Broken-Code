"""Use the validated Tower survey. Run with prepare NEW_ID PASSED_ROUTE [optional successful logs]."""
from finish import *
previous=root/'Wira_Project_Context'
old=load(previous/'Export_Manifest.json')
assert not pkg.exists()
assert all(s in route_log for s in ['WALK_CLICK FINAL ENCOUNTER','FINALE_WON codex=3 arrests=1',
                                    'WALK_CLICK RETRY','FINALE_DECK clear=1 nav=1',
                                    'WALK_SOLVED kind=8','WALK_CLICK MAIN MENU'])
for asset,digest in old['maps'].items():
    rel=asset.removeprefix('/Game/')
    parts=[Path('Content')/(rel+'.umap')]
    for folder in ('__ExternalActors__','__ExternalObjects__'):
        parts+=sorted((Path('Content')/folder/rel).rglob('*.uasset'))
    h=hashlib.sha256()
    for p in parts:
        h.update(p.as_posix().encode());h.update(sha(p).encode())
    if h.hexdigest()!=digest:raise ValueError('Refresh map inventory before export '+asset)
shutil.copytree(previous,pkg)
fp,classes=source()
for f in Path('Tests').glob('*.cpp'):
    path=pkg/'Source'/f
    text(path,src(f));fp[f.as_posix()]=sha(path)
inventory=load(pkg/'Source/Asset_Inventory.json')
assets=set(old['asset_names'])
added=[]
for p in sorted(Path('Content/Wira/Campaign/Combat').rglob('*.uasset')):
    n=p.stem
    if not n.startswith(('SK_XR','SK_Visor','M_Vis_','A_Vis_','M_A_Vis_','A_Lib_','M_A_Lib_','A_Fin_','M_A_Fin_','M_Bullpup','M_Bike','T_Bullpup','T_Bike','SM_Fin')):continue
    path='/Game/'+p.relative_to('Content').with_suffix('').as_posix()
    if path in assets:continue
    kind='Skeleton' if n.startswith('SK_') and n.endswith('_Skeleton') else 'SkeletalMesh' if n.startswith('SK_') else 'AnimMontage' if n.startswith(('M_A_Fin','M_A_Lib','M_A_Vis')) else {'A':'AnimSequence','T':'Texture2D','SM':'StaticMesh','M':'Material'}[n.split('_')[0]]
    inventory['selected'].append(dict(path=path,kind=kind))
    inventory['counts'][kind]=inventory['counts'].get(kind,0)+1
    added.append(path);assets.add(path)
for path,kind in {**load('Saved/Library/migrated.json'),**load('Saved/Visual/migrated.json')}.items():
    if path in assets:continue
    assert (Path('Content')/(path[6:]+'.uasset')).is_file()
    inventory['selected'].append(dict(path=path,kind=kind))
    inventory['counts'][kind]=inventory['counts'].get(kind,0)+1
    added.append(path);assets.add(path)
guide='/Game/Wira/Campaign/Foundry/M_XRGuide'
if guide not in assets and (Path('Content')/(guide[6:]+'.uasset')).is_file():
    inventory['selected'].append(dict(path=guide,kind='Material'))
    inventory['counts']['Material']=inventory['counts'].get('Material',0)+1
    assets.add(guide);added.append(guide)
dump(pkg/'Source/Asset_Inventory.json',inventory)
takes=load('Saved/Library/manifest.json')
for key,refine in load('Saved/Library/smooth.json').items():
    takes[key]['refinement']=refine
    takes[key]['normalized_wrist_cm']=refine['contact']
dump(pkg/'Source/Library_Takes.json',takes)
dump(pkg/'Source/Library_FX.json',load('Saved/Library/migrated.json'))
dump(pkg/'Source/Visual_Takes.json',load('Saved/Visual/mapping.json'))
dump(pkg/'Source/Visual_FX.json',load('Saved/Visual/migrated.json'))
dump(pkg/'Source/Finale_Takes.json',load('Saved/Finale/takes.json'))
for f in Path('Docs').glob('WIRA_*.md'):
    text(pkg/f.name,src(f).replace('../Wira_Project_Context/','').replace('../Saved/TowerQA/Level3/','Maps/Level3/'))
changed=sorted(k for k,v in fp.items() if old['source'].get(k)!=v)
manifest=dict(old,previous=old['time'],time=stamp,source=fp,route=run,asset_names=sorted(assets),
              changes={'source':changed,'maps':[],'assets':added,'systems':['OpenXR hands, equipment and world interaction','shared PC and VR investigation, puzzles, arrests and finale','optional editor placement and Quest profiles']})
dump(pkg/'Export_Manifest.json',manifest)
evidence=load(pkg/'Test_Evidence.json')
for k in [run,*extra]:
    rawlog=src('Saved/Logs/'+k+'.log')
    lines=[re.sub(r'^\[[^\]]+\]\[ *\d+\]', '',line).strip() for line in rawlog.splitlines() if re.search(
        r'XR_(?:HAND |GUIDE |WIRA |SIM|TUTORIAL_PASS)|WIRA_MARKER_TEST|WIRA_GUIDE_MASK_READY|WIRA_MENU_QUIT|STABLE_OK|MAP_OK |RULES_4_PASSED|WIRA_PLACEMENT id=|MENU_PASS |FEEL_(?:MASTER|SAVE|FINAL_FIST)|PUSH distance|FINALE_(?:WON|DECK|ARMED|READY)|VIS_MONTAGES_OK|VIS_DEPS_RELOADED|WIRA_POSE_FALLBACK|FIN_MONTAGES_OK|LIB_SAMPLES_OK|LIB_DEPENDENCIES_OK|WIRA_FX |WIRA_CONTACT |DUEL stage=|LIB_REFINE_CALLED|FINALE_BAKED|WALK_SOLVED|WALK_DEVICE |WALK_COLLECT |WIRA_SAVE verified|COMBAT_IMPACT |WIRA_UNLOCK|WIRA_VIP_RESOLVED|WALK_CLICK (?:START|RETRY|NEXT LEVEL|CONTINUE EXPLORING|FINAL ENCOUNTER|MAIN MENU)|KEYS_OK|WALK_SUCCESS|Result=\{(?:Success|Fail)\}|Result: Succeeded|FIGHT_CHECK PASS|BUILD SUCCESSFUL|WALK_FAIL',line)]
    if k==run:
        for marker in ['WALK_SUCCESS START','WALK_CLICK MAIN MENU','FINALE_WON','Result={Success} Name={MainRoute}']:
            assert any(marker in line for line in lines),marker
    # Do not include duplicate AutomationController replay lines or local paths.
    events=[s.split(' [')[0] for s in lines if 'LogAutomationController: LogTemp:' not in s]
    clips=collections.Counter(re.findall(r'LogTemp: Display: FEEL_SOUND (\w+)',rawlog))
    evidence[k]=dict(log=k,events=events,sound_starts=clips,takes=sorted(set(re.findall(r'FIN_CLIP (\w+)',rawlog))))
dump(pkg/'Test_Evidence.json',evidence)
feel=root/'Saved/Feel'
if (feel/'audio.json').exists():
    dump(pkg/'Source'/'Combat_Audio.json',load(feel/'audio.json'))
for label in [run,*extra]:
    metrics=feel/(label+'_profile.json')
    if metrics.exists():dump(pkg/'Measurements'/metrics.name,load(metrics))
    master=feel/'Clips'/(label+'.json')
    if master.exists():dump(pkg/'Measurements'/master.name,load(master))
for item in ('Comparison.jpg','Scanner.jpg','Current.jpg'):
    if (feel/item).exists():shutil.copyfile(feel/item,pkg/'Screenshots'/item)
screens=root/'Saved/Visual/Stills'
if screens.is_dir():
    shutil.copytree(screens,pkg/'Screenshots/Finale',dirs_exist_ok=True)
deck=[s.split('FINALE_DECK ')[-1] for s in route_log.splitlines() if 'FINALE_DECK clear=' in s]
dump(pkg/'Maps/Level3/Final_Encounter.json',dict(source=run,stage=3,units='cm',runtime_spawn_log=deck,
      note='Spawn only via the terminal result. Existing static survey excludes transient actors.'))
for file in sorted((root/'Tools/SharedXR/Placements').glob('*.tsv')):
    target=pkg/'Source'/'Placements'/(file.stem+'.csv')
    table(target,['association','marker','x_cm','y_cm','z_cm','yaw_deg'],
          [row.split('\t') for row in src(file).splitlines() if row.strip()])
# Only carry labeled captures belonging to a passed route in the current evidence set.
for k in extra:
    folder=root/'Saved'/'SharedXR'/'ContextShots'/k
    if not folder.is_dir():continue
    raw=src(root/'Saved'/'Logs'/(k+'.log'))
    assert 'Result={Success} Name={MainRoute}' in raw and 'XR_SIM synthetic poses' in raw and '-NoHMD' in raw
    output=pkg/'Screenshots'/'XR_simulation'/k
    output.mkdir(parents=True,exist_ok=True)
    for shot in sorted(folder.glob('*.jpg')):
        assert (root/'Saved'/'WalkQA'/k/'Saved'/'Screenshots'/'Windows'/(shot.stem+'.png')).is_file()
        shutil.copyfile(shot,output/shot.name)
    text(output/'README.md',f'# {k} · Windows Development 单目离屏截图\n\n这些 JPEG 来自该次打包游戏的原始 PNG，仅缩放与压缩。模拟手部姿势、控制器射线及按钮，未连接头显。实际握持、双眼视角、清晰度与遮挡需实机复核。\n')
notes='''# Wira · PC 与 OpenXR 共用项目

导出时间 {stamp}。PC 全流程证据为 {run}，模拟控制器、PCVR 和 Android 的测试范围分别记录在 [迁移报告](WIRA_VR_MIGRATION_REPORT.md) 和 [测试清单](WIRA_VR_TEST_CHECKLIST.md)。操作见 [控制表](WIRA_VR_CONTROLS.md)。位置数据见 [编辑指南](WIRA_EDITOR_PLACEMENT_GUIDE.md) 及 Source/Placements。历史平面图和截图基于不变的原始地图，不能作为头显验证。系统复用一个 GameMode、任务及九个谜题。终局仍在 Lvl_FirstPerson 内进行。没有新增剧情视频。
'''.format(stamp=stamp,run=run)
for p in list(pkg.glob('[01][0-9]_*.md'))+[pkg/'Maps/Level3/Existing_Objectives.md']:
    body=src(p).split('<!-- END LATEST -->')[-1]
    text(p,notes+'\n<!-- END LATEST -->\n\n'+body.strip())
compress()
