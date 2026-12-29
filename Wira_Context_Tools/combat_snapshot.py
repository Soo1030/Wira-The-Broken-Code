"""Incremental snapshot. Existing surveys are reusable only if all 3 map signatures still match.
Run from root: python -B Wira_Context_Tools/combat_snapshot.py prepare BUILD_ID ROUTE optional_log_names...
Put compressed JPEG views in Saved/CombatArt/Review first. Never package raw logs or binary assets.
"""
from finish import *
previous=root/'Wira_Project_Context'
old=load(previous/'Export_Manifest.json')
snapshot=dict(old)
signatures={}
for level,digest in old['maps'].items():
    rel=level.removeprefix('/Game/')
    parts=[Path('Content')/(rel+'.umap')]
    for folder in ('__ExternalActors__','__ExternalObjects__'):
        parts+=sorted((Path('Content')/folder/rel).rglob('*.uasset'))
    h=hashlib.sha256()
    for p in parts:
        h.update(p.as_posix().encode());h.update(sha(p).encode())
    assert h.hexdigest()==digest,'New Unreal survey required for '+level
    signatures[level]=len(parts)
print('SURVEYS',signatures)
shutil.copytree(previous,pkg)
fp,classes=source()
new_files=sorted(p for p in fp if fp[p]!=old['source'].get(p))
combat_root=Path('Content/Wira/Campaign/Combat')
inventory=load(pkg/'Source/Asset_Inventory.json')
assets=set(old['asset_names'])
kinds={'SK':'SkeletalMesh','SM':'StaticMesh','M':'Material','A':'AnimSequence','T':'Texture2D','S':'SoundWave','L':'World'}
combat={}
for p in [Path('Content/Maps/L_MainMenu.umap'), Path('Content/Wira/Campaign/UI/T_MenuCover.uasset'), *sorted(combat_root.rglob('*.uasset'))]:
    name='/Game/'+p.relative_to('Content').with_suffix('').as_posix()
    kind='Skeleton' if p.stem.endswith('_Skeleton') else kinds[p.stem.split('_')[0]]
    if name not in assets:
        inventory['selected'].append(dict(path=name,kind=kind))
        inventory['counts'][kind]=inventory['counts'].get(kind,0)+1
        assets.add(name)
    combat[name]=dict(kind=kind,size=p.stat().st_size)
dump(pkg/'Source/Asset_Inventory.json',inventory)
dump(pkg/'Source/Combat_Assets.json',combat)
snapshot.update(time=stamp,previous=old['time'],source=fp,route=run,asset_names=sorted(assets),verified_map_packages=signatures,
                changes=dict(source=new_files,asset_additions=sorted(assets-set(old['asset_names'])),map_changes=['/Game/Maps/L_MainMenu'] if '/Game/Maps/L_MainMenu' not in old['asset_names'] else []))
dump(pkg/'Export_Manifest.json',snapshot)
evidence=load(pkg/'Test_Evidence.json')
current=parse_test()
for f,d in current.items():
    log=Path('Saved/Logs')/(f+'.log')
    if not log.exists():raise FileNotFoundError(log)
    d['combat']=[line.split(']')[-1].strip()[:240] for line in src(log).splitlines() if re.search(r'FIGHT_CHECK|COMBAT_IMPACT|DUEL stage|RIG_BAKE|RIG_RELOAD|RIG_VIEW_OK|RIG_DONE|WIRA_VIP_RESOLVED|WIRA_ART_READY|PUSH distance|Result=\{|Result: Succeeded|BUILD SUCCESSFUL|FIGHTER kind|WIRA_UNLOCK|DETECTIVE_SAMPLE|WIRA_FK mesh',line)][:120]
evidence.update(current)
dump(pkg/'Test_Evidence.json',evidence)
for p in Path('Docs').glob('WIRA_*.md'):
    if p.name=='WIRA_DEVELOPMENT_PROGRESS.md':continue
    text(pkg/p.name,src(p).replace('../Wira_Project_Context/Screenshots/Boards.md','Screenshots/Boards.md'))
body='## Combat update · '+stamp+'\n\n先读 [战斗验收](WIRA_COMBAT_QA.md) 和 [菜单验收](WIRA_MENU_QA.md)。本次主线日志为 '+run+'。当前源码、配置、战斗资源和验证结果以本次记录为准。下方旧版文字、地图布局、PIE Actor 和旧截图保留原采集时间。已比对三张地图及外部包，动态战斗位置与数值以新代码和测试为准。新增资产类型按已导入包名称整理。\n'
for n in (0,1,2,3,5,6,7,8,10):
    path=next(pkg.glob('%02d_*.md'%n))
    old_text=src(path)
    if '## Combat update · ' in old_text:old_text=old_text.split('<!-- history -->',1)[-1]
    text(path,body+'\n<!-- history -->\n'+old_text)
for shot in (root/'Saved/CombatArt/Review').glob('*.jpg'):
    dst=pkg/'Screenshots/Combat'/shot.name
    dst.parent.mkdir(exist_ok=True)
    shutil.copyfile(shot,dst)
review=pkg/'Screenshots/Combat'
if review.is_dir():
    text(review/'Index.md','# Combat · PC QA\n\nUE 5.7.4 的 1280×720 游戏截图缩略图，来自专门的战斗测试。Main 的摩托车和 Lvl2 的高压攻击在正式关卡测试。Scavenger、Boss 和近战交互在 Engine 模板临时场景测试，含外置观察镜头。每张图仅供检查一个时刻。\n\n'+'\n'.join(f'- [{shot.stem[6:]}]({shot.name})' for shot in sorted(review.glob('Fight_*.jpg'))))
compress()
