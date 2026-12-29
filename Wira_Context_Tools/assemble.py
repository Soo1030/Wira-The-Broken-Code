from bundle import *
from itertools import combinations
tiles=[('Training','Lorry run'),('Slums','Main'),('Industrial','Lvl2')]
ideas=[[(1800,1400,'Kerb / observe'),(2100,300,'South lane / clue')],[(900,2600,'Rear bay / witness'),(200,-800,'Approach / verify')],[(-1000,-1000,'Hall / inspection'),(200,4000,'Yard / clue')]]
zooms=[[-2050,8050,-1900,3650],[-1600,2000,-2850,3180],[-2900,1200,-2850,5250]]
puzzles=[[],['Code Lock','Circuit','Records'],['Pressure','Timing','Crane']]
def shape(t):return ' × '.join(f'{x:.2f}' for x in t)
def plot(n,i,b,m,env,c,game,route):
 grid=get(n+'_nav')['grid']
 visual=[]
 for o in env:
  if o['category'] in ('flat_surface','street_floor','prop') or o['max_cm'][2]<120:continue
  visual.append(o['min_cm'][:2]+o['max_cm'][:2]+[int(o['category']=='building_candidate')])
 names={'S':'Campaign start','S0':'Authored start','B':'Plank entry','T':'Lorry roof','X':['Portal to Main','Deploy to Lvl2','Deployment'][i],'R':'Exit ramp'}
 for x in game:
  if x.get('id','').startswith('D'):names[x['id']]=x['gameplay_function'].split(' / ')[0]
 marks=[]
 for j in range(1,4):
  names['C'+str(j)]=('Training Codex','Data Fragment','Data Core')[i]+' '+str(j)
  names['E'+str(j)]=['Training','Mat Rempit','Cable Thief'][i]
 if not i:names['P1']='Uplink practice'
 for j,k in enumerate(puzzles[i]):names['P'+str(j+1)]=k
 for j,(x,y,t) in enumerate(ideas[i]):
  key='U'+str(j+1)
  m[key]=min(c,key=lambda p:math.dist(p[:2],[x,y]));names[key]=t
 for k in sorted(m):
  marks.append(dict(id=k,desc=names[k],p=m[k],color={'E':'FF918A','S':'FFFFFF','P':'83CEFF','C':'FCD45A','X':'5CF5AD','U':'E3A0FF','D':'67F3ED'}.get(k[0],'BCDBF9')))
 full=[min(p[0] for p in grid)-300,max(p[0] for p in grid)+300,min(p[1] for p in grid)-300,max(p[1] for p in grid)+300]
 for k in ('S0','S'):
  if k in m:
   full[0]=min(full[0],m[k][0]-300);full[1]=max(full[1],m[k][0]+300);full[2]=min(full[2],m[k][1]-300);full[3]=max(full[3],m[k][1]+300)
 shots=[['WalkStart','WalkPavement','WalkJunction','WalkRamp','WalkLorry'],['WalkMain','WalkTerminal','WalkLockedMain','WalkUnlockMain','WalkResultMain','WalkPuzzle0','WalkPuzzle1','WalkPuzzle2','WalkFailed','WalkReminder'],['WalkYard','WalkDispatch','WalkLockedYard','WalkUnlockYard','WalkEnd','WalkPuzzle3','WalkPuzzle4','WalkPuzzle5']][i]
 shots+=['WalkScan0_0','WalkScan0_1'] if not i else ['WalkScan%d_0'%i]+['WalkState%d_%d'%(i,j) for j in range(4)]
 if i==1:shots+=['WalkRider','WalkCuffs']
 views=get(n+'_views')
 dump(raw/(n+'_plot.json'),dict(map=n,views=[v[0] for v in views],shots=shots,boxes=visual,marks=marks,grid=grid,route=route,zoom=zooms[i],full=full,connected=len(c)))
 folder=pkg/'Maps'/n
 table(folder/'Distances.csv',['From','To','XY_m','XYZ_m','walk_420cm_s_lower_bound_s'],[[a,d,round(math.dist(m[a][:2],m[d][:2])/100,2),round(math.dist(m[a],m[d])/100,2),round(math.dist(m[a][:2],m[d][:2])/420,1)] for a,d in combinations(sorted(m),2)])
 dump(folder/'View_Reference.json',dict(units='cm',axes='Top: +X up, +Y right. Orthographic width spans horizontal axis. Side looks along +X. Perspective FOV 65 degrees.',views=[dict(file=k+'.jpg',camera=pos,pitch_yaw=rot,orthographic_width_cm=w or None,resolution=[sx,sy],cm_per_pixel=round(w/sx,4) if w else None) for k,pos,rot,w,sx,sy in views],points=marks))
 g=b['environment_static_mesh_bounds'];h=b['approx_connected_floor_envelope'];p=b['observed_street_player_capsule_centers']
 doc=f"""# {n} · {b['package']}

已验证 Editor 读取 {b['editor_actor_count']} 个 Actor。关卡 GameMode Override 为 {b['editor_mode'] or 'None'}，PIE 实际类为 {b['runtime_mode']}。未覆盖未加载的 World Partition 单元。

| 口径 | XYZ 最小值 cm | XYZ 最大值 cm | XYZ 尺寸 m |
|---|---|---|---|
"""
 for name,row in [('环境静态几何',g),('含任务物的非天空 Actor',b['non_sky_actor_bounds']),('独立高空房间',b['separate_puzzle_bounds']),('连通地面采样包络',h),('已走路线的角色中心',p)]:
  if row:doc+=f"| {name} | {row['min_cm']} | {row['max_cm']} | {shape(row['dimensions_m'])} |\n"
 doc+=f"""
环境尺寸为 **{shape(g['dimensions_cm'])} UU**，包括地板、远景、地下构件，排除天空球。全 Actor 原始范围见 Map_Bounds.json。地面包络只围住样本中心，Z 是地表起伏，不含角色身高。请勿用长乘宽表示可玩面积。

- 初始 PIE 在街道层投影 {len(grid)} 个 1 m 网格点，其中 {len(c)} 个可由起点找到完整 AI 路径，面积粗估 {len(c)} m²。另有 {len(grid)-len(c)} 个投影点未返回完整路径。门锁、动态敌人、跳跃、高层与屋顶另验。
- Editor 静态几何中有 {b['pawn_query_block_configured']}/{b['editor_mesh_count']} 个 Actor 至少有一个可查询且阻挡 Pawn 的组件。该比例只描述配置，不代表有效物理覆盖面积。运行时碰撞盒在 Gameplay_Actors.json 的 boxes，extent_cm 为局部半长。
- NavMesh_View 是按坐标重绘的采样图。Annotated_Map 聚焦任务路线。两图都是 +X 向上、+Y 向右，非指南针北。对应实拍的相机和比例见 View_Reference.json。
- 观察范围内小装饰按类别计数。结构候选由标签和尺寸推断，门、窗、屋顶和建筑外壳均未据此判定可进入。

| ID | 作用 | XYZ cm | 距有效起点直线 m |
|---|---|---|---|
"""
 for q in marks:doc+=f"| {q['id']} | {q['desc']} | {q['p']} | {math.dist(m['S'][:2],q['p'][:2])/100:.1f} |\n"
 doc+='\n## 嫌疑人与入口\n\n|出生事件|类型|感知半径 m|巡逻锚点 XYZ cm|最近平台与初始距离|\n|---|---|---|---|---|\n'
 for actor in game:
  if not actor.get('enemy_kind'):continue
  eid=actor['objective']
  pts=[loc(p) for k in actor['patrol_points'] for p in game if p['name']==k]
  near=min((k for k in m if k.startswith('P')),key=lambda k:math.dist(m[k][:2],m[eid][:2]),default=None)
  pad=('%s · %.1f m'%(near,math.dist(m[near][:2],m[eid][:2])/100)) if near else '无平台'
  doc+=f"|{eid}|{actor['enemy_kind'].split('.')[1].split(':')[0]}|{float(actor['detection_range'])/100:g}|{pts or '无巡逻锚点'}|{pad}|\n"
 doc+='\n绑定关系见 Gameplay_Actors.json 的 patrol_points。锚点不是实际每帧轨迹。直线处于感知半径内也可能被遮挡。教学阶段有被动保护。城区未恢复全部设备时，尚未交战的满血嫌疑人首次察觉半径上限为 Main 4.8 m、Lvl2 6.7 m。\n'
 text(folder/'Map_Overview.md',doc)
 def dist(a,b):return f"{math.dist(m[a][:2],m[b][:2])/100:.1f}"
 if not i:
  obj=f"从 S 出发，移动、转向、冲刺、跳跃。按 R 开启调查，依次注视 D1 和 D2，D1 要按 E，D2 自动核实，P1 是无奖励的可选 Circuit 练习。再关闭调查。教学目标 E1 距出生点约 {dist('S','E1')} m。完成教学与逮捕，再走 {dist('E1','C1')} m 到 C1。拿到 Training Codex，前往约 {dist('C1','X')} m 外的 X 蓝门。木板 B 与车顶 T 是可选路线。"
 else:
  obj="D1–D3 必须分别核实，顺序不限。核实后仅开启对应的 P1–P3，解题才恢复该组设备。逮捕 E1 一人，每间房各回收一件，共三件。触发顺序自由。达标后按距离提示前往 X，瞄准机身按 E 查看结算。"
  obj+='\n\n|入口|小游戏|入口至玩家出生点 m|入口至奖励 m|回城坐标 cm|收集 ID|\n|---|---|---|---|---|---|\n'
  for j,title in enumerate(puzzles[i],1):
   pad='P'+str(j);item='C'+str(j);gate=next(x for x in game if x['id']==pad)
   ret=next(x for x in game if x['name']==gate['return_point'])
   obj+=f"|{pad}|{title}|{dist('S',pad)}|{dist(pad,item)}|{loc(ret)}|{next(x['codex_id'] for x in game if x['id']==item)}|\n"
  obj+=f"\nX 始终可见。红灯表示锁定，可按 E 查缺项。绿灯允许 E 结算。C2 到 X 直线约 {dist('C2','X')} m。可继续探索并再次交互。"
  obj+="第一关沿出口坡道（地图标记 R）上行，确认 NEXT LEVEL 后进入工业区。" if i==1 else "第二关沿吊机旁通道进入出口平台坡道靠近。第三关尚未交付，NEXT LEVEL 禁用。"
 records=[]
 for actor in sorted((x for x in game if x['id'].startswith('D')),key=lambda x:x['id']):
  ref=actor['objective']
  evidence=dict(marker=actor['id'],actor=actor['name'],position_cm=loc(actor),label=names[actor['id']],file=actor.get('file',{}),verification_runs=actor['verification_runs'])
  if ref.startswith('P'):
   gate=next(x for x in game if x['id']==ref)
   station=next(x for x in game if x['name']==gate['station'])
   title=puzzles[i][int(ref[1:])-1] if i else 'Circuit'
   if title.upper().replace(' ','_') not in station['puzzle_kind']:raise ValueError('Gateway mismatch '+n+ref)
   evidence.update(gateway=gate['name'],gateway_marker=ref,gateway_position_cm=loc(gate),puzzle=title,station=station['name'],
    codex_id=None if not i else next(x['codex_id'] for x in game if x['actor_class']=='WiraEvidencePickup' and x['name']==station['reward']),xy_distance_m=round(math.dist(loc(actor)[:2],loc(gate)[:2])/100,2))
  records.append(evidence)
 if len(records)!=(3 if i else 2) or len(set(e['file']['evidence_id'] for e in records))!=len(records):
  raise ValueError('Unexpected evidence count or duplicate ID in '+n)
 dump(folder/'Investigation.json',records)
 obj+='\n\n| 标记 | 调查设备 | Actor | XYZ cm | 关联对象 | 至入口 m |\n|---|---|---|---|---|---|\n'
 for e in records:
  objective=e.get('puzzle','教学设备')
  obj+=f"|{e['marker']}|{e['label']}|{e['actor']}|{e['position_cm']}|{objective}|{e.get('xy_distance_m','—')}|\n"
 text(folder/'Existing_Objectives.md','# 当前目标\n\n'+obj+'\n距离为平面直线。AI 出生位置取自成功运行日志，巡逻点与实际 Actor 的关联取自 PIE。路径不保证直线可走。')
 used=[pt for k,pt in m.items() if k[0] not in 'U' and k!='S0']
 near=sum(any(math.dist(p[:2],q[:2])<=500 for q in used) for p in c)
 text(folder/'Map_Utilization.md',f"""# {n} 空间复核

在 {len(c)} 个起点连通样本中，{near} 个距至少一个标注的现有点不超过 5 m，{len(c)-near} 个更远。该半径是分析参数，不是任务触发范围。未统计连续巡逻、回城点和所有经过区域，不等于使用率。

{src('Wira_Context_Tools/'+n+'.md')}

## 两个候选点 · 未实施

"""+'\n'.join(f"- {k} {names[k]} 位于 {m[k]} cm。距最近现有标记 {min(math.dist(m[k][:2],q[:2]) for q in used)/100:.1f} m。PIE 有完整导航路径，未验证玩家实际进入、遮挡或安全。" for k in ['U1','U2'])+'\n\n全部平面距离和理论行走时间见 Distances.csv。跨高空房间不计算步行时间。')
 return [n,shape(g['dimensions_m']),shape(h['dimensions_m']),len(c),len(grid),near]
def build():
 pkg.mkdir(parents=True,exist_ok=True)
 assets=registry();manifest,classes=source()
 logs=parse_test()
 dump(pkg/'Test_Evidence.json',logs)
 tested={name:'\n'.join(info.get('evidence',[])) for name,info in logs.items()
         if route_passed('\n'.join(info.get('evidence',[])))}
 # Repeated START and RETRY can spawn the same suspect more than once.
 spawn=list(dict.fromkeys(re.findall(r'WIRA_SUSPECT \S+ X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)',route_log)))
 spawn=[list(map(float,x)) for x in spawn]
 if len(spawn)!=3:raise ValueError('Expected three distinct campaign spawns, check '+run)
 routes=sample_route()
 summary=[]
 for i,n in enumerate(maps):
  b,m,env,c,ga=stage(n,i,routes[i],[spawn[i]],tested)
  summary.append(plot(n,i,b,m,env,c,ga,routes[i]))
 print(summary)
 return summary,assets,manifest,classes
