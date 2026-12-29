# Wira PC 战斗表现验收

> 2026-12-28 · 手部姿势、枪口和场景提示已接入 VR，握持舒适度与双眼观感待测。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

实机抽查见 Saved/Feel/Review.html。Comparison.jpg 左侧 VisualD、右侧第二版。同画质下，Main 红色骑手、车身和排气管更清楚，Lvl2 断电时可以分辨上身、双臂、脚下亮区和电击枪。保留暗巷，部分手部和 Tower 背景仍较暗。Budget.jpg 在低特效仍有车道方向箭头、骑手和警告条。

Scanner.jpg 取自 VisualFullD 和第二版 FeelGlow 超时前的有效截图。旧 HOSTILE 与 3.7 m 重叠，第二版已经分开。Tower 倒地未上铐时应显示 E，Main 逮捕计数变成 1/1 后提示消失。Current.jpg 选自 FeelGlowB 全程的 492 张截图，包含训练、摩托、装置警告和闪避、护盾、破盾、倒地和结局。动作相位和观察方向不完全相同。

PlayerShots.jpg、VIPShots.jpg 和前两段录像是隔离场景，部分采用侧视观察。可以辨认拳套、踢击、电击枪、干扰装置核心与圆环、步枪和倒地。近景敌方手指仍偏僵，部分动作被 HUD 或身体遮挡。未做逐帧握把、指尖、脚踏接触或四方向人工验收。

修复长帧采样、空旷踢击位移、Scanner 标签与逮捕后提示残留，以及一次伤害跨两阶段时的重复进阶音。两个历史存档在内存中读取成功。仍有 Nanite 透明材质、地图初始化时的 RecastNavMesh 警告、训练专用动作缺失、敌人手指和部分远灯亮度待查。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

2026-12-27 · Windows · Unreal Engine 5.7.4 · Wira.uproject

## 重现与修改

- 基线为 12 月 26 日的 LibraryA。对照旧截图和素材后发现，原 SK_Guard 仅有 22 根骨骼，手指共享手掌权重，手形还受导出时的固定卷曲影响。原 SK_Hero 手套末端可分离。Blender 在 z 约 92 cm 截面的连通性检查找到两侧各五指。
- 以原角色导出建立独立 SK_Visor，新增手指三段链和逐指权重。按相连三角面平滑指缝，保留原 UV、护具和材质，裁剪上臂并填补边界。手指在 Blender 中预览时可卷曲。第一版进入 UE 后局部变换遗漏了 bind rotation，握拳显得松散。复查最终烘焙加入了 bind rotation。
- 旧动作把角色大幅扭身照搬到相机空间，左拳约 40% 时左肩横向坐标一度越过中心约 4.7 cm，导致袖口横穿画面。限制第一人称躯干扭转和锁骨方向后，同角度截图未再看到尖角横跨双手。没有改变伤害窗口。
- 复用 UWiraPoseInstance 和原 Montage 播放。详见 [逐状态与原始包路径](WIRA_ANIMATION_ASSET_MAPPING.md) 和 [粒子来源、材质与预警](WIRA_VFX_ASSET_MAPPING.md)。数字键、鼠标、射击判定、逮捕条件、任务和场景流程不变。PC 衍生手并未替代 VR 手。
- 备份位于 WiraPatchBackups/20261227_005054_Visual。原有 Combat 包和地图的 309 项 SHA-256 检查无差异，含 5 个 umap。新增 1 个 SkeletalMesh、1 个 Skeleton、41 个 AnimSequence、41 个 Montage、7 个本地材质、40 个从 staging 迁入的特效包。既有 4 个粒子全部保留在磁盘。

## 实现文件

| 位置 | 范围 |
|---|---|
| Source/Wira/Characters/WiraCharacter.cpp | PC ViewBody 选择，标识原 Stun Gun |
| Source/Wira/Combat/WiraPoseInstance.cpp | 优先选择新片段、转场、记录回退、双手持枪 IK |
| Source/Wira/Combat/WiraEffects.h、WiraCombatComponent.cpp | 朝向相机的发光条、蓝白枪口和命中、粒子生命周期 |
| Source/Wira/AI/WiraEnemyCharacter.h、WiraSignatures.cpp | 预警、前摇、持盘、释放、护盾、冲刺与制动 |
| Source/Wira/Tests/WiraBake.cpp、WiraCombatAutomation.cpp | 独立导入开关与固定游戏时间录制，不改检查断言 |
| Source/Wira/Tests/WiraRouteAutomation.cpp | 可选的装置后退测试与截图，不改变默认测试路线 |
| Config/DefaultGame.ini | 新增 4 条粒子 Cook 路径，Riktor 复用旧路径 |
| Tools/Library/retarget.py、Tools/Visual/ | 保证导入旧脚本时不重写原动作，新增拓扑、烘焙、材质、导出与验收工具 |
| Wira_Context_Tools/finale_snapshot.py | 导出新增骨架、动画、依赖清单和运行证据 |
| Content/Wira/Campaign/Combat/、Content/Paragon*/FX/ | 新资产名称及来源见映射表。没有修改原 Fab 项目或地图 |
| Docs/WIRA_*.md | 新增三份报告，保留以往记录并添加本次索引 |

## 验证层次

| 检查 | 实际记录 |
|---|---|
| 独立 C++ | 用 MSVC 编译并运行 Tests/ 下 4 个程序。rules_tests 4,328 项、Campaign Collections、9 题指导与 Crane 路线、Market 900 组密码及 2,700 项提示修正通过。详见 Saved/Visual/logic.log |
| 独立数据 | Tools/Visual/verify.py 检查 41 组共 1,965 帧，核对参考长度、单位四元数、左右手指层级、逮捕原骨骼旋转与原有包摘要。非 Cuff 新片段离线相邻局部旋转限幅 33°，这不能代替肉眼检查 |
| Unreal 构建 | Tools/Build.ps1，WiraEditor Win64 Development，主改动日志 Saved/Logs/LibraryBuildVisual3.log，补充装置边界和 QA 后的最终日志 Saved/Logs/LibraryBuildVisual4.log。UHT、编译、链接通过 |
| UE 资产 | VisualImport 重新导出 52 骨。VisualMigrate 新迁移 40 包。VisualMat 重载新依赖和 41 对动画。VisShoulder 最终重烘焙 41 组，全部通过时长检查 |
| 独立渲染的游戏世界 | UnrealEditor-Cmd -game，Wira.Play.CombatLab，VisPlayerHD 20、VisBossHD 22、VisAvoidB 11，三次 Result={Success}。这里是隔离测试场，不是人工 PIE |
| 失败保留 | VisualPlayerReview 首轮同步 1080p 截图时，只经历两帧就检查踢击，读到 0 cm，断言失败。普通速率 VisualLab 和 VisualCheck 都测到 80 cm。改用按模拟时间采样的录制器后，VisPlayerHD 在固定 24 Hz 同样测到 80 cm。极低实时帧率下的表现仍未排除风险 |

### 录制覆盖

- VisPlayerHD 核对了左拳与右拳各 10、踢击 10、Stun Gun 15、装置 50、未命中与不会重复结算、80 cm 击退、追踪、倒地与一次 E 逮捕。
- VisBossHD 核对了步枪 20、普通攻击 15、掌击 50、护盾开启、扫描弱点、破盾、阶段变化、非致命手段不会击杀、拒绝逮捕、失败重置和第三阶段爆发 50。
- VisAvoidB 核对了伏击 10、离开装置范围、电场未命中不叠层、接地冷却、释放宽限和 8 秒衰减。
- CombatLab 录像记录了 VisualA 逻辑与初版预警曝光。后续 VisualB 改动集中在 3 个预警材质。VisualA 和 VisualB 之间的代码和片段无差异。VisualC 为 Scavenger 落点增加了竖向提示，实际效果以最后的打包截图为准。

## 画面与限制

- Saved/Visual/SourceMotion.png 是基于 Unreal 源动画采样点绘制的投影。Saved/Visual/Angles/ 为目标 FBX 按烘焙键值生成的 Blender 多角度几何预览，每项取 0%、18%、31%、40%、60% 和 96%。两者均与 Unreal 实际截图分开。没有逐段人工打开 UE Animation Editor。
- Saved/Visual/BeforeAfter.jpg 使用旧版与本次真实截图。动作时刻略有差别。Saved/Finale/VisPlayerHD.mp4 与 VisBossHD.mp4 使用原始 1920×1080 渲染帧编码，无声，164 与 217 个样本，按游戏时间重复显示，约 12 个源样本每秒，输出 24 fps。不能用于评估实际机器帧率。
- 检查了双拳、踢击、Stun Gun、干扰装置、步枪、掌击前摇和接触、破盾与消散的抽样帧。可看到握拳和脉冲边界，投掷离手时能看到装置。近距离装置仍是圆盘造型。护盾和眩晕都有着色轮廓。旧敌人网格手指仍会呈放松姿态，握把接触尚未逐指验收。
- 保留原有 Mixamo 受击、倒地、逮捕和 Boss 最终倒下片段。没有逐角色重做所有反应，也没有把整套工程迁移到 VR。没有人工手感测试、音频监听、全部帧逐帧验收、VR 实机或 Shipping 构建。不能据此签署美术最终验收。

## 手动观感复查

1. 在 Content Drawer 进入 Content > Wira > Campaign > Combat，打开 SK_Visor，在 Skeleton Tree 展开 LeftHand 和 RightHand，检查各指三节骨骼。进入 Takes，打开 A_Vis_Visor_Left、Right 和两套持枪动作，拖动时间轴检查手腕、袖口、食指和扳机。
2. 选择 Play 下拉菜单 > Standalone Game，从 START 进入游戏。用 LMB、RMB 交替出拳，按 F 踢击，再用 1 持枪和 RMB 瞄准。以平视、上仰和下俯检查近裁剪与准星遮挡。
3. 在 Main 观察车把、脚踏、刹车，在 Lvl2 侧移退出电场。第三关观察 Scavenger 的手、装置和落点。最终战观察掌击箭头、盾破和倒下。检查不同亮度与手动快速切换装备时的表现。

## Windows Development 实测

- 最终 Windows Development 包加 -WiraDodgeDevice 通过完整路线。当前归档为 VisualD。 运行入口为 Saved/Wira_PC_20261227_VisualD/Windows/Wira.exe。保留 Windows 下所有目录和 ThirdPartyNotices.txt，共 49 个文件、2,032,034,706 字节。旧 LibraryA 保留。打包日志为 Saved/Logs/VisualDUAT.log。BuildCookRun 耗时 240.56 秒。Packages Cooked: 2675, Packages Incrementally Skipped: 0, Packages Skipped by Platform: 7, Total Packages: 2682。Success - 0 error(s), 73 warning(s)。
- VisualFullD 通过 Wira.Play.MainRoute 和 Tools/Finale/check_route.py。1280×720，499 张截图。从 START 经 Tutorial、Main、Lvl2、Lvl_FirstPerson 到同地图最终战，验证失败重试、胜利并返回 Main Menu。共 11 次解题记录，含教学和重玩，覆盖九种谜题。各正篇关卡仍为 3 个 Codex 和 1 次逮捕。覆盖扫描、证据、环境恢复与 Deployment Terminal。存档验证 5 次，使用独立目录，真实玩家旧存档的兼容性待测。
- 使用模拟键鼠输入，无 QA 传送跳关。保留游戏原有进出房间和转场。判定要求日志明确给出 Result={Success}。VisualFullD 避让记录为 WALK_DEVICE distance=391.5 radius=185.0 hp=100->100、WALK_DEVICE distance=235.5 radius=185.0 hp=80->80、WALK_DEVICE distance=231.8 radius=185.0 hp=60->60。
- VisualDuelCMain 与 VisualDuelCTwo 在 VisualC 做了 1920×1080 专项渲染测试。摩托冲刺受伤 40，第二次避开受伤 0。电场三次各扣 30，叠层 1、2、3。首次 VisualDuelCLvl2 使用错误的启动参数 /Game/Maps/Lvl2，返回 -1073741819，未进入地图。改为项目实际路径 /Game/FirstPerson/Lvl2 后 VisualDuelCTwo 全部通过。1080p 专项不能代替全程性能测试。
- 隔离战斗、专项及本轮通关日志共观察到 37/41 个新动画名和 8 个不同 Cascade 触发。未观察到 A_Vis_MatRempit_Walk, A_Vis_Visor_KickL, A_Vis_Visor_StunAim, A_Vis_Visor_Walk。程序化回退角色网格为 SK_Hero。对应 Tutorial 中 FIGHTER kind=4，WiraCampaign.cpp 为训练角色指定 Training，WiraPoseInstance.cpp 保留了该路径。没有训练角色逐帧近景验收。
- 运行日志的 HP、普攻、特殊攻击数值为 Mat Rempit 200/10/40，Cable Thief 200/10/30，Scavenger 250/10/50，Boss VIP 500/15/50。没有更改数值。
- 采样图集为 Saved/Visual/Stills/Index.md，共 45 项。Saved/Visual/Review.html 可并排查看录像和截图。需保留原目录。旧版使用存档截图和 Saved/Finale/LibraryPlayerReview.mp4、LibraryBossReview.mp4。未重录旧版。

## 版本记录与遗留问题

- Wira.Rules.MissionAndCombat 在 UnrealEditor-Cmd 的 NullRHI 环境执行。Saved/Logs/VisRules.log 明确给出 Result={Success}。这项测试只验证规则。
- VisualA、VisualB、VisualC 的 BuildCookRun 分别耗时 545.60、169.25、246.98 秒。各处理 2,682 个包，实际 Cook 2,675 个，平台跳过 7 个，0 errors、73 warnings。FText 保存警告来自 /Game/Maps/Main，未改写原地图。VisualFull 为较早的 VisualA，495 张图，路线通过。
- VisualB 首次跑完整路线时失败。VisualFullB.log 的第三关记录了装置 50、普攻两次各 10、第二个装置扣掉剩余 30 HP。原地射击的测试角色没有撤出范围。虽有 HUD 提醒，TowerDisrupt00000.png 中平视目标时无法看到脚下圆环。VisualFullB2 限制 36 fps 后旧路线通过，单次重跑不足以推断原因。
- VisualC 复用电场边界的十个短标记，按实际 Device 落点、半径和装置颜色显示。沿用原清除时间、伤害和判定。备份为 WiraPatchBackups/20261227_084542_DeviceRim。可选 -WiraDodgeDevice 只在测试生效。测试角色等待投掷物落地后按 S 后退，离开半径后核对 HP。记录为 WALK_DEVICE distance=229.3 radius=185.0 hp=100->100、WALK_DEVICE distance=229.0 radius=185.0 hp=90->90、WALK_DEVICE distance=299.6 radius=185.0 hp=70->70。三个撤离窗口均未受装置伤害。画面见 TowerDanger 和 TowerClear。
- VisualC 截图里 Scanner 仍提到 orange circle。随后仅改 Source/Wira/Interaction/WiraDetectiveComponent.cpp 的一行提示为 Short-lived trail. Move outside the marked ring. 未改扫描逻辑。备份 WiraPatchBackups/20261227_090551_DeviceCopy。WiraEditor 编译记录为 Saved/Logs/LibraryBuildVisual5.log。VisualFullD 的 CaseSuspect300000.png 可见新提示。1280×720 下 HOSTILE 与 3.7 m 有局部重叠，记录为待修，不改变原 HUD 布局。
- VisualFullB 的 WalkCuffs00000.png 已显示 Arrested 和 Arrest Suspect 1/1，同帧仍有 [E] Arrest suspect。下一张 CaseNormal1_100000.png 保持 1/1 且提示已消失。相邻截图未必是连续帧，持续时间未知。未改动 HUD 或逮捕判定。手动复核时在 Main 开启 Detective Scanner，靠近倒地的 Mat Rempit，按 E 一次后保持视角不动，观察 Scanner、交互提示和任务栏更新顺序。
- Blender 额外抽查 23 组已保留动作，连同新增动作共 64 组，按动作取 6 个时刻，每个时刻有正面、侧面和斜角。图集为 Saved/Visual/ 下的 VisorCheck.jpg、MatRempitCheck.jpg、CableCheck.jpg、RoverCheck.jpg 和 VIPCheck.jpg。可观察原版跪地、受击、倒下和上铐的姿势变化。抽样不能确定每一帧的手指与接触面。

## 文件与复测补充

- 对照 WiraPatchBackups/20261227_005054_Visual，本轮 Source 差异共 10 个文件，含 WiraDetectiveComponent.cpp。Config 仅 DefaultGame.ini 改动。实际导出以 Export_Manifest.json 为准。原有地图与 Combat 包按哈希复核。
- 本地 VisualD 的 73 条原始 Cook 警告均为 Main 地图的 LogText，未发现材质编译错误。VisualC 与 VisualD 的战斗规则一致，后者只更新 Scanner 文本。VisualC 画面对照、装置边界与 VisualD 新版扫描提示和通关画面在图集中分别注明出处。Chrome 离线检查了 10 个页签的媒体加载和录像半速设置。

- Tools/Visual/ 下的新增工具包括 angles.py、audit.py、bake.py、catalog.py、check_pose.py、compare.ps1、fingers.py、import_visor.py、materials.py、migrate.py、perform.py、preview_fx.py、sheets.ps1、source_motion.ps1、stills.ps1、survey.py、topology.py、verify.py、visor.py。
- 在项目根目录运行 `python -B Tools/Finale/check_route.py VisualFullD` 和 `python -B Tools/Visual/audit.py VisualFullC VisualDuelCMain VisualDuelCTwo VisPlayerHD VisBossHD VisAvoidB VisualFullD` 可复核存档日志。用 `python -B Tools/Visual/verify.py` 检查离线键值和备份。
