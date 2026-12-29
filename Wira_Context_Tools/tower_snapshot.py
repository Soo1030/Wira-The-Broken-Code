"""Run from project root after Wira.Play.MainRoute. Reuse validated export tools and stage independently.
python -B Wira_Context_Tools/tower_snapshot.py prepare STAGE_ID MAIN_ROUTE [extra_log_names ...]
"""
from finish import *
import struct
previous=root/'Wira_Project_Context'
old=load(previous/'Export_Manifest.json')
assert not pkg.exists()
assert 'WIRA_UNLOCK stage=3 arrests=1 codex=3' in route_log and 'WALK_SOLVED kind=8' in route_log
level='/Game/FirstPerson/Lvl_FirstPerson'
manifest=dict(old)
signatures={}
manifest['maps']=dict(old['maps'])
manifest['actor_snapshot']=dict(old.get('actor_snapshot',{}))
manifest['actor_snapshot']['Level3']=dt.datetime.fromtimestamp(Path('Saved/TowerQA/original.json').stat().st_mtime,today.tzinfo).isoformat()
manifest['tower_survey']='UE Editor scene + SetupCampaign anchors and verification in '+run
for asset in set(old['maps'])|{level}:
    rel=asset.removeprefix('/Game/')
    parts=[Path('Content')/(rel+'.umap')]
    for folder in ('__ExternalActors__','__ExternalObjects__'):
        parts+=sorted((Path('Content')/folder/rel).rglob('*.uasset'))
    h=hashlib.sha256()
    for p in parts:
        h.update(p.as_posix().encode());h.update(sha(p).encode())
    digest=h.hexdigest()
    if asset in old['maps']:assert old['maps'][asset]==digest,'Refresh survey first '+asset
    manifest['maps'][asset]=digest
    signatures[asset]=len(parts)
print('VERIFIED MAP PACKAGES',signatures)
shutil.copytree(previous,pkg)
fp,classes=source()
for f in Path('Tests').glob('*.cpp'):
    path=pkg/'Source'/f
    text(path,src(f));fp[f.as_posix()]=sha(path)
env=load('Saved/TowerQA/original.json')
assert env['path']==level and len(env['actors'])==493
ref=load('Saved/TowerQA/refs.json')
assert not ref['missing']
survey=Path('Saved/TowerQA/Level3')
shutil.copytree(survey,pkg/'Maps/Level3',dirs_exist_ok=True)
inventory=load(pkg/'Source/Asset_Inventory.json')
assets=set(old['asset_names'])
added=[level]+[p for p in ref['checked'] if p.startswith(('/Game/assets/','/Game/LevelPrototyping/'))]
added+=['/Game/Wira/Campaign/Hud42/'+p.stem for p in Path('Content/Wira/Campaign/Hud42').glob('*.uasset')]
meshes={a['asset'].split('.')[0] for a in env['actors'] if a.get('asset')}
for name in sorted(set(added)-assets):
    kind='World' if name==level else 'StaticMesh' if name in meshes else 'Texture2D' if name.startswith('/Game/Wira/Campaign/Hud42/') else 'Package'
    assets.add(name);inventory['selected'].append(dict(path=name,kind=kind))
    inventory['counts'][kind]=inventory['counts'].get(kind,0)+1
dump(pkg/'Source/Asset_Inventory.json',inventory)
manifest.update(time=stamp,previous=old['time'],source=fp,route=run,asset_names=sorted(assets),verified_map_packages=signatures,
    changes=dict(source=sorted(p for p in fp if fp[p]!=old['source'].get(p)),asset_additions=sorted(assets-set(old['asset_names'])),map_changes=[level] if level not in old['maps'] else []))
dump(pkg/'Export_Manifest.json',manifest)
evidence=load(pkg/'Test_Evidence.json')
logs=parse_test()
for name,d in logs.items():
    f=Path('Saved/Logs')/(name+'.log')
    assert f.exists(),f
    if '-WiraTowerRetry' in src(f) and '-WiraTowerRetry' not in d['options']:d['options'].append('-WiraTowerRetry')
    d['tower_checks']=list(dict.fromkeys(l.split(']')[-1].strip()[:240] for l in src(f).splitlines() if re.search(r'TOWER_(PATH|GLASS|INPUT|RETRY|REFS|GRID)|VISOR_OK|FIGHT_CHECK|COMBAT_IMPACT|DUEL stage|FIGHTER kind|Result=\{|DETECTIVE_SAMPLE|WIRA_UNLOCK|Set new viewmode:|MENU_PASS',l) and ' [log]' not in l))[:160]
evidence.update(logs)
dump(pkg/'Test_Evidence.json',evidence)
for p in Path('Docs').glob('WIRA_*.md'):
    if p.name=='WIRA_DEVELOPMENT_PROGRESS.md':continue
    data=src(p).replace('../Wira_Project_Context/','').replace('../Saved/TowerQA/Level3/','Maps/Level3/')
    text(pkg/p.name,data)
readme='## Core Tower · '+stamp+'\n\n最新主线见 [Level 3 验收](WIRA_TOWER_QA.md)、[部署图](Maps/Level3/Annotated_Map.svg) 和 [运行截图](Screenshots/Tower/Index.md)。本次完整路线日志为 '+run+'。Level 3 使用 /Game/FirstPerson/Lvl_FirstPerson，3 枚 Codex Sphere 与 1 次逮捕解锁终端。Boss 仅存在于隔离测试。下方保留的历史章节、PIE 调查和旧图展示各自采集时的版本。\n'
section=[
'优先使用 Export_Manifest.json 中的 map 签名和 Test_Evidence.json 中本轮实测。设计图、原始 ZIP 和本机存档未打包。新导出入口是 Wira_Context_Tools/tower_snapshot.py，旧三图工具只适用于历史部分。',
'四章 PC 流程从主菜单进入 TutorialMap、Main、Lvl2 和 Lvl_FirstPerson。Core Tower 的空间调查见 Maps/Level3/Map_Overview.md。',
'Level 3 现为单人正式章节。UI、谜题、Scavenger、存档和终端实际覆盖范围见 WIRA_TOWER_QA.md。尚无正式 Boss 地图。',
'三个正式调查关各 1 名嫌疑人。第三关使用 Scavenger，250 HP、10 普攻、50 信号干扰。锁定证据后恢复设备，收集 3 球，非致命击倒后按 E 逮捕。普通关卡不授予致命步枪。',
'九题现在均可在正式关卡游玩。保留前六题，第七至第九题为 Firewall、Memory、Integrity，按安检、核心、档案设备独立解锁，对应 BayPanel6、7、8 截图。',
'Main 与 Lvl2 在完成后到终端按 E，选择 NEXT LEVEL。第三关必须手动部署，可继续探索或返回菜单。关卡级存档不保留 Retry 前的局部解题进度。',
'见 Source/Source/Wira 下的 Game/WiraCampaign.cpp、Game/WiraField.cpp 和 UI/WiraVisor.cpp。地图中的运行时任务由 AWiraGameMode 初始化。原始关卡包和共享 Blueprint 均保留。',
'PC 使用 UMG v4.2 单独纹理与状态事件。Scanner、Puzzle 和原菜单保留。第三关使用 bgm_level3_core 与 amb_level3_core，自动化静音。截图见 Screenshots/Tower。',
'重点复核透明材质的 Nanite 限制、同名材质外观和硬件帧时间。见 WIRA_BUGS.md 与本次验收报告。',
'Maps/Level3/Annotated_Map.svg 含 21 个任务与 AI 位置。可通行性以实际行走和六条路径检查为准。网格会命中道具，不能据此估算可通行面积。',
'新增第四张可玩地图、24 个 HUD 纹理、Level 3 路线测试和复原状态检查。Export_Manifest.json 的 changes 包含上次快照后的代码变更与新增资源。'
]
for n in range(11):
    path=next(pkg.glob('%02d_*.md'%n))
    original=src(path)
    text(path,readme+'\n'+section[n]+'\n\n## 以下为此前版本记录\n\n<!-- tower history -->\n'+original.split('<!-- tower history -->',1)[-1])
# Select real screenshots by test run. Only use logged filenames for editor tests.
stills=[]
dest=pkg/'Screenshots/Tower'
dest.mkdir(exist_ok=True)
def shot(title,p,origin):
    if not p.is_file():return
    with p.open('rb') as f:
        data=f.read(24)
    assert data[:8]==b'\x89PNG\r\n\x1a\n'
    stills.append(dict(name=title,file=p.as_posix(),run=origin,px=struct.unpack('>II',data[16:24])))
shot('EditorOverview',Path('Saved/TowerQA/Overview.png'),'TowerViews')
wanted=['TowerSpawn','WalkState3_0','TowerCuffs','TowerTerminal','TowerComplete','TowerDisrupt','TowerSuspect','TowerUnlock','CaseSuspect3',
        'WalkStart','WalkMain','WalkYard','WalkFailed','WalkResultMain','WalkEnd','WalkTerminal',
        'WalkLorry','CaseVerified0_1','WalkPuzzle1','WalkCuffs','WalkRider','WalkDispatch','CaseSuspect2','WalkLockedMain','WalkUnlockYard']
for i in range(3):wanted.extend([f'BayPanel{6+i}',f'CaseNormal3_{i}',f'CaseVerified3_{i}',f'BayFault3_{i}',f'BayFixed3_{i}',f'CaseOnline3_{i}'])
if 'TowerMenu' in extra and 'MENU_PASS PC' in src('Saved/Logs/TowerMenu.log'):
    for title in ('MainMenu_PC','MainMenuControls_PC'):
        frames=sorted(Path('Saved/WalkQA/TowerMenu/Saved/Screenshots/Windows').glob(title+'[0-9]'*5+'.png'))
        if frames:shot(title,frames[-1],'TowerMenu')
if 'TowerVisual' in extra and 'Result={Success} Name={MainRoute}' in src('Saved/Logs/TowerVisual.log'):
    for title in ('TowerSpawn','CaseSuspect3','TowerDisrupt','BayPanel7','TowerComplete'):
        frames=sorted(Path('Saved/WalkQA/TowerVisual/Saved/Screenshots/Windows').glob(title+'[0-9]'*5+'.png'))
        if frames:shot(title+'_1080',frames[-1],'TowerVisual')
override=None
if 'Set new viewmode:' in route_log:
    override=next((key for key in extra if key.startswith('TowerFinal')),None)
    if not override:raise ValueError('Provide a clean TowerFinal retry after the debug mode conflict')
    test=src('Saved/Logs/'+override+'.log')
    assert 'Set new viewmode:' not in test and 'TOWER_RETRY after first restored system' in test
    assert 'Result={Success} Name={MainRoute}' in test and 'WIRA_UNLOCK stage=3 arrests=1 codex=3' in test
for title in wanted:
    chapter3=title.startswith(('Tower','WalkState3','CaseSuspect3','CaseNormal3','CaseVerified3','BayPanel','BayFault3','BayFixed3','CaseOnline3'))
    selection=override if override and chapter3 else run
    hits=sorted((Path('Saved/WalkQA')/selection/'Saved/Screenshots/Windows').glob(title+'[0-9]'*5+'.png'))
    if hits:shot(title,hits[-1],selection);continue
    if override and chapter3:raise ValueError('Missing corrected frame '+title)
    for origin in (run,'TowerRunA'):
        log=src('Saved/Logs/'+origin+'.log')
        names=re.findall(r'Tracing Screenshot "('+title+r'\d{5})"',log)
        if names:
            frame=Path('Saved/Screenshots/WindowsEditor')/(names[-1]+'.png')
            if frame.is_file():shot(title,frame,origin);break
for origin in extra:
    if not origin.startswith(('TowerBike','TowerVIP','TowerFighter','TowerCable')):continue
    for name in re.findall(r'Tracing Screenshot "(Fight_\w+\d{5})"',src('Saved/Logs/'+origin+'.log')):
        if name[:-5] in ['Fight_Guard','Fight_Ready','Fight_Kick','Fight_Warning','Fight_Rush','Fight_Arc','Fight_Voltage','Fight_Overload','Fight_Rifle','Fight_Phase3','Fight_Shield_Scan','Fight_Device_Radius','Fight_Track','Fight_Cuffs']:
            shot(name[:-5],Path('Saved/Screenshots/WindowsEditor')/(name+'.png'),origin)
required={'EditorOverview','TowerSpawn','TowerCuffs','TowerTerminal','TowerComplete','TowerDisrupt','CaseSuspect3',
          'WalkStart','WalkMain','WalkYard','WalkFailed','Fight_Warning','Fight_Overload','Fight_Guard','Fight_Shield_Scan',
          *(f'BayPanel{i}' for i in range(6,9)),*(f'{k}3_{i}' for k in ['CaseVerified','BayFault','BayFixed'] for i in range(3))}
missing=required-{s['name'] for s in stills}
if missing:raise ValueError(('Missing screenshot evidence',missing))
# Keep the two failed visual checks separate from current shipping candidates.
if override:
    for key,title,origin in [('TowerSpawn','Before_F5_Debug',run),('CaseSuspect3','Before_Signal_Layout','TowerFinal')]:
        if origin not in logs or origin==override:continue
        oldframes=sorted((Path('Saved/WalkQA')/origin/'Saved/Screenshots/Windows').glob(key+'[0-9]'*5+'.png'))
        if oldframes:shot(title,oldframes[-1],origin)
dump(pkg.parent/'previews.json',stills)
subprocess.run(['powershell.exe','-NoProfile','-ExecutionPolicy','Bypass','-File','Tools/Tower/resize.ps1','-Stage',build_id],check=True)
for item in stills:
    assert (dest/(item['name']+'.jpg')).stat().st_size>1400
dump(dest/'Captures.json',stills)
guide="""
## Core Tower

[场景总览](EditorOverview.jpg) · [标注和坐标](../../Maps/Level3/Annotated_Map.svg) · [出生点](TowerSpawn.jpg) · [中央区](WalkState3_0.jpg)

| 系统 | 现场 | 证据确认 | 解谜 | 复原 |
|---|---|---|---|---|
| 安检 | [异常通行证](BayFault3_0.jpg) | [确认](CaseVerified3_0.jpg) | [Firewall](BayPanel6.jpg) | [门禁恢复](BayFixed3_0.jpg) |
| 数据核心 | [认证丢失](BayFault3_1.jpg) | [确认](CaseVerified3_1.jpg) | [Memory](BayPanel7.jpg) | [核心上线](BayFixed3_1.jpg) |
| 司法档案 | [签名异常](BayFault3_2.jpg) | [确认](CaseVerified3_2.jpg) | [Integrity](BayPanel8.jpg) | [档案有效](BayFixed3_2.jpg) |

[追踪](CaseSuspect3.jpg) · [干扰预警](TowerDisrupt.jpg) · [逮捕](TowerCuffs.jpg) · [解锁](TowerUnlock.jpg) · [终端](TowerTerminal.jpg) · [结算](TowerComplete.jpg)

## HUD 场景

[徒手](Fight_Guard.jpg) · [摩托车冲刺](Fight_Warning.jpg) · [三层过载](Fight_Overload.jpg) · [Boss 护盾](Fight_Shield_Scan.jpg) · [Phase 3](Fight_Phase3.jpg) · [失败与重试](WalkFailed.jpg)
"""
if any(s['name']=='Before_F5_Debug' for s in stills):guide+='\n- F5 后的入口画面 [首次异常](Before_F5_Debug.jpg) → [修复后](TowerSpawn.jpg)\n'
if any(s['name']=='Before_Signal_Layout' for s in stills):
    frame='CaseSuspect3_1080.jpg' if any(s['name']=='CaseSuspect3_1080' for s in stills) else 'CaseSuspect3.jpg'
    guide+=f'- Scanner 信号与 RECENT 标签 [原画面](Before_Signal_Layout.jpg) → [调整后]({frame})。前后帧的提示触发时机不同。\n'
if any(s['name']=='CaseSuspect3_1080' for s in stills):
    guide+='\n## 1920×1080 实测\n\n[入口](TowerSpawn_1080.jpg) · [调查](CaseSuspect3_1080.jpg) · [战斗](TowerDisrupt_1080.jpg) · [Memory](BayPanel7_1080.jpg) · [结算](TowerComplete_1080.jpg)\n'
text(dest/'Index.md','# HUD v4.2 和 Core Tower\n\nEditorOverview 为 UE 正交观察图。TowerVIP 与 TowerFighterB 在隔离场景采集。TowerFull 对应第一版全程，TowerFinal 系列为 F5 修复后的第三关复测，TowerFinalC 同时包含信号提示位置修复。其他为运行截图，含对比观察镜头。原始分辨率和日志编号在 Captures.json 中。\n'+guide+'\n## 所有截图及测试编号\n\n'+'\n'.join('- ['+s['name']+']('+s['name']+'.jpg) · '+s['run'] for s in stills))
compress()
