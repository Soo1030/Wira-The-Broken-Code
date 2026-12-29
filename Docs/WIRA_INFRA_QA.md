# WIRA 现场调查、维修入口与悬浮界面验收

> 2026-12-28 · 可选 TargetPoint 关联证据、入口、返回、奖励和修复点。未调整默认布局。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

调查面板、入口和现有关卡几何未重建。已恢复的三套系统和逮捕记录在最终战重试时保留。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

Core Tower 三套系统分别有错误和恢复状态，设备文字、工作灯和任务计数联动。主线检查含重试和证据授权。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

在 Lvl2 完成 Cable 修复后，E 可接地打断 3 秒，冷却 18 秒。无需额外奖励或任务计数。实际面板位置交互待人工验证。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

MenuFullRoute 的 check_infrastructure.py 检查三张图并通过，既有设备和复原流程无变更。

## 2026-12-21 · 全息谜题与第一人称交互

Tools/check_infrastructure.py 对 Holo720.log 与 Holo1080.log 使用 --check-orders 通过，Main 顺序 012 / 201，Lvl2 顺序 453 / 345。新面板沿用现场设备、站台与恢复事件，未改灯组逻辑和城市布局。

任务日期 2026-12-17，UE 5.7.4 Win64 Development。备份目录 WiraPatchBackups/Infrastructure_20261217_101715，保留旧 Chamber 包。本轮未重存三张地图、Blueprint 或原有 Static Mesh。入口和证据在运行时接线，使用 GameMode、原有 Station 与原有房间逻辑。

## 位置与关联

单位为 cm。安装原点为 Actor 世界坐标，ScanPoint 为局部 +X 5 cm。姿态只列 Yaw，缩放均为 1。Gateway 是地面标记位置，回城点和掉落点另见资料包。Main 的入口来自原图，Lvl2 沿用 BuildIndustrialRooms，TutorialMap 增加没有奖励的可选 Circuit 练习，保留原训练条件。

| EvidenceID | 安装原点，Yaw | 实测结构 | Gateway | 维修与机构 |
|---|---|---|---|---|
| Training.Patrol | 1475,−23,191 / 90° | Wira_Facade_060 | 无 | E 检查警用封签，引出墙面另一端的收发器 |
| Training.Uplink | 1055,−23,191 / 90° | 同一立面和蓝色线束 | 1320,245,68 | 自动核实。可选 Uplink Practice，恢复通信 |
| Aid.Receipt | −347,1652,132 / 20° | cart、boxes_2，旁边是 pallet_2 | 350,2080,25 | Code Lock / AID，补给箱锁舌退出，库存开放 |
| Aid.Fault | −287,1325,162 / 0° | defaultMaterial2、LampPost6、LampPost5 | −470,1860,25 | Circuit / STREET，熔断器回位，两盏灯恢复 |
| Aid.Dispatch | −286,737,155 / 0° | defaultMaterial3 砖墙 | 880,830,25.175 | Records / FILE，摄像头抬起，调度档案指向 Mat Rempit |
| Haze.Air | −1475,1340,143 / 0° | Cylinder_028_Material_003_11 柜壁，顶部 Cylinder_025_Material_002_3 | −560,1320,0 | Pressure / PUMP，风机开始旋转，表针回到工作区 |
| Haze.Cable | −1912,2620,148 / 0° | 西侧 Cylinder_028_Material_003_12 和 _13，spotlight 基座 | −1510,2160,0 | Timing / GRID，接头合拢，恢复西侧三盏灯 |
| Haze.Cargo | −713,3302,136 / −90° | Cylinder_028_Material_003_9 货柜 | −300,3050,0 | Crane / DOCK，横闩退出，货单开放 |

- Tools/probe_mounts.py 使用 PIE 的 Visibility 射线。Saved/Logs/InfraMountsB.log 记录三图 212、1513 和 4099 个有效打点，原始数据 Saved/Mounts0.json 至 Mounts2.json。例子包括西柜 X 约 −1930，供气柜 X 约 −1500，货柜 Y 约 3323，砖墙 X 约 −310。柜体标签来自原资产，不能单凭 Cylinder 名称把它认成储罐。安装和线路依据静态表面定位，未把整排场景组件变成可移动附件。局部查询盒用于准星和设备碰撞，线束、锁舌、风机和灯环不产生移动障碍或 NavMesh 更新。
- Tools/fabricate_wira.py 在 Blender 4.4 后台用 bmesh、顶点色和显式三角化生成 FBX。Tools/import_foundry.py 经 Unreal AssetTools 只导入缺少的文件。/Game/Wira/Campaign/Foundry/ 下的新增 SM_ 后缀为 PoliceSeal、SealRadio、StockSeal、LampRelay、WatchBracket、WatchEye、SampleDuct、WestFeeder、LineCoupler、DockHasp、LatchBar、LinkHalo、GaugeBezel。复用 Impeller、FuseLink、M_Fabricated 和 /Game/Wira/Rooms06/M_WiraPalette。InfraImport.log 检查了 32 个网格，12 条 FBX smoothing group 警告。InfraBezelImport.log 新增表圈后核验 33 个网格，另有 1 条同类警告。保持全局雾不变。
- R 使用已有 Hybrid Scanner。0.85 秒聚焦、遮挡检测、远处 22.5 m 扇区、近处 11.5 m 感知和 10 m 导航分别处理。H 的临时方向、Deployment 例外和室内三档提示不变。AWiraHUD 投影目标，在准星旁显示括号、引线、文字逐步出现、进度和确认。移开焦点时短暂淡出，遮挡后下一次采样立即撤下记录，关闭 R 清除。原调查卡收窄，未重新布置队友的生命、任务、逮捕和收集面板。
- 核实记录只写一次。HasClearance 检查真实 Gateway、反向 Station、谜题枚举和相应记录。核实时展开约 0.95 秒的灯环。平台仍要求站稳 1 秒，在原地激活时先离开再踏入。Q 提前返回保留状态。RegisterSolution 和 ApplyBanks 在解题后驱动机构和灯组，3 秒成功展示后回城，奖励仍须 E 拾取。部署仍需该关全部收集和一名嫌疑人，逮捕时机保留原有自由度。


## 改动路径

- Source/Wira/Game 下 WiraCampaign.cpp、WiraField.cpp、WiraGameMode.cpp/.h 负责配置、训练练习、导航与核实。
- Source/Wira/Interaction 下 WiraFieldNode.cpp/.h、WiraDetectiveComponent.cpp/.h、WiraPuzzleGateway.cpp/.h 和 WiraPuzzleStation.cpp/.h 负责现场、扫描、权限与无奖励练习。
- Source/Wira/UI 下 WiraHUD.cpp、WiraCampaignPanel.cpp 只改调查相关显示。WiraRoomHUD.cpp 补充训练专用成功提示。Source/Wira/Characters/WiraCharacter.cpp 过滤核实后的 R 提示。Source/Wira/Tests/WiraRouteAutomation.cpp 增补负例、不同顺序和真实玩家观察位。
- Tools/probe_mounts.py、Tools/fabricate_wira.py，Wira_Context_Tools 的 survey.py、bundle.py、assemble.py、finish.py、visuals.ps1、Export.ps1、Notes，Docs 的进度记录和 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md。

## 手工复核

1. 保留整个 Windows 文件夹，打开其中 Wira.exe。START 后用 WASD、鼠标、Left Shift、Space 到达车旁。按 R，准星对准墙面 Patrol log，分析后靠近按 E。沿蓝线看向 Uplink，记录会自动核实。试着进入练习室，旋转线路接通 IN 与 OUT，或按 Q 离开。确认回城不发放新 Codex。
2. 在 Main 先走到未核实的入口位置停 2 秒，确认不出现文字、发光或传送。靠近物资推车，对准锁按 R，保持准星约 0.85 秒，看核实卡片和入口。移开准星和关闭 R 各试一次。检查屏幕右上任务、左下状态和准星。
3. 在 Lvl2 沿西侧货柜检查断口与灯杆，完成 Timing 后回看接头和灯光。Pressure 前后比较风机、表针。Crane 前后比较横闩。分别听核实、入口、修复和拾取反馈，确认不会盖住对白或提示。
4. 在 Play > Selected Viewport、New Editor Window (PIE) 和实际窗口全屏下检查鼠标捕获、P / Resume、Q、F5、Continue Exploring。自动化按键和鼠标轴覆盖程序路径，真人握鼠、操作系统焦点和听感仍需人测。

## 排错记录

- InfraEditor 首轮编译在 WiraFieldNode.cpp 遇到 C3535。GetStaticMesh 返回 TObjectPtr，改用显式指针类型后通过。
- Infra720B 和 C 的遮挡站位失效。读卡器已移至墙面，旧视线没有打中木板。修正测试起点后，实际射线先命中木板，断续注视和暂停仍有独立检查。
- Infra720D 在教学练习第一次按 Q 后崩溃，Callstack 指向 WiraRouteAutomation.cpp 的空 Reward 读取。已区分无奖励练习与正式房间，城市仍逐项要求有效锁定奖励。
- Infra720E 跑通教学练习和两城。回看发现风管遮住压力表上半圈刻度，补装 GaugeBezel。采集时在同一帧按 R 影响了部分修复后画面。已延迟 R，并调整配电箱和西侧全景的观察位。核对最终版请用新版运行批次的 CaseRepaired、CaseWide、CaseFeeder。
- 自动化回归检查器 Tools/check_infrastructure.py 只读取日志。首次按 AUTH_LOCKED 分段会漏掉比它更早的 CITY_POWER 初始事件，已改为从城市的 KIT_MOUNT 开始分段。

## 复核范围

| 层级 | 证据 | 结果 |
|---|---|---|
| 静态检查 | WiraField、WiraPuzzleGateway、WiraPuzzleStation、WiraDetectiveComponent 与现有房间、HUD、资产清单 | 同一个 EvidenceID 驱动调查记录与独立入口。旧入口、Station 直入和已完成房间有额外权限检查。原 Level 1 / 2 地图用已测位置运行时创建安装件。 |
| 独立逻辑 | Saved/Logs/InfraRules.log | 10 个程序通过。67,589 个基础谜题断言、7,971 个工业断言、21,405 个 Codex 断言、5,800 个房间断言、900 个市场随机码及 2,700 次提示纠错。九组题型的提示规则有检查。 |
| UE 编译 | Saved/Logs/InfraFinalEditor.log | Tools/Build.ps1，WiraEditor Win64 Development，UnrealBuildTool 成功，链接 UnrealEditor-Wira.dll 成功。 |
| Cook 与打包 | Saved/Logs/InfraUAT.log | BuildCookRun Win64 Development，Cook 1,819 个包，0 errors、73 warnings，BUILD SUCCESSFUL。Saved/Wira_PC_20261217_Infra/Windows 整个目录 48 文件、1,785,561,490 bytes，入口 Wira.exe。 |
| WindowsEditor -game 1280×720 | Saved/Logs/Infra720E.log | MainRoute 通过。表圈和取景调整前的对照，238 张截图。含木板遮挡、暂停、打断、隐藏入口站位、可选练习和 Q 三次提前返回。Main 按 Code Lock、Circuit、Records，灯数 0→1→3→5。Lvl2 按 Timing、Crane、Pressure，灯数 0→3→6→10。普通成功至回城 3.34–3.48 秒，含过渡。 |
| Windows 打包版 1920×1080 | Saved/Logs/Infra1080.log | MainRoute 通过。START 至主菜单，244 张原始 PNG。保留一名嫌疑人在场，完成三件收集后再逮捕。Main 第一次核实 Aid.Receipt 后故意战败，点 RETRY。入口重锁，三牌随机码本次 859→433。随后 Records、Code Lock、Circuit，灯数 0→2→3→5。Lvl2 按 Pressure、Timing、Crane，灯数 0→4→7→10。普通回城 3.35–3.43 秒，Pressure 主动跳过为 2.31 秒。 |
| WindowsEditor -game 1280×720 最终版 | Saved/Logs/Infra720Final.log | MainRoute 通过，201 帧。遮挡、暂停、打断、站在隐藏入口上核实、无奖励练习、三关自由视角、Q 提前返回 4 次。Lvl2 全部恢复并拾取后 F5 重开。两轮均经历 0→33→67→100%，全部灯组验证通过。重开时三道门重锁、机构回到故障姿态，再次逐一激活、修复和回收。计入练习和重开共 10 次成功、10 次回收，未发现局内重复计数，成功至回城 3.35–3.41 秒。 |
| Unreal Editor PIE 及地图采集 | Saved/Logs/InfraObserve.log | 三图 CTX_FINISH，进程退出 0。Tutorial、Main、Lvl2 分别记录 18、38、31 个筛选后的 Actor 和 3,325、2,852、3,087 个导航投影点。核对 8 个安装点及 7 组入口。此为场景与导航抽样，完整通关在上面的独立进程执行。 |

路线以 Wira.Play.MainRoute 驱动按键、视角、瞄准、交互和菜单，不跳过调查。测试使用既有进出房间和换图逻辑。比较相机仅用于截图。Tools/check_infrastructure.py 对三份日志和两种顺序的检查通过。三关保存结果通过 WiraSaveProbe 独立检查。核实仅展开相应设备的入口。入口展开时 Trigger 仍关闭，核实后至成功前仍检查机械故障状态。解题后检查受控部件的姿态、已完成入口禁用、奖励可取且重复提交无效。灯数由各组真实灯具数决定，UI 的百分比按三个修复系统算，两者不必成比例。日志中 20.5 m 处仅出现弱方向信号，常规导航隐藏。训练、逮捕、七件收集、Continue Exploring、Next Level、Deployment Terminal 和返回 MAIN MENU 已实际执行。

### 画面与复现

- 新版资料包下 Screenshots/Repairs.md 为普通模式前后对照，Screenshots/Sequences.md 为按设备排列的实拍序列，Screenshots/Index.json 记录来源、分辨率和会话。UE 有逐帧时间时优先使用，否则注明 PNG 写入时间。不同运行批次不能当成一段连续视频。
- 第一人称 CaseNormal、CaseDetect、CaseAnalyse、CaseActive、CaseReveal、CaseRevealB、CasePad、CaseVerified、CaseRepaired、CaseOnline、CaseWide 对应调查前、捕获信号、分析、核实瞬间、两帧展开、平台就绪、核实后、修复后、扫描修复结果、全景。Tutorial 的 Patrol 不关联谜题。Lvl2 的 CaseFeeder2_1 是损坏线路走向。BaySignal、BayBearing 为弱信号与短时导航，CaseOcclusion 为木板遮挡。BayFault、BayFixed、CasePower 和 BayWide 用临时比较相机。BayPanel、BayHint、BayMotion、BaySuccess 为房内视角。
- 复查原始截图用 Saved/WalkQA/Infra1080/Saved/Screenshots/Windows 和 Saved/Screenshots/WindowsEditor。重查日志可运行 UE 自带 python.exe -B Tools/check_infrastructure.py Saved/Logs/Infra720Final.log Saved/Logs/Infra1080.log Saved/Logs/Infra720E.log --check-orders。只读取现有结果，重新跑游戏仍需 UE 或完整 Windows 目录。
- 复用 WiraMedia 和已有音效。扫描含 sfx_ui_hover、sfx_ui_click，入口含 sfx_ui_navigate，恢复复用现场音效。Windows AudioMixer 已初始化，720p 使用 -nosound。未做真人音量评审。

### 验证边界

- 三个关卡通过自动化路线不代表走遍所有街角、碰撞面、离轴 UI 位置或所有解题排列。每城实跑两种解题顺序，核实路线按 D1、D2、D3 执行。Firewall、Memory、Integrity 本轮仅独立逻辑，未创建 Level 3 或执行该关玩家路线。不推断 VR、Shipping 或真人鼠标焦点表现。
- 机构由解题事件开始运动，部分动作发生在 3 秒成功展示期间。回城看见最终状态。电缆全景的武器遮住部分接头，请配合近景比较。已恢复卡片上的故障描述是调查记录，实时状态见 SYSTEM RESTORED 与现场屏幕。未识别出可单独控制的局部雾，未修改全局雾。
- Cook 含 LogText 警告。运行中仍有旧场景透明材质与 Nanite 不兼容提示，例如 dumpster_closed 的 graffiti 和 spotlight 的 05_-_Default。部分 InterchangeAssets 的 M_Default、M_ClearCoat 未启用 bUsedWithNanite，可能使用默认材质。换图期间有 CrowdManager 暂未找到 RecastNavMesh 的警告。未在完整路线发现致命错误或新增安装件缺失引用。非必需性能分析 DLL 与部分 Editor 平台图标缺失。项目全库的无效引用未做穷举验证。
