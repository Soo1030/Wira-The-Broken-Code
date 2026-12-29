"""Build a portable, read-only analysis snapshot. Run from Wira project root."""
import csv,hashlib,datetime as dt,json,math,re,shutil,sys,subprocess,collections,zipfile
from pathlib import Path
root=Path.cwd()
tools=root/'Wira_Context_Tools'
raw=root/'Saved/DetectiveExport'
def safe_id(s):
 if not re.fullmatch(r'[\w-]+',s):raise ValueError('Expected a run name, not a path')
 return s
build_id=safe_id(sys.argv[2])
run=safe_id(sys.argv[3])
extra=[safe_id(s) for s in sys.argv[4:]]
pkg=raw/build_id/'Wira_Project_Context'
today=dt.datetime.now(dt.timezone(dt.timedelta(hours=8)))
stamp=today.strftime('%Y-%m-%d %H:%M:%S UTC+08')
maps=['Tutorial','Level1','Level2']
def load(p):return json.loads(Path(p).read_text(encoding='utf-8-sig'))
def get(f):return load(raw/(f+'.json'))
def text(p,s):p.parent.mkdir(parents=True,exist_ok=True);p.write_text(s.strip()+'\n',encoding='utf8')
def dump(p,obj):text(p,json.dumps(obj,ensure_ascii=False,indent=2))
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def src(f):return (root/f).read_text(encoding='utf-8-sig',errors='replace')
# Only clean copies of configuration lines. The originals always stay in Config/.
reserved_config=re.compile(r'(?i)token|password|secret|api[_-]?key|authorization|bearer|credential|project[_-]?id|client[_-]?id|private[_-]?key|access[_-]?key|encrypt(?:ion)?[_-]?key|signing[_-]?key|user[_-]?name|[A-Z]:[\\/]')
private_data=re.compile(r'''(?ix)
    (?:[\w-]*token|password|[\w-]*secret|authorization|api[_-]?key|credentials?|private[_-]?key|access[_-]?key|signing[_-]?key|encryption[_-]?key)
      ["']?\s*[:=]\s*\S+
    |\bbearer\s+[A-Z0-9._-]{12,}
    |[A-Z]:[\\/]users[\\/]|-----BEGIN\s+[^\n]*PRIVATE\s+KEY|https?://[^/\s]+@
    |\b(?:gh[pousr]_|github_pat_|sk-(?:proj-)?|xox[baprs]-)[a-z0-9_-]{18,}
    |\bAKIA[A-Z0-9]{16}\b
''')
def verify_safe(path,data):
 if private_data.search(data):raise ValueError('Privacy review required '+str(path))
route_path=Path('Saved/Logs')/(run+'.log')
route_log=src(route_path)
def route_passed(log):
 return ('WALK_SUCCESS START' in log and 'Result={Success} Name={MainRoute}' in log
         and 'Result={Fail} Name={MainRoute}' not in log and 'WALK_FAIL ' not in log)
if not route_passed(route_log):
 raise ValueError('Expected a complete successful Wira.Play.MainRoute run in '+str(route_path))
def meter(a):return [round(x/100,4) for x in a]
def bounds(items):
 if not items:return None
 a=[min(x['min_cm'][i] for x in items) for i in range(3)]
 b=[max(x['max_cm'][i] for x in items) for i in range(3)]
 d=[round(y-x,2) for x,y in zip(a,b)]
 return dict(min_cm=a,max_cm=b,dimensions_cm=d,min_m=meter(a),max_m=meter(b),dimensions_m=meter(d))
def point(p):return dict(min_cm=p,max_cm=p)
def label(x):return x['actor_class']
def loc(x):return x['location_cm']
def fact(x):
 k=label(x)
 return {'WiraPuzzleGateway':'站定进入','WiraPuzzleRoom':'独立房间','WiraPuzzleClue':'读取线索','WiraPuzzleStation':'谜题面板','WiraEvidencePickup':'收集物','WiraMissionSetup':'任务配置','WiraEnemyCharacter':'嫌疑人快照','WiraLevelPortal':'出口触发器','PlayerStart':'出生点','BP_WiraExitScreen_C':'出口屏幕','TargetPoint':'路径点','WiraCharacter':'玩家快照','Actor':'运行时阻挡组件集','NavMeshBoundsVolume':'导航范围','RecastNavMesh':'导航数据'}.get(k,'运行时系统')
def classify(x):
 s=(x['label']+' '+(x['asset'] or '')).lower()
 a,b,h=x['dimensions_cm']
 if 'skysphere' in s:return 'sky'
 if any(k in s for k in ('l1_0232_','l1_0389_','l1_0413_','map_floor','tilable_floor')):return 'street_floor'
 if 'l1_0028_' in s or 'l1_0029_' in s or 'l1_0569_' in s or 'l1_0570_' in s or 'l1_055' in s:return 'vehicle_or_plank_candidate'
 if any(k in s for k in ('stair','ladder','platform')):return 'vertical_access_candidate'
 if any(k in s for k in ('door','shutter','gate')):return 'door_or_shutter_candidate'
 if any(k in s for k in ('crate','pallet','barrier','fence','container','dumpster','boiler','cylinder','pipe')):return 'obstacle_candidate'
 if 'crane' in s:return 'crane_landmark'
 if 'roof' in s:return 'roof_candidate'
 if any(k in s for k in ('building','tower','apartment')) or (h>=1100 and max(a,b)>340):return 'building_candidate'
 if h<50 and max(a,b)>500:return 'flat_surface'
 if max(a,b)>400 and h>120:return 'structure'
 return 'prop'
def parse_test():
 logs={}
 for f in dict.fromkeys([run,*extra]):
  p=root/'Saved/Logs'/(f+'.log')
  if p.exists():
   lines=p.read_text(encoding='utf8',errors='ignore').splitlines()
   event=re.compile(r'\b(?:HOLO_\w+|BAY_\w+|AUTH_\w+|GATE_\w+|KIT_MOUNT|MOUNT_RAYS|KIT_DEVICE|KIT_READY|WIRA_GLASS_READY|Tests passed \d+|PASS market|ObjectSerializationError|DETECTIVE_\w+|LENS_\w+|CTX_(?:FINISH|PIE|NAV|FAILED|NO_RECAST|MAP|DIRTY)|CITY_(?:SIGHT|VIEW|POWER|LAMP|LOG|RIDER|CHECK_PASS|SCAN|NODE)|WALK_(?:SUCCESS|FAIL|WALL|EDGE|FREELOOK|ROOF|CLICK|SOLVED|COLLECT|RELOADED|COMPARE)|WIRA_(?:DEPLOY|UNLOCK|SUSPECT|SAVE|REMINDER)|Result: (?:Succeeded|Failed)|Test Completed\. Result|Success - \d+ error|BUILD (?:SUCCESSFUL|FAILED)|AutomationTool exiting)')
   platform=next((m[1] for l in lines if (m:=re.match(r'LogInit: Platform=(\w+)',l))),None)
   flags=next((l for l in lines if l.startswith('LogInit: Command Line:')), '')
   # Keep only known QA switches and resolution, never the full command line.
   options=re.findall(r'(?i)(?<!\S)-(?:game|Wira(?:RouteTest|CodexLab|BoardBench|MarketProbe|PadProbe|RetryTest|PowerRetry|CodexFirst|OcclusionProbe|BayQA|SaveProbe|StageProbe)|Res[XY]=\d+|nosound|RenderOffscreen)(?=\s|$)',flags)
   logs[f]=dict(local_date=dt.datetime.fromtimestamp(p.stat().st_mtime,today.tzinfo).isoformat(),sha256=sha(p),platform=platform,options=options,
      evidence=[l[m.start():m.start()+320] for l in lines if ' [log]' not in l and (m:=event.search(l))])
  else:logs[f]={'status':'No log found'}
 return logs
def sample_route():
 stages=[[] for _ in maps]
 for line in route_log.splitlines():
  m=re.search(r'WALK_(?:POS|STEP) map=(\d).*?(?:loc|pos)=X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)',line)
  if m and int(m[1])<3:
   a=list(map(float,m.groups()[1:]))
   if a[2]<2000:stages[int(m[1])].append(a)
 return stages
def table(file,cols,rows):
 file.parent.mkdir(parents=True,exist_ok=True)
 with file.open('w',newline='',encoding='utf-8-sig') as fp:
  w=csv.writer(fp)
  w.writerow(cols)
  for row in rows:w.writerow([json.dumps(v,ensure_ascii=False) if type(v) in [list,dict] else v for v in row])
def registry():
 assets={x['path']:x for x in get('assets') if 'GeneratedClass' not in x['kind'] and x['kind']!='ObjectRedirector'}
 keep=[x for x in assets.values() if 'Blueprint' in x['kind'] or x['kind'] in ('AnimSequence','BlendSpace','Skeleton','SkeletalMesh','SoundClass','SoundWave','World','InputAction','InputMappingContext') or x['path'].startswith('/Game/Wira/Campaign/Foundry/') or x['path'] in ('/Game/Wira/Campaign/M_WiraInvestigation','/Game/Wira/Rooms06/M_WiraPalette')]
 dump(pkg/'Source'/'Asset_Inventory.json',dict(counts=collections.Counter(x['kind'] for x in assets.values()),selected=keep))
 return assets
def source():
 files=[Path('Wira.uproject'),Path('Tests/WiraMarketCode.cpp')]+sorted(f for f in Path('Source').rglob('*') if f.suffix in ('.h','.cpp','.cs'))+sorted(Path('Config').rglob('*.ini'))
 classes=[];manifest={}
 for f in files:
  data=src(f)
  if f.suffix=='.ini':
   data='\n'.join(l for l in data.splitlines() if not reserved_config.search(l))
  verify_safe(f,data)
  path=pkg/'Source'/f
  text(path,data)
  manifest[f.as_posix()]=sha(path)
  if f.suffix=='.h':
   for name,parent in re.findall(r'(?m)^\s*class\s+(?:WIRA_API\s+)?(\w+)\s*(?:final\s*)?:\s*public\s+(\w+)',data):classes.append([name,parent,f.as_posix()])
 table(pkg/'Source/Classes.csv',['class','base','header'],classes)
 return manifest,classes
def stage(n,i,route,spawns,tested):
 folder=pkg/'Maps'/n;folder.mkdir(exist_ok=True,parents=True)
 e=get(n);a=e['actors'];r=get(n+'_runtime');runtime=r['actors']
 if len([x for x in runtime if label(x)=='WiraEnemyCharacter'])!=1:raise ValueError('Suspect count')
 nav=get(n+'_nav') if (raw/(n+'_nav.json')).exists() else {'grid':[]}
 grid=nav['grid'];connected=[p[:3] for p in grid if p[3]]
 saved={x['name']:x for x in a}
 scene=[x for x in a if label(x)=='StaticMeshActor' and classify(x)!='sky']
 geo=bounds(scene)
 ground=bounds([point(x) for x in connected])
 limits=bounds([x for x in a if label(x) not in ['GroupActor','WorldPartitionMiniMap'] and classify(x)!='sky'])
 room=bounds([x for x in runtime if loc(x)[2]>10000])
 exclude=[x['label'] for x in a if label(x)=='StaticMeshActor' and classify(x)=='sky']
 game=[];markers={};numbers=collections.Counter()
 def mark(x,key,kind,desc,access='未逐点验证',related='',source='PIE'):
  x.update(id=key,category=kind,gameplay_function=desc,accessibility=access,objective=related,source=source)
  if key:markers[key]=loc(x)
  game.append(x)
 def virtual(key,pos,cls,kind,desc,access,ref,ext=None):
  d=dict(name=key,label=key,actor_class=cls,asset=None,location_cm=pos,rotation_pyr_deg=None,scale=None,collision_enabled=None)
  if ext:
   d.update(min_cm=[c-t for c,t in zip(pos,ext)],max_cm=[c+t for c,t in zip(pos,ext)],dimensions_cm=[t*2 for t in ext])
  mark(d,key,kind,desc,access,ref,'C++ + '+run+'.log')
 links={}
 for x in runtime:
  if label(x)=='WiraPuzzleGateway':
   z=x['entrance_number']
   for k in ['room','return_point','station']:links[x[k]]=z
   links[x['name']]=z
  if label(x)=='WiraEnemyCharacter':
   numbers['enemy']+=1
   for j,k in enumerate(x.get('patrol_points',[])):links[k]='E%d.%d'%(numbers['enemy'],j+1)
 for x in runtime:
  t=label(x);numbers[t]+=1;num=str(numbers[t]);z=links.get(x['name'],'')
  key='';access='不适用或未实测';ref='';kind=fact(x);desc=kind
  if t=='StaticMeshActor':key='R';kind='坡道';desc='护栏中间的上行坡道';ref='X';access='步行已测'
  if x['name'] in saved and label(saved[x['name']])==t:
   x['editor_location_cm']=loc(saved[x['name']])
   x['editor_label']=saved[x['name']]['label']
  if t=='WiraFieldNode':
   lines=[(d[0],[float(q) for q in d[1:]]) for d in re.findall(r'CITY_NODE stage='+str(i)+r' \S+ (.+?) X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)',route_log)]
   names=list(dict.fromkeys(title for title,_ in lines))
   title=x['file']['title']
   if not any(t==title and math.dist(loc(x),pos)<2 for t,pos in lines):
    raise ValueError('PIE panel differs from gameplay route. Check '+n+' '+title)
   key='D'+str(names.index(title)+1)
   kind='训练设备' if not i else '必查故障'
   desc=title+' / R 切换调查，保持注视，按现场提示操作'
   ref='Training' if not x.get('gateway') else 'P'+links[x['gateway']]
   marker='CITY_LOG stage='+str(i)+' node='+title+' id='+x['file']['evidence_id']
   x['verification_runs']=[log for log,events in tested.items() if marker in events.splitlines()]
   access='路线日志已登记' if x['verification_runs'] else 'PIE 观测，未找到登记事件'
  if t=='PlayerStart':
   active=math.dist(loc(x)[:2],r['origin'][:2])<20
   key='S' if active else 'S0';desc='本关起点' if active else '原地图起点，战役未选用';access='出生成功' if active else '未验证'
  if t=='TargetPoint':
   if z.startswith('E'):desc='巡逻锚点';ref=z.split('.')[0]
   elif z:desc='回城点';ref='P'+z;access='流程返回成功'
   else:desc='编辑器标记，未确认运行时依赖'
  if t=='WiraCharacter':desc='玩家起始采样，非复活点'
  if t=='WiraEnemyCharacter':
   ref='E'+num;desc='巡逻／追击快照，出生点另列';access='该关逮捕流程已通过'
  if t in ('WiraPuzzleGateway','WiraPuzzleRoom','WiraPuzzleStation'):
   ref='P'+z;access='自动路线通过';key=ref if t=='WiraPuzzleGateway' else ''
   if t=='WiraPuzzleGateway':desc='对应证据核实后显示，停留 1 s。boxes 记录初始关闭的触发器'
  if t=='WiraPuzzleClue':ref='P1';access='三牌读取通过'
  if t=='WiraEvidencePickup':
   key='C'+x['codex_id'][-1];ref='P'+key[-1] if i else 'E1';access='自动路线拾取通过';desc=x['codex_id']
  if t=='WiraLevelPortal':key='X';desc='蓝门至 Main';access='通关触发成功'
  if t in ('BP_WiraExitScreen_C','WiraExitTerminal'):ref='X';desc='接收 E 交互和状态更新';access='已交互'
  mark(x,key,kind,desc,access,ref)
 for j,p in enumerate(spawns):virtual('E'+str(j+1),p,'Spawn event','出生事件','敌人生成位置，非采样位置','该关已逮捕','Arrest')
 if i:
  event=re.search(r'WIRA_DEPLOY stage='+str(i)+r' surface=(\S+) actor=(\S+) point=X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)',route_log)
  if not event:raise ValueError('Missing deployment evidence')
  virtual('X',list(map(float,event.groups()[2:])),'Interaction point','终端瞄准点','逮捕 1 人并回收 3 件后 E 结算','已交互','Lvl2' if i==1 else 'End of build')
  game[-1].update(runtime_surface=event[1],runtime_terminal=event[2],interaction_range_cm=150,default_input='Interact (E)',status='LOCKED / READY')
  kiosk=next(x for x in scene if (x['asset'] or '').endswith('/Cube_004.Cube_004') and ('wallshutter' if i==1 else 'endingTerminalSlums') in x['asset'])
  mark(kiosk.copy(),'','终端模型','从开局可见，原模型遮挡和命中检测','已到达','X','Editor + C++')
 if not i:
  for key,p in [('B',[1508,657,67]),('T',[524,658,773])]:virtual(key,p,'Surface reference','路线点','木板底端' if key=='B' else '车顶','步行验证','可选探索')
 vecs=['location_cm','rotation_pyr_deg','scale','min_cm','max_cm','dimensions_cm']
 keys=['id','name','label','actor_class','asset','category','source','collision_enabled','gameplay_function','accessibility','objective']
 table(folder/'Gameplay_Actors.csv',keys+[k+'_'+c for k in vecs for c in ('pyr' if k.startswith('rotation') else 'xyz')]+['location_m','links_and_properties'],[[x.get(k) for k in keys]+sum([x.get(k) or [None]*3 for k in vecs],[])+[meter(loc(x)),{k:v for k,v in x.items() if k not in keys+vecs}] for x in game])
 dump(folder/'Gameplay_Actors.json',game)
 env=[];counts=collections.Counter()
 for x in scene:
  kind=classify(x);counts[kind]+=1
  if kind=='prop' and max(x['dimensions_cm'])<300:continue
  x['category']=kind
  env.append(x)
 blocking=[x for x in scene if x['collision_enabled'] and any('ECR_BLOCK' in k and 'NO_COLLISION' not in k and 'PHYSICS_ONLY' not in k for k in x['primitive_modes_pawn'])]
 dump(folder/'Environment_Layout.json',dict(scope='Editor. Categories inferred from mesh names and bounds. Small generic props aggregated. Actor flags are not collision geometry.',loaded_classes=collections.Counter(map(label,a)),blocking_volumes=[x for x in a if label(x)=='BlockingVolume'],static_categories=counts,omitted_small_props=len(scene)-len(env),static_meshes=env))
 dump(folder/'Navigation_Samples.json',dict(columns=['x_cm','y_cm','projected_z_cm','non_partial_route_from_start'],route_sample_xyz_cm=route,**nav))
 b=dict(package=e['path'],editor_mode=e['mode'],runtime_mode=r['mode'],axes='X Y Z, 1 UU = 1 cm, +Z up',editor_actor_count=len(a),all_loaded_actor_bounds_including_sky=bounds(a),non_sky_actor_bounds=limits,environment_static_mesh_bounds=geo,excluded_sky=exclude,separate_puzzle_bounds=room,observed_street_player_capsule_centers=bounds(list(map(point,route))),approx_connected_floor_envelope=ground,projected_area_m2=len(grid) if grid else None,approx_connected_area_m2=len(connected) if grid else None,editor_mesh_count=len(scene),pawn_query_block_configured=len(blocking),navigation_note='1 m grid near street elevation. Non-partial start path means AI path candidate only. Bounds are point envelopes. Disconnected and higher surfaces are not playable area claims.')
 dump(folder/'Map_Bounds.json',b)
 return b,markers,env,connected,game
