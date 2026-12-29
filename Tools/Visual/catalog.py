"""Generate file-backed asset maps. Pass successful UE log basenames from this revision."""
from pathlib import Path
import sys,json,re,collections
v=Path("Saved/Visual")
get=lambda p:json.loads(Path(p).read_text(encoding="utf8"))
pkg='/Game/Wira/Campaign/Combat/Takes/'
base=Path("Content/Wira/Campaign/Combat/Takes")
logs={}
for name in sys.argv[1:]:
 assert re.fullmatch(r'\w+',name)
 s=Path('Saved/Logs',name+'.log').read_text(encoding='utf8',errors='replace')
 assert 'Result={Success}' in s and 'Result={Fail}' not in s,name
 logs[name]=s
seen={n:set(re.findall(r'FIN_CLIP (\w+)',s)) for n,s in logs.items()}
vis=get(v/'mapping.json')
lib=get('Saved/Library/manifest.json')
sources={'KickL':'Kicking','KickR':'Kicking','Walk':'Standard Walk','Fall':'Dying','Shock':'Being Electrocuted','Hurt':'Reaction','Impact':'Hit Reaction'}
def origin(key):
 if key in vis:
  item=vis[key]
  ref=item['source']
  if 'peak' in item:
   return ref+f" · 0–{item['end']} 帧"+(f" · 峰值 {item['peak']}" if item['peak'] else '')
  return ref+' · '+origin(ref.split('/')[-1])
 if key in lib:return lib[key]['source']
 act=key.split('_')[-1]
 if act in sources:return 'D:/Downloads/'+sources[act]+'.fbx'
 if act in ('Aim','Rifle','Fire','Ready','Stun'):return 'D:/Downloads/Idle Aiming.fbx + 项目枪械手位'
 if act in ('Ride','Brake','Rush'):return '项目骑姿 + Suzuki 约束'
 if act in ('Cuff','Cuffed','Kneel'):return '原有 Wira 逮捕动作'
 return 'Wira 原有离线关键帧'
md=['# Wira 动作与骨骼映射','',
'2026-12-27 · UE 5.7.4。表内给出 Unreal 长包名。对象引用为包名后接点和同名资产。日志列仅代表运行时选择过该序列。','',
'## 骨骼与播放','',
'- SK_Visor 从未弯曲的 SK_Hero FBX 派生，沿用 M_Hero、UV 和盔甲。新建 SK_Visor_Skeleton，52 骨。原 SK_Guard、SK_Hero、SK_Cable、SK_Rover、SK_VIP 及骑手均保留。身体 22 骨的角色没有新增逐指控制，Mat Rempit 保留原 65 骨。',
'- 源骨架取 pelvis、clavicle、upperarm、lowerarm、hand、thigh、calf、foot 和 ball。目标以 Hips 为根，按 bind pose 重建左右 Shoulder → Arm → ForeArm → Hand 与 UpLeg → Leg → Foot → ToeBase。由目标轴、肘平面与两段长度解姿态。没有新增 IK Rig、IK Retargeter 或 Animation Blueprint 资产。',
'- UWiraPoseInstance 在 game thread 选取骨架匹配的 Montage，worker 按原战斗时钟采样 AnimSequence。先检查自定义覆盖和原生移动，再查找 Vis、Lib、Fin。无兼容序列时回退至原求解，首次记录 WIRA_POSE_FALLBACK。Training 的回退为原有路径。',
'- 第一人称 Guard、Left、Right 源自 Crunch，锁骨限制在镜头同侧，前臂分担轴向旋转。每手 Thumb、Index、Middle、Ring、Pinky 三节。七个基础姿势见 Saved/Visual/poses.json 和 Wira_Hands.blend 时间轴。实际烘焙在 perform.py 里再叠加收拳、拇指和扳机指修正。Cuff 沿用原 22 骨旋转，新增指节保持 bind，没有重做逮捕动作。',
'- SM_FinBullpup 使用 Grip、Support 和 Muzzle。Stun Gun 使用 FPGun 枢轴偏移。IK 只作用于第一人称持枪，保持手腕方向。移动仍用原 guard 或持枪姿态和相机移动，Visor Walk 是备用。Hero 第三人称由 Walk 变速。没有新增独立 Run。',
'- Suzuki 车架以轮轴和座面为参照，座面在后方约 20 cm 处高约 80.6 cm。目标骨架坐标以 cm 表示，髋高 89.5、手腕 (±28,36,99)、足 (±21,−19,36)。烘焙双段 IK 有可达性限制。Windup、Rush、Brake 驱动骑姿。保留切换时隐藏和重新出现的做法，没有制作完整跨腿上下车动作。',
'- Mat Rempit 原生移动位于 /Game/Wira/Campaign/Characters/MatRempit/ 下的 A_Rempit_Idle、A_Rempit_Walk、A_Rempit_Jog，移动优先这些片段。Khaimera Idle 是 additive，Rover Rest 使用 Throw 预备帧往返采样。','',
'## 各状态默认资产','',
'物理命中时序独立于下表。出拳目标接触时间为归一化 0.4，踢击 0.43，设备 0.43 秒离手。该表包含备用片段。','',
'| 角色 / 状态 | 来源 | AnimSequence | Montage | 出现于 |','|---|---|---|---|---|']
m={}
for key in sorted(p.stem for p in base.glob('A_*.uasset')):
 if not key.startswith(('A_Vis_','A_Fin_','A_Lib_')):continue
 _,prefix,tag,action=key.split('_',3)
 m[tag,action]=key
for (tag,action),key in sorted(m.items()):
 assert (base/('M_'+key+'.uasset')).exists(),key
 used=', '.join(n for n,s in seen.items() if key in s) or '未出现'
 md.append(f'| {tag} / {action} | {origin(key)} | {pkg}{key} | {pkg}M_{key} | {used} |')
md+=['','Saved/Visual/mapping.json 包含源片段区间、帧数、最大相邻帧角差和 40% 时刻的腕部位置。单点不能证明全程无穿插。']
Path('Docs/WIRA_ANIMATION_ASSET_MAPPING.md').write_text('\n'.join(md)+'\n',encoding='utf8')
selected=get(v/'preview.json')
fx=get(v/'migrated.json')
md=['# Wira 战斗特效映射','','2026-12-27 · staging 为 E:/Unreal Game Project/WiraAnimationLibrary。经 AssetTools 迁移 5 个 Cascade ParticleSystem，依赖闭包 72 个包，复用旧包 32 个，新包 40 个。完整新增路径与类型见 Saved/Visual/migrated.json。未迁移角色、地图或音乐。','',
'## 粒子筛选与使用','',
'日志列仅代表观察到 WIRA_FX 创建事件，不能证明每个子发射器都显示。原预览采用临时 Simulate 世界，部分粒子在捕获时刻不可见。','',
'| 粒子包 | 操作 | 实际用途 | 出现于 |','|---|---|---|---|']
use=['旧橙色火花退出拳击路径','Cable 放电冲击','VIP 掌击与范围释放','VIP 破盾、过载和终结','Cable 蓄电','Stun Gun 命中','摩托起步和制动尘雾','宽幅拖尾遮挡，未迁移','Scavenger 装置干扰','未采用','VIP 护盾、蓄力与故障火花','暖色圆环，未采用']
for i,p in enumerate(selected):
 kind='本次新增' if p in fx else '历史资源' if i<4 else '预览候选'
 active=', '.join(n for n,s in logs.items() if 'WIRA_FX '+p.split('/')[-1]+' ' in s) or '未观察到'
 md.append(f'| {p} | {kind} | {use[i]} | {active} |')
md+=['','## 本地材质与反馈','','第一版 VisualA 在 Main 和 Lvl2 夜景曝光下，预警偏暗。VisualB 仅在 Perimeter、Lane 与 Pylon 内以 EyeAdaptation 做有上限的补偿，调整垂直箭头的 UV 方向。原关卡曝光、危险区域、数值和预警时间未改。两组版本分别打包并保留。','',
'/Game/Wira/Campaign/Combat/ 下新建 7 个 additive unlit 材质。M_Vis_Perimeter 分段环、刻度和收缩脉冲。M_Vis_Lane 方向箭头和边带。M_Vis_Pylon 周边立体短标记。M_Vis_Bloom 蓄力和枪口。M_Vis_Ion 电弧与弹道。M_Vis_Stream 尾迹与蓝白短火花。M_Vis_Barrier 轮廓护盾。材质生成脚本为 Tools/Visual/materials.py。','',
'1. 保留 S_Arc、S_Surge、S_Rev、S_Skid 等音效触发以及原 HUD。声音实际听感未验收。',
'2. 风险区随 Windup 增强。装置半径 185 cm、电场 188 cm、VIP 范围爆发 260 cm，Palm 长 255 cm、半宽 85 cm。冲刺按玩家胶囊半径加 32 cm 显示直线范围，前轮延伸 78 cm。平面投影不能表示全部扫掠端部、遮挡与地形高差。',
'3. 发射按原窗口触发。Scavenger 持盘阶段不提前报告 HasDevice。释放后沿原轨迹飞行，保留通路检查。瞬发粒子自动销毁并有硬时限，武器接触 0.38 秒、其他 0.85 秒。一次近战或步枪命中 3–6 个短火花，生命周期不超过 0.094 秒。-WiraLowFX 缩减装饰，保留预警。','',
'移除攻击显示中 M_Field 实色覆盖、橙色警戒值、实体 WarningStrip 和 VoltageRim、立体电弧与枪口球。保留组件名、旧包、可配置 WarningSurface 和物理装置主体。没有使用强制镜头旋转。未将 Cascade 转成 Niagara。']
Path('Docs/WIRA_VFX_ASSET_MAPPING.md').write_text('\n'.join(md)+'\n',encoding='utf8')
print(len(m),'states',len(vis),'new takes',collections.Counter(fx.values()))
