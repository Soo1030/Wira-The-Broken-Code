from assemble import *

def capture_manifest():
 wanted={}
 for i,n in enumerate(maps):
  shots=set(get(n+'_plot')['shots'])
  shots.update(f'Case{kind}{i}_0' for kind in ('Normal','Detect','Analyse','Active','Verified','Restored','Link'))
  for j in range(3 if i else 2):
   shots.update(f'Case{k}{i}_{j}' for k in ('Normal','Detect','Active','Verified','Reveal','RevealB','Pad','Repaired','Wide','Online'))
  shots.update(f'CaseAnalyse{i}_{j}' for j in range(2 if not i else 3))
  if i==2:shots.add('CaseFeeder2_1')
  if i==0:shots.update(('CaseOcclusion','BaySignal','BayBearing'))
  else:
   for j in range(3):
    k=(i-1)*3+j
    shots.update((f'BayFault{i}_{j}',f'BayFixed{i}_{j}',f'BayWide{k}',f'BayPanel{k}',f'BaySuccess{k}',f'BayRestored{k}'))
    shots.update(f'BayHint{k}_{t}' for t in range(4))
    shots.update(f'BayMotion{k}_{t}' for t in range(1,4))
  if i:
   shots.add(f'CaseSuspect{i}')
   shots.update(f'CasePower{i}_{j}' for j in range(4))
  wanted.update({name:n for name in shots})
 # Optional real camera frames from the board automation. The isolated lab has no campaign map.
 wanted.update({f'Holo{x}{k}':('Level1' if k<3 else 'Level2' if k<6 else 'Lab') for k in range(9) for x in ('Board','Focus','Pulse','Play','Action','Success')})
 wanted.update({f'Holo{x}{j}':'Level1' for j in range(3) for x in ('Unread','Scan','Read')})
 wanted.update({f'HoloPlayback{j}':'Lab' for j in range(4)})
 for k in range(6,9):
  for key in (f'BayPanel{k}',f'BaySuccess{k}',f'BayWide{k}',f'BayRestored{k}',*[f'BayHint{k}_{x}' for x in range(4)],*[f'BayMotion{k}_{x}' for x in range(1,4)]):wanted[key]='Lab'
 chosen={}
 for test in [run,*extra,'Infra1080']:
  log=Path('Saved/Logs')/(test+'.log')
  if not log.exists():continue
  lines=src(log)
  lab='HOLO_LAB_PASS' in lines and 'Result={Success} Name={MainRoute}' in lines
  old_city=test=='Infra1080' and route_passed(lines)
  if test=='Infra1080' and not old_city:continue
  baseline=old_city or (test=='HoloBase' and 'HOLO_PERF kind=0' in lines)
  city=re.search(r'^\[([\d.:-]+)\].*?WALK_STEP map=1 ',lines,re.M)
  city_time=dt.datetime.strptime(city[1],'%Y.%m.%d-%H.%M.%S:%f').replace(tzinfo=dt.timezone.utc).timestamp() if city else 0
  if not (route_passed(lines) or lab or baseline):continue
  times=re.findall(r'^\[(\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d):\d+\]',lines,re.M)
  if not times:continue
  start,end=(dt.datetime.strptime(t,'%Y.%m.%d-%H.%M.%S').replace(tzinfo=dt.timezone.utc).timestamp() for t in [times[0],times[-1]])
  folder=Path('Saved/WalkQA')/test/'Saved/Screenshots/Windows'
  if not folder.exists():folder=Path('Saved/Screenshots/WindowsEditor')
  captured={k:t for t,k in re.findall(r'^\[([\d.:-]+)\].*?Tracing Screenshot "([A-Za-z0-9_]+)" taken',lines,re.M)}
  # The last visit is the full attempt after any intentional defeat or F5.
  for p in sorted(folder.glob('*.png'),key=lambda x:x.stat().st_mtime,reverse=True):
   name=p.stem[:-5]
   if name not in wanted or not p.stem[-5:].isdecimal():continue
   if not start-1<=p.stat().st_mtime<=end+2:continue
   if lab and wanted[name]!='Lab':continue
   if old_city and not re.fullmatch(r'BayPanel[0-5]',name):continue
   if baseline and not old_city and name not in ('BayPanel0','BayHint0_2','HoloUnread0','HoloUnread1','HoloUnread2','HoloBoard0'):continue
   training=bool(city_time and p.stat().st_mtime<city_time and not baseline and
                 re.fullmatch(r'(?:BayPanel|HoloFocus|BaySuccess|BayHint)1(?:_1)?',name))
   key='Training_'+name if training else 'Prior_'+name if old_city else 'Before_'+name if baseline else name
   if key in chosen:
    if chosen[key]['run']==test or name not in ('CaseNormal0_0','CaseActive0_0','CaseAnalyse0_0','CaseLink1_0','CasePower2_0'):continue
    key=name+'_'+test
    if key in chosen:continue
   with p.open('rb') as raw_shot:header=raw_shot.read(24)
   if header[0:8]!=b'\x89PNG\r\n\x1a\n' or header[12:16]!=b'IHDR':raise ValueError('Invalid PNG '+p.as_posix())
   chosen[key]=dict(baseline=baseline,run=test,source=p.as_posix(),ue_log_utc=captured.get(p.stem),
                    file_utc=dt.datetime.fromtimestamp(p.stat().st_mtime,dt.timezone.utc).isoformat(timespec='milliseconds'),source_px=[int.from_bytes(header[j:j+4],'big') for j in (16,20)],
                    file=f"{'Tutorial' if training else wanted[name]}/{key}.jpg")
 if not chosen:raise ValueError('No current gameplay captures in the successful test windows')
 dump(pkg/'Screenshots/Index.json',list(chosen.values()))
 sections=['# First-person evidence frames','',
           'Each section follows one installation. Times use the UE screenshot log when available, otherwise the original PNG modification time in UTC. Index.json retains both sources. Different runs are separate play sessions.','']
 for i,n in enumerate(maps):
  records=load(pkg/'Maps'/n/'Investigation.json')
  for j,item in enumerate(records):
   sections.extend(['## '+item['file']['evidence_id'],'','| Frame | Run | UTC and source |','|---|---|---|'])
   for label in ('Feeder','Normal','Detect','Analyse','Active','Reveal','RevealB','Pad','Verified','Repaired','Online','Wide'):
    frame=chosen.get(f'Case{label}{i}_{j}')
    if frame:sections.append(f"| [{label}]({frame['file']}) | {frame['run']} | {(frame['ue_log_utc']+' (UE)') if frame['ue_log_utc'] else (frame['file_utc']+' (PNG)')} |")
   sections.append('')
 text(pkg/'Screenshots/Sequences.md','\n'.join(sections))
 comparisons=['# WIRA · 现场维修前后','',
              '左右分别为普通视角下的故障状态与完成维修后的状态，玩家站位可能略有变化。下方链接可查核实后、修复前的设备、入口动画和周边结构。详见 [逐帧记录](Sequences.md)。','']
 for i,n in enumerate(maps):
  for j,item in enumerate(load(pkg/'Maps'/n/'Investigation.json')):
   if not item.get('gateway'):continue
   frames={k:chosen.get(f'Case{k}{i}_{j}') for k in ('Normal','Analyse','Verified','Reveal','RevealB','Pad','Repaired','Online','Wide','Feeder')}
   if not (frames['Normal'] and frames['Repaired']):continue
   comparisons.extend([f"## {item['file']['evidence_id']} · {item['puzzle']}",'',
                       '| 故障 · '+frames['Normal']['run']+' | 修复 · '+frames['Repaired']['run']+' |','|---|---|',
                       "| ![损坏]("+frames['Normal']['file']+") | ![修复]("+frames['Repaired']['file']+") |",'',
                       ' · '.join('['+label+']('+frames[k]['file']+')' for k,label in
                         [('Feeder','线路走向'),('Analyse','分析'),('Verified','核实后仍损坏'),('Reveal','入口展开'),('RevealB','入口展开后段'),('Pad','可进入'),('Online','恢复后扫描'),('Wide','环境全景')] if frames[k]),''])
 text(pkg/'Screenshots/Repairs.md','\n'.join(comparisons))


 board=['# WIRA  /  控制室实拍','',
        '前三张地图为战役，Lab 为未保存的引擎模板中单独装配的正式谜题类。BayWide 是比较相机，其他面板及记录板为第一人称。记录来源见 Index.json。','']
 def links(keys):
  return ' · '.join('['+title+']('+chosen[k]['file']+')' for title,k in keys if k in chosen)
 board+=['## 教学 Uplink','',links([(label,'Training_'+key) for label,key in [('入室','BayPanel1'),('焦点','HoloFocus1'),('提示','BayHint1_1'),('完成','BaySuccess1')]]),'']
 for k,name in enumerate(('Market Record Lock','Circuit','Records','Pressure','Timing','Crane','Firewall','Memory','Integrity')):
  board.extend([f'## {k+1:02}  /  {name}','','活动房间' if k<6 else '独立测试，不代表已交付第三关','',
   links([(label,key+str(k)) for label,key in [('旧版','Prior_BayPanel'),('入室','BayPanel'),('近景','HoloBoard'),('焦点','HoloFocus'),('按压','HoloPulse'),('操作','HoloPlay'),('完成','BaySuccess'),('恢复','BayRestored'),('全景','BayWide')]]),'',
   links([('待机',f'BayHint{k}_0')]+[(f'提示 {t}',f'BayHint{k}_{t}') if not motion else (f'动画 {t}',f'BayMotion{k}_{t}') for t in (1,2,3) for motion in (False,True)]),''])
  current=chosen.get('BayPanel'+str(k))
  prior=chosen.get('Prior_BayPanel'+str(k))
  if prior and current:
   board.extend(['| 旧版 · '+prior['run']+' | 全息面板 · '+current['run']+' |','|---|---|',
                 f"| ![原面板]({prior['file']}) | ![全息面板]({current['file']}) |",''])
  elif current:board.extend([f"![独立房间]({current['file']})",''])
  if k==0:
   board.extend(['| 记录 | 旧版 | 读取前 | 解密 | 读取后 |','|---|---|---|---|---|'])
   for j,sign in enumerate(('STALL','STAFF','CRATES')):
    values=[chosen.get('Before_HoloUnread'+str(j))]+[chosen.get(f'Holo{x}{j}') for x in ('Unread','Scan','Read')]
    board.append('| '+sign+' | '+' | '.join(('[查看]('+v['file']+')') if v else '—' for v in values)+' |')
   board.append('')
  if k==7:board.extend([links([(a,f'HoloPlayback{j}') for j,a in enumerate('ABCD')]),''])
 board+=['## 旧版对照','','Prior 来自 12 月 17 日的 Infra1080 正式战役，未曾部署第三关。Before 只记录 HoloBase 原版采样，该轮之后发生了超距按键失败。','',links([(k,k) for k in chosen if k.startswith('Before_')]),'']
 text(pkg/'Screenshots/Boards.md','\n'.join(board))

def evidence_table():
 counts=collections.Counter(x['run'] for x in load(pkg/'Screenshots/Index.json'))
 lines=['| 日志 | 运行环境 | 检查结果 | 游戏画面张数 |','|---|---|---|---|']
 for name,info in load(pkg/'Test_Evidence.json').items():
  events='\n'.join(info.get('evidence',[]))
  mode=' '.join(x for x in [info.get('platform'),*info.get('options',[])] if x)
  if route_passed(events):
   result='MainRoute 通过，核验事件 %d 条，解题事件 %d 条，提前返回 %d 次'%(events.count('DETECTIVE_VERIFIED '),events.count('WALK_SOLVED '),events.count('DETECTIVE_EARLY_RETURN '))
  elif 'HOLO_LAB_PASS' in events and 'Result={Success}' in events:result='三个独立房间通过。连按间隔见 WIRA_HOLO_QA'
  elif 'HOLO_MARKET_PASS' in events and 'Result={Success}' in events:result='Market 单题对照通过，未走完整战役'
  elif name=='HoloBase':result='旧版基线，成功采样后远距离按钮操作失败'
  elif 'Result={Fail}' in events or 'WALK_FAIL ' in events:result='自动化失败，见 Test_Evidence.json'
  elif 'WALK_SUCCESS stage probe to menu' in events and 'Result={Success} Name={MainRoute}' in events:
   result='指定关卡回归通过，非完整主线'
  elif 'ObjectSerializationError' in events:result='关卡加载失败，详见 WIRA_CHAMBER_QA.md'
  elif 'Tests passed 10' in events:result='10 个独立规则程序通过'
  elif 'MOUNT_RAYS' in events:result='安装表面射线采样，详见 WIRA_INFRA_QA.md'
  elif 'KIT_READY' in events:result='Unreal 导入原创建模套件'
  elif 'WIRA_GLASS_READY' in events:result='提示墙材质已保存'
  elif 'LENS_CONFIG_PASS' in events:result='可选记录、入口绑定、关闭滤镜、暂停和计数检查通过'
  elif 'BUILD FAILED' in events or 'Result: Failed' in events:result='构建失败'
  elif 'BUILD SUCCESSFUL' in events:result='AutomationTool 报告成功'
  elif 'Result: Succeeded' in events:result='UnrealBuildTool 报告成功'
  elif 'CTX_FINISH' in events:result='场景采集结束'
  elif 'status' in info:result='未发现日志'
  else:result='未自动判定，见原始日志'
  lines.append(f'| {name} | {mode or "—"} | {result} | {counts[name]} |')
 return '\n'.join(lines)

def main():
 summary,assets,fp,classes=build()
 capture_manifest()
 version=re.search(r'(?m)^ProjectVersion=(.+)',src('Config/DefaultGame.ini'))[1].strip()
 git='not available'
 if Path('.git').exists():
  git=subprocess.run(['git','rev-parse','HEAD'],capture_output=True,text=True).stdout.strip() or git
 saved=root/'Wira_Project_Context'/'Export_Manifest.json'
 old=load(saved) if saved.exists() else None
 world={n:get(n)['path'] for n in maps}
 mapsig={}
 for n,vv in world.items():
  rel=vv.removeprefix('/Game/')
  f=Path('Content')/(rel+'.umap')
  parts=[f]+[p for t in ['__ExternalActors__','__ExternalObjects__'] for p in sorted((Path('Content')/t/rel).rglob('*.uasset'))]
  h=hashlib.sha256()
  for p in parts:
   h.update(p.as_posix().encode());h.update(sha(p).encode())
  mapsig[vv]=h.hexdigest()
 snapshot=dict(time=stamp,version=version,git=git,source=fp,maps=mapsig,asset_names=sorted(assets),route=run,
     actor_snapshot={n:dt.datetime.fromtimestamp((raw/(n+'_runtime.json')).stat().st_mtime,today.tzinfo).isoformat() for n in maps})
 table_md='| 地图 | 静态环境 XYZ 米 | 连通采样跨度 XYZ 米 | 连通点数 ≈ m² | 投影点数 | 5 m 以内 |\n|---|---|---|---|---|---|\n'+'\n'.join('| '+' | '.join(map(str,x))+' |' for x in summary)
 for f in sorted(Path('Docs').glob('WIRA_*.md')):
  if f.name=='WIRA_DEVELOPMENT_PROGRESS.md':continue
  doc=re.sub(r'(?i)\b[A-Z]:[\\/]Downloads[\\/]', '',src(f))
  if f.name=='WIRA_HOLO_QA.md':doc=doc.replace('../Wira_Project_Context/Screenshots/Boards.md','Screenshots/Boards.md')
  text(pkg/f.name,doc)
 chamber='LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md'
 text(pkg/chamber,src(Path('Docs')/chamber))
 kit=Path('Saved/Foundry/kit.json')
 if kit.is_file():dump(pkg/'Source/Chamber_Meshes.json',load(kit))
 for n in maps:
  lighting=raw/(n+'_lights.json')
  if lighting.exists():dump(pkg/'Maps'/n/'Editor_Lights.json',load(lighting))
 guide='LEVEL3_DETECTIVE_MODE_INTEGRATION.md'
 for f in (Path('Docs')/guide,Path(guide)):
  if f.exists():
   text(pkg/guide,src(f))
   break
 for f in (tools/'Notes').glob('*.md'):
  s=src(f).replace('{{time}}',stamp).replace('{{version}}',version).replace('{{map_table}}',table_md).replace('{{run}}',run)
  text(pkg/f.name,s.replace('{{tests}}',evidence_table()) if '{{tests}}' in s else s)
 changes={}
 if old:
  for k in ('source','maps'):
   changes[k]=sorted(i for i in set(snapshot[k])|set(old[k]) if snapshot[k].get(i)!=old[k].get(i))
  changes['systems']=sorted({str(Path(f).parent).replace('\\','/') for f in changes['source']})
  changes['new_assets']=sorted(set(assets)-set(old['asset_names']))
  changes['removed_assets']=sorted(set(old['asset_names'])-set(assets))
 else:changes={'baseline':'首次建立清单，没有上一份导出可比较。不能由此断言没有历史改动。'}
 previous=old and old['time']
 # Recompressing a survey must keep its last development delta and its original comparison date.
 if old and not any(changes.values()) and old.get('changes') and all(old.get(k)==snapshot[k] for k in ('actor_snapshot','route','version','git')):
  changes,previous=old['changes'],old.get('previous')
 dump(pkg/'Export_Manifest.json',dict(**snapshot,previous=previous,changes=changes))
 nowchanges='\n'.join('- '+str(k)+'　'+str(v if isinstance(v,str) else len(v)) for k,v in changes.items())
 text(pkg/'10_CHANGELOG.md',f"""# 10 ｜ 导出与差异

{stamp} · ProjectVersion {version} · Git {git}

{nowchanges}

文件级差异见 Export_Manifest.json。比较导出后的代码与脱敏配置内容、各地图及外部包哈希和 Asset Registry 名称。更名表现为增删，按目录列出的系统只表示可能受影响。没有自动推断修复情况。

## 本轮全息控制室与交互升级

以 WIRA_CHANGELOG.md 的最新记录为准。上一版本保留了远端出生点、Tutorial 的 103 个局部阻挡体、鼠标捕获恢复和两关的单人逮捕与三件收集规则。本次对照 {run} 游戏日志、PIE 现场节点和源码，提供每关 Investigation.json、地图、界面截图与测试记录。03、05、06 说明调查与复原的关系。当前地图范围止于 Lvl2，设备、提示墙与新关卡接入见 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md。九题全息面板、按键与验收范围见 WIRA_HOLO_QA.md 和 Screenshots/Boards.md。前三图之外的 Lab 仅为独立测试。

## 在原电脑更新

1. 保存需要分析的编辑内容。只分析落盘版本。确保 Editor 模块与源码相符。本工具不自动编译。
2. 先运行当前 Wira.Play.MainRoute 生成日志和截图。在项目目录 PowerShell 运行 `& ./Wira_Context_Tools/Export.ps1 -Route {run}`。更换测试名时同时设置 -OtherLogs，例如 `-OtherLogs @('EditorRoute','EditorBuild','UAT')`。参数是 Saved/Logs 下不带 .log 的文件名。工具会重新采集三图，不自动重跑主线。
3. 工具使用单独的临时 Editor 和 PIE 会话，使用 -WiraRouteTest 隔离玩家进度。取景相机不保存。中间数据位于 Saved/DetectiveExport。可先加 -Preview 只生成预览，确认后加 -FromSurvey 复用同一批调查数据。不会向网络发送资料。
4. 需要人工复核的内容包含剧情文案、脚本中的地图命名、现场设备与入口对应关系及镜头。当前版本玩家截图从成功游戏日志对应的时间窗筛选。Before_ 只用于对照失败基线的旧画面。每帧来源见 Screenshots/Index.json。Test_Evidence.json 的记录只代表所列版本和测试条件。

如需人工复核图像，打开 Content Drawer 的对应地图。Viewport 选择 Top、Unlit，按 F 聚焦所选街区，按 G 隐藏图标。切换 Perspective 看鸟瞰、Front 或 Side 看高度。Play 后在 Console 输入 show Navigation 查看调试覆盖。用 High Resolution Screenshot 记录，并注明地图、视角与比例。不要保存为取景做的临时调整。""")
 print('Prepared',summary)
def compress():
 target=pkg.parent/'Wira_Project_Context.zip'
 allowed={'.md','.json','.jpg','.csv','.png','.h','.cpp','.ini','.cs','.uproject'}
 for n in maps:
  folder=pkg/'Maps'/n
  for name in ['Map_Overview.md','Map_Bounds.json','Gameplay_Actors.csv','Gameplay_Actors.json','Investigation.json','Environment_Layout.json','Existing_Objectives.md','Map_Utilization.md','Top_View.jpg','Bird_Eye_View.jpg','Side_View.jpg','NavMesh_View.jpg','Annotated_Map.png']:
   if (folder/name).stat().st_size<80:raise ValueError(name)
  with (folder/'Gameplay_Actors.csv').open(encoding='utf-8-sig',newline='') as f:
   if len(list(csv.DictReader(f)))!=len(load(folder/'Gameplay_Actors.json')):raise ValueError(n)
 for i in range(11):
  if len(list(pkg.glob('%02d_*.md'%i)))!=1:raise ValueError(i)
 for name in ['Screenshots/Boards.md','WIRA_HOLO_QA.md','Screenshots/Repairs.md','Screenshots/Sequences.md','WIRA_INFRA_QA.md','LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md','WIRA_CHAMBER_QA.md','LEVEL3_DETECTIVE_MODE_INTEGRATION.md','WIRA_DETECTIVE_QA.md','WIRA_CHANGELOG.md','WIRA_TEST_CHECKLIST.md',
              'WIRA_BUGS.md','Source/Config/DefaultInput.ini','Source/Source/Wira/Interaction/WiraDetectiveComponent.cpp']:
  if (pkg/name).stat().st_size<80:raise ValueError(name)
 for item in load(pkg/'Screenshots/Index.json'):
  if (pkg/'Screenshots'/item['file']).stat().st_size<1024:raise ValueError(item['file'])
 files=sorted(p for p in pkg.rglob('*') if p.is_file())
 for p in files:
  if not p.resolve().is_relative_to(pkg.resolve()):raise ValueError(p)
  if p.suffix.lower() not in allowed:
   # The local tower generator emits plain geometry and text only.
   import xml.etree.ElementTree as xml
   if p!=pkg/'Maps/Level3/Annotated_Map.svg':raise ValueError(p)
   for element in xml.parse(p).iter():
    if element.tag.split('}')[-1] not in ('svg','g','path','circle','rect','text'):raise ValueError(p)
    for key,val in element.attrib.items():
     if key not in ('width','height','viewBox','x','y','cx','cy','r','d','fill','stroke','stroke-width','font-size','font-family') or 'url(' in val.lower():raise ValueError(p)
  if p.suffix=='.json':load(p)
  if p.suffix not in ['.jpg','.png']:
   data=src(p)
   verify_safe(p,data)
 with zipfile.ZipFile(target,'x',zipfile.ZIP_DEFLATED,compresslevel=8) as z:
  for p in files:z.write(p,p.relative_to(pkg.parent).as_posix())
 with zipfile.ZipFile(target) as z:
  if z.testzip() is not None or len(z.namelist())!=len(files):raise RuntimeError('ZIP validation failed')
  # Verify actual archive bytes without echoing secrets or retaining a redaction map.
  blocked={v.encode() for f in Path('Config').rglob('*.ini') for v in
           re.findall(r'''(?im)(?:[\w-]*token|password|[\w-]*secret|api[_-]?key|projectid|clientid)\s*=\s*["']?([^,\s"')]{8,})''',src(f))}
  for name in z.namelist():
   data=z.read(name)
   if any(v in data for v in blocked):raise ValueError('Private configuration in '+name)
   if name.lower().endswith('.ini') and reserved_config.search(data.decode('utf8')):raise ValueError('Unredacted config in '+name)
 print(target,target.stat().st_size,len(files),sha(target))
if __name__=='__main__':
 if sys.argv[1]=='prepare':
  if pkg.exists():raise ValueError('Use a new staging directory')
  main()
 elif sys.argv[1]=='zip':compress()
