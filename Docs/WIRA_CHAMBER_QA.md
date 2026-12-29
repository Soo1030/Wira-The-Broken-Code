# 环境、证据与控制室验收 · 2026-12-17

> 2026-12-28 · 右手射线操作原有控制板，X 请求提示，B 提前返回。保留证物和奖励条件。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

保留调查前置和控制室。最终战期间不可重新进入谜题，避免战斗暂停与部署状态冲突。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

第三关接入安检、数据核心和司法档案三处设备。谜题期间禁止开火和近战，保留 Q 提前返回及 H 提示。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

战斗沿用独立谜题房。进入时收回武器并中断敌人蓄力，退出后恢复操作。当前房间基线见下文。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

MenuFullRoute 重验教学练习与两个城市的六个谜题、三档提示和奖励回收，全部通过。房间系统未改动。

## 2026-12-21 · 全息谜题与第一人称交互

九题采用 UWiraHoloDisplay，三个记录板独立解密，H 右墙使用统一视觉。Holo720 和 Holo1080 覆盖城市全程，HoloLabD / E 覆盖临时测试房的 Firewall、Memory 和 Integrity。查看 WIRA_HOLO_QA.md 和资料包 Screenshots/Boards.md。旧按键说明以本次 LMB / E 为准。

## 2026-12-17 · 现场调查、维修入口与物理恢复

以下为上一轮房间报告。本轮沿用房间和提示墙，增加核实权限和无奖励教学练习。六个城市房间均在自动化路线中完成。以 WIRA_INFRA_QA.md 和 Screenshots/Repairs.md 的最新设备、坐标、截图及结果为准。

## 2026-12-17 · 控制室与现场设备

WiraEditor Win64 Development 编译与链接成功。RunUAT 完整 Cook、Pak、Archive 通过，0 错误，73 条 LogText 警告。独立 -game 720p 与重新 Cook 的 Windows Development 1080p 均从 START 走到 Lvl2 结算并返回主菜单。记录在 Saved/Logs/ChamberReleaseEditor.log、ChamberFinalUAT.log、Chamber720C.log、Chamber1080.log。

只读 PIE 复核见 ChamberObserve.log，CTX_PIE 记录的相关运行时对象为 14、38、31，CTX_NAV 样本记录为 3325、2852、3087，三图采集以 CTX_FINISH 结束。此步骤检查场景与数据，主线输入另由 -game 和 Windows 包验证。原始照片在 Saved，压缩副本的精确清单见 Screenshots/Index.json。

## 实际定位与已处理问题

- Chamber720C 的 KIT_DEVICE 逐一确认，三张图内的索引 0/1/2 分别对应 WiraFieldNode_0、WiraFieldNode_1、WiraFieldNode_2，教学只有前两台。八个查询均命中地面。TutorialMap 的地面 Z 约 67.1，Main 为 25，Lvl2 为 0。Windows 打包实例数字后缀不同，请从该次 KIT_DEVICE 日志按 EvidenceID 对照。真实路径 = /Game/Wira/Campaign/Foundry/ 加表中网格名。角色仍使用原输入和任务系统。
- Blender 的 FBX 导出在内部三角化阶段失败过，改为先用 bmesh 明确三角化后重新生成。FoundryImport.log 的 KIT_READY 为 20。另有 M_Fabricated 与 M_AssistGlass。共 22 个资产，约 0.95 MB，未导入贴图包或视频。
- 编辑器未退出时 Tools/Build.ps1 正确拒绝构建。早期自动拷贝的 ChamberBuild.log 是旧 UBT 输出，不作为本轮结果。独立目标 ChamberWinBuild 首次失败，修正 5 个头文件排列、C4800 的线索位判断和 C3535 的 TObjectPtr 类型推导。ChamberWinBuild2 成功。头文件排列调整没有更改敌人行为。
- Chamber720 为第一版包，Cook 虽然成功，实际 Tutorial 进入 Main 时出现 WiraPuzzleGateway_0 的 ObjectSerializationError / Bad export index。在此之前只重建了游戏目标，Cook 用的 Editor 模块仍为旧属性布局。原运行包不能用于提交。完整重建 WiraEditor 和重新 Cook 之后必须实际跨图。没有修改地图二进制来规避问题。
- Chamber720B 的站台正面、H 三档可操作，但第一轮墙面截图过暗。独立创建使用 SlateUI 的 Unlit 材质 M_AssistGlass 做曝光补偿。ChamberGlass.log 生成成功。较早的截图有时间抗锯齿残影，补充短扫屏，展示前先准备离屏画面。没有改全局曝光。解决开启调查后短暂重复的启用提示。
- Chamber720B 在工业区从 Timing 走向 Pressure 超时。导航拐点 (-1064,1691) 与原 Air Monitor (-1040,1690) 的实体占地冲突，轮胎 opon_003_Material_004_0 位于旁边。对照场景范围、导航和实际路线，把设备放在西侧罐体前 (-1435,1495)，不移入口，不关碰撞。Chamber720C 保持原导航拐点，实走通过。
- 独立 g++ C++17 共 10 个程序通过，见 ChamberRules.log。含历史规则用例、三档计时、解法检查、900 个密码、所有上一轮排除组合、2,700 种单数字提示、缺牌、错答和去重。仅作逻辑验证。
- 720p 的初次固定视角采样各约 1.5 秒，Main 关闭/开启调查的平均帧间隔为 17.076 / 16.609 ms，Lvl2 为 17.113 / 16.791 ms。启动、编译抖动及不同硬件不在此短样本内，无法据此认定性能提升。

## 本轮验证

720p · Chamber720C.log。UE 5.7.4 独立 -game，-nosound，Wira.Play.MainRoute 的 Test Completed 和 WALK_SUCCESS START 均通过。完成 Tutorial、Main、Lvl2、Continue Exploring、回到终端、Main Menu。鼠标轴无须按键，实走过路面、木板和墙边。在 18.3 m 有弱信号且隐藏距离，按 H 临时显示。木板挡住调查，离焦清零，P 将分析冻结在 47%。8 个 ID 核实。Main 和 Lvl2 均维持单嫌疑人及 3 个碎片，教学保留单件。三张图的 WIRA_SAVE verified 通过。

六间房均验证 H 三档。实测密码 431，P、H、Q 重进和首次提交错误的 000 后保持一致，收齐掩码 7 才解开。解题至可操作回城约 3.35–3.45 秒，含过渡。Main 顺序 Records、Code Lock、Circuit。Lvl2 顺序 Crane、Timing、Pressure，灯数 0→3→6→10，F5 后 0→3→6→10 再次通过。720p 成功后为提示墙增加 0.18 秒扫屏、离屏首帧和更长的比较相机等待时间。最终表现以此后的 Windows 实测为准。

1080p · Chamber1080.log，Win64 Development，独立用户目录，启用 AudioMixer，自动化按键与 Slate 点击。WiraEditor 实际编译记录是 ChamberReleaseEditor.log，游戏编译、Cook、Pak、Archive 是 ChamberFinalUAT.log。BuildCookRun 成功，Cook 1806 项、0 错误、73 条 LogText 警告。包含旧关卡里从 FString 初始化的静态文字，正式运行 BeginPlay 会刷新三张旧牌。先从 START 到 Main，失败后按 RETRY，密码从 372 改为 748，三张牌文本再次验证。000 被拒绝且保持原码，正式提交后成功。Main 先收集完三件再逮捕才解锁。Lvl2 先 Pressure，Q 跳过展示后约 2.36 秒回城并取得 L02_01。

该次 Windows 实例名为 WiraFieldNode_ 加以下数字。Tutorial 开始游戏后为 2147481894、2147481886。Main Retry 后为 2147481151、2147481142、2147481133。Lvl2 为 2147479573、2147479561、2147479551。顺序均按设备表。小样本固定机位平均帧间隔，Main 重试后为 16.676 / 16.891 ms，Lvl2 为 17.205 / 16.769 ms，分别关闭 / 开启调查。仅代表本机的短时自动测试，不能推断音效体验与 VR 性能。

Windows 成功记录为 Test Completed. Result={Success} 和 WALK_SUCCESS START。Main 和 Lvl2 分别仅核实第一个可选目标，仍完成三间房，按三件回收与一次逮捕解锁。工业区按 Pressure、Timing、Crane 顺序点亮 4、7、10 盏。解题、三档 H 和回城共验证六间。三图进度隔离读回，最终回到 MAIN MENU。正常成功约 3.37–3.46 秒含转场。截图复核包含待机、档位变动、场景修复与成功墙。早期全黑和切档残影未在复核的最终画面重现。

现有 Main/Lvl2 的透明装饰和 Interchange 默认材质仍有 Nanite 警告，部分对象可能退回默认材质。未批量重存队友资源。无第三关实图，后三种谜题仅做规则级验证。未进行真人盲测、真实鼠标捕获、多分辨率全屏、VR、主观听感、全部视角与长时间压力测试。

实际修改范围如下。文件均相对项目根目录，WiraPatchBackups/Chamber_20261217_031439/ 保存改前 Source、Config、Tests、Docs、Wira_Context_Tools 和旧资料包。

- Source/Wira/Characters/WiraCharacter.h、.cpp 只增加 H 的街道协作和整理 include。Game 下调整 WiraCampaign.cpp、WiraField.cpp、WiraGameMode.h、WiraGuidance.h、WiraProgressSubsystem.h、WiraPuzzleRules.h。
- Source/Wira/Interaction 下调整 WiraDetectiveComponent、WiraFieldNode、WiraPuzzleGateway、WiraPuzzleRoom、WiraPuzzleStation 的 .h 和 .cpp，新增 WiraFoundry.h。UI 下新增 WiraAssistDisplay.h/.cpp，更新 WiraCampaignPanel.cpp、WiraHUD.cpp 和 WiraRoomHUD.cpp。
- AI/WiraEnemyCharacter.cpp、Interaction/WiraLevelPortal.cpp、UI/WiraEnemyHealthBar.cpp、UI/WiraPlayerController.cpp 仅将本类头文件移到首行。未改敌人、逮捕、既有鼠标逻辑、主 HUD 布局、故事、通关门槛或终端交互。
- Source/Wira/Tests/WiraRouteAutomation.cpp，Tests/WiraMarketCode.cpp，Tools/fabricate_wira.py、import_foundry.py、create_wira_assist_material.py。新增 Content/Wira/Campaign/Foundry 下的 20 个 Static Mesh、2 个 Material。无地图、既有 Blueprint、原模型或配置变更。
- Wira_Context_Tools 的 Export.ps1、bundle.py、finish.py、survey.py、visuals.ps1 及 Notes 下 00、03、04、06、07，Wira_Project_Context 文件夹和 zip。Docs 下 WIRA_*.md 和 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md。

## 资产与实装位置

全部为本地 Blender 4.4 脚本 Tools/fabricate_wira.py 制作的原创网格，由 Tools/import_foundry.py 通过 UE 导入。前缀 /Game/Wira/Campaign/Foundry/，例如 /Game/Wira/Campaign/Foundry/SM_AidSupply。屏幕 M_AssistGlass 用 SlateUI 和 EyeAdaptation 补偿房间曝光。材质 M_Fabricated 使用顶点颜色和金属度，发光指示使用原有 M_WiraPalette。KIT_READY 记录在 Saved/Logs/FoundryImport.log，几何清单在 Saved/Foundry/kit.json。仅导入新件，不改地图字节。FBX 导入曾提示平滑组缺失，网格按硬边和倒角设计。

下表为 WiraField.cpp 的世界位置 XYZ，单位 cm，最后一列之前的名称为当前配置。AWiraFieldNode 由 SetupField 创建，实例后缀按启动环境分配，跨会话以 EvidenceID 为准。0、1、2 指 FieldNode 索引。原面板在旧配置下可继续使用。

| 图与索引 | EvidenceID | 主网格和可动件 | XYZ / Yaw | 交互和变化 |
|---|---|---|---|---|
| TutorialMap 0 | Training.Patrol | SM_PatrolReader | 1480,355,157 / -60 | E 录入破损封签，SEAL BROKEN → SEAL LOGGED |
| TutorialMap 1 | Training.Uplink | SM_PoliceUplink | 940,356,157 / -60 | E 比对，NO LINK → LINK VERIFIED |
| Main 0 | Aid.Receipt | SM_AidSupply、SM_AidShutter | 140,1580,115 / 115 | E 核实，Code Lock 后卷闸下降解锁，AID 组 |
| Main 1 | Aid.Fault | SM_GridFault、SM_FuseLink | -155,1130,115 / 50 | 自动核实，Circuit 后接点转回，STREET 组 |
| Main 2 | Aid.Dispatch | SM_DispatchDesk | -120,610,115 / 40 | E 核实，Records 恢复记录、状态条和 FILE 组，关联 Mat Rempit |
| Lvl2 0 | Haze.Air | SM_AirMonitor、SM_Impeller | -1435,1495,90 / 0 | E 核实，Pressure 后指针回正、风扇运行、PUMP 组 |
| Lvl2 1 | Haze.Cable | SM_CableJunction、SM_Bypass | -1305,2600,90 / 180 | 自动核实，Timing 后旁路合闸、GRID 组，关联 Cable Thief |
| Lvl2 2 | Haze.Cargo | SM_CargoControl | 155,3860,90 / -125 | E 核实，Crane 后恢复清单、指示条和 DOCK 组 |

红灯表示设备离线，青色提示可检查，琥珀色 VERIFIED 只记录调查，绿色 RESTORED 表示对应谜题已解。城市可先解题，调查不是新增强制门槛。两台教学设备在核实后各自完成。Main 原有 5 盏灯按 1/2/2 归组。Lvl2 原有 10 盏按 4/3/3 归组，另有 3 个工作灯。系统百分比按解题数取 0、33、67、100，点亮数量随顺序变化。

## 配置与规则清单

AWiraPuzzleRoom 首次进入时装配 SM_Bulkhead、SM_LoadRib、SM_ServiceTrunk、SM_DeckPlate、SM_ConsoleYoke、SM_AssistFrame，Pressure 和 Crane 配 SM_Manifold，其他用 SM_ArchiveRack。装饰关闭碰撞与导航影响。两个无阴影局部灯照明。设备正面有独立可见性目标和简单 Pawn 碰撞。控制室以原有 Shell、地板、交互台、入口和安全返回点为准。无需修改已有 Blueprint。

所有房间沿用瞄准后按 E。Q 提前离场保留本关解题进度，重进从待机开始。Retry 重建本关。手动 H 和无有效进展 15、35、60 秒共用 UWiraRoomHUD 的 GuideClock，对应目标、操作、当前状态。例题明确标 EXAMPLE，第三档读取 GuideState，额外 H 可复看。UWiraAssistDisplay 以游戏时间循环，墙面不接管鼠标。成功由原有 SubmitAnswer、RegisterSolution、Flow.ConsumeReward 分阶段去重。绿灯、墙面和状态条提示后，SuccessSeconds 默认 3 秒，回城淡出约 0.4 秒，Q 可跳过。回到入口旁再 E 领取。声音复用项目的 UI、锁扣和短提示，未新增录音。控制室和 Scanner 分别有 CueVolume。

| PuzzleKind 与地图 | 输入、成功与失败处理 | 动画与 H 的重点 | 结果 |
|---|---|---|---|
| 0 Code Lock · Main | 依次识别 STALL、STAFF、CRATES，收齐后递增三位，CONFIRM。缺牌或错码保留 | 搜牌、举例纠错、已读位和下一处差异 | AID LOCK RELEASED |
| 1 Circuit · Main | 每次顺时针转一格，IN 到 OUT 双向连通自动解锁。断路可继续 | 接口对齐与通电、下一格 | CIRCUIT RESTORED |
| 2 Records · Main | 两行互换，重选取消，四行从早到晚后 CONFIRM。错序可重调 | 按时刻换位、下一对行号 | RECORDS RECOVERED |
| 3 Pressure · Lvl2 | 三阀各 0–4，三表 60–70、50–60、45–55 同时满足再 CONFIRM。越界不变 | A+ 联动 A 与 C，实时表值和下一阀 | PRESSURE STABILIZED |
| 4 Timing · Lvl2 | READY 时锁通道。三条全锁自动成功，错过只重置该通道 | 真实 TimingWindowHalfWidth、移动标记、未锁通道 | SIGNAL SYNCHRONIZED |
| 5 Crane · Lvl2 | 4×4 方向键台，右下 LIFT 左上 DROP。受阻不移动，RESET 回左下 | 避障与货点、依当前格计算下一步 | CARGO ROUTE RESTORED |
| 6 Firewall · 未部署 | 一次翻转自身及正交邻格，全亮才完成，可反复调整 | 十字翻转与最少翻转集合 | FIREWALL ONLINE，待绑定网络设施 |
| 7 Memory · 未部署 | PLAY SIGNAL 播放五次，等 YOUR TURN 再输入。错序从头，可重播 | 例序列与已看过的下一位，播放期不提供解答 | SEQUENCE MATCHED，待绑定信号设施 |
| 8 Integrity · 未部署 | 六行开关选择，VERIFY 精确匹配有效集合。错选可改 | 签名、摘要、CLEAN 三项及选错的记录 | INTEGRITY VERIFIED，待绑定取证设施 |

运行时 Code Lock 在 Station.BeginPlay 抽取 100–999，GameInstance 的 UWiraProgressSubsystem.LastMarketCode 排除上一次值。Session 内从同一 State.Target 生成三块实体牌、面板、提示与验证。历史独立单测的默认样例不参与实际抽取。没有新增存档字段，关闭游戏后不保证跨进程去重。

## 复核方式

1. 用 Tools/Build.ps1 构建 Win64 Development 的 WiraEditor。修改过 UPROPERTY 布局后，确保新 Editor 模块已加载再做完整 Cook。成功归档不能代替实际跨图加载。
2. 从 START 进入 Tutorial，移动、冲刺和跳跃后按 R。先隔着斜板注视，再绕到设备前。核对弱信号、H 临时距离、近处轮廓和 0.85 秒分析。两台教学器材都要按 E。分别测试射线穿墙、移开视角、暂停再恢复。
3. Main 和 Lvl2 均需分别验证 3 组线索。关闭扫描观察离线器材，核实后仍离线，完成对应谜题后再查看。不要把 CITY_POWER 的 solved 数直接当作亮灯数。确认接近 Air Monitor 能绕到 Pressure 且切回城市场景不被挡住。
4. 进房转右，检查 WIRA CYBER ASSISTANCE SYSTEM 和 STANDBY，H 三次。留意教学数字上方的 EXAMPLE 与实际线索的区别。三张牌应依照 1 STALL、2 STAFF、3 CRATES 顺序读数，按 E 调到相同数字再按 CONFIRM。测试 P 暂停、Q 离开与再入、错误提交、过关后三秒或 Q、唯一奖励和返回后的鼠标操作。
5. 手工补测 Play > Selected Viewport、New Editor Window (PIE) 和全屏 Win64。分别从正常距离与贴近设备观察文字、音量和动画，看实鼠是否无须按住右键。成功阶段测试暂停、Retry、切出窗口、重回游戏和 Q。保留日志，勿将自动输入当作真人盲测。
6. 查看 Saved/Logs 下的 Chamber 系列日志。-WiraRouteTest 使用隔离进度，-WiraBayQA 添加拍摄与检查，-WiraOcclusionProbe 测试旧斜板，-WiraPowerRetry 在全部系统上线后重开 Lvl2。-WiraCodexFirst 将逮捕推后，-WiraRetryTest 验证失败和 Retry。以 WALK_SUCCESS START 和 Test Completed. Result={Success} 同时出现为通过依据。

## 证据索引

原始图片位于 Saved/Screenshots/WindowsEditor 或独立测试用户目录 Saved/WalkQA/<运行名>/Saved/Screenshots/Windows。查 Wira_Project_Context/Screenshots/Index.json 获取被选入包的图片、来源和分辨率。包含 HUD 的运行时截图没有用示意图替换。只采用成功运行窗口内的游戏图。

- BaySignal、BayBearing、CaseNormal、CaseAnalyse、CaseVerified 和 CaseOcclusion 记录调查过程。BayFault 与 BayFixed 是设备比较相机，名字依次是关卡号、节点序号。WalkState 和 CasePower 是固定机位，不代表玩家瞬移。
- BayPanel 是入口玩家视角。BayWide 是临时斜角相机全景。BayHint 和 BayMotion 是右墙实拍，两张间隔约 0.84 秒。BaySuccess 是操作台，BayRestored 为向右转身后的成功屏。0–5 是谜题枚举，Hint 的第二个数字 0 表示待机，1–3 对应 H 的三档。
- -game 和包内 Automation 通过 PlayerController 注入按键与鼠标轴、Slate 触发菜单，使用真实移动与交互。截图相机只暂借 ViewTarget，玩家不通过测试传送。进出独立房间沿用项目正常转场。
