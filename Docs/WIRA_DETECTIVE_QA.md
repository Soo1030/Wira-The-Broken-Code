# Cyber Detective Mode 2.0 ｜ 实施与验收

> 2026-12-28 · VR 用左手射线、X 和左 Trigger 调用原调查逻辑。未替换证据 ID。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

调查状态继续由 UWiraDetectiveComponent 控制。R 关闭后取代中央大瞄准圈，R 开启可检查 VIP 的护盾弱点。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

Tower.Entry、Tower.Core、Tower.Archive 分别授权独立 Pad。沿用 R 扫描、视线验证和短时追踪。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

Scanner 增加 Scavenger 足迹、干扰装置与 VIP 护盾弱点，相关能力只在 Engine 模板隔离验证。原有线索与验证要求保留。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

MenuFullRoute 的 check_infrastructure.py 确认所有调查节点、入口及对应拾取计数，调查系统保持原样。

## 2026-12-21 · 全息谜题与第一人称交互

Holo720 / Holo1080 已核对调查条件、站台、入室时 Scanner 关闭和解题后的恢复。训练 Uplink 可选，两个城市各三项需要核实。房内 LMB 只路由到有效的 Station 或 Clue。未修改城市 Scanner、调查数据和环境复原逻辑。

## 2026-12-17 · 现场调查、维修入口与物理恢复

本节取代旧的可选调查规则。Training.Patrol 保留 E。Training.Uplink 与六项城市证据连续注视约 0.85 秒后自动登记，各自只激活一个入口。卡片跟随真实扫描点，离焦淡出，遮挡或关闭后撤下。原始记录、两种顺序及动画序列见 WIRA_INFRA_QA.md。

## 2026-12-17 · 控制室与现场设备

现用 22.5 m 可选弱信号，近处保持 11.5 m 默认感知和约 0.85 秒持续注视。方向显示 10 m，离开同一目标有 0.75 m 余量。H 在城里临时指引 8 秒。Chamber720C 记录 18.3 m 时远程隐藏方向、斜板遮挡、47% 暂停进度和八台现场核实。证据设备与新截图见 WIRA_CHAMBER_QA.md。

2026-12-16 SGT · UE 5.7.4 · Wira.uproject · Windows PC

## 原有实现与本次范围

初始快照见 WiraPatchBackups/Detective_20261216_0952。AWiraCharacter::Scan 原来在 WiraScan 按下时调用 AWiraGameMode::ScanField。它已检查距离和可见性，但只处理当下的一个屏幕。所有记录都要求再按 E，玩家容易错过短暂反馈，难以区分发现线索、修好设备和实际拾取。旧关卡已有 8 个运行时生成的面板、真实灯组、独立房间、单嫌疑人和实体终端，继续沿用。没有替换角色、改写 Level Blueprint 或重新放置地图 Actor。

## 现在如何玩

1. 用 R 进入或退出调查。移动与观察按原控制执行。橙色代表线索，青色代表设备，红色代表可见嫌疑人，绿色代表已核验或已恢复。看相邻文字区分 VERIFIED 与 RESTORED。敌人仍会行动，模式不提供无敌或暂停。
2. 将准星稳定对准可见面板约 0.85 秒。移开会重置未完成的分析，P 暂停保留进度。Grid fault 与 Cable cut 自动核验。其余面板在近处用 E 读取、核对或重看。重看不重复增加计数。案件卡显示本关分析数、核验数和身份状态，右上保留任务、部署与电力信息。
3. 按方向与距离找到对应入口，在入口静止 1 秒。房内沿用 H 分级提示与 Q 提前返回，调查视效退出。完成谜题会恢复相关设备和灯组。返回后在入口旁用 E 取 Codex。分析本身不发 Codex。
4. TutorialMap 依次完成移动训练、Patrol log、Uplink、按 R 退出、原有训练逮捕与拾取，再前往蓝色 Portal。Main 与 Lvl2 的调查为可选引导。每关须逮捕 1 人、收集 3 个不同 Codex，再到 Deployment Terminal 按 E。Continue Exploring 允许继续探索和再次交接。Main 可进入 Lvl2，Lvl2 保持现有结束与返回菜单行为。

### 面板坐标与作用

坐标为 Actor 原点，单位 cm。来源为 WiraField.cpp 配置和 Detective720B.log 的 CITY_NODE 与 DETECTIVE_ANALYSED。

|地图|面板与 ID|X, Y, Z|用途|
|---|---|---|---|
|TutorialMap|Patrol log · Training.Patrol|1480, 355, 157|读取破损封印|
|TutorialMap|Uplink · Training.Uplink|940, 356, 157|核对警用网络封印|
|Main|Aid receipt · Aid.Receipt|140, 1580, 115|Code Lock · MARKET RECORD LOCK，核对救济账目|
|Main|Grid fault · Aid.Fault|-155, 1130, 115|Circuit · WAREHOUSE POWER，恢复街道照明|
|Main|Dispatch log · Aid.Dispatch|-120, 610, 115|Records · SHIPMENT RECORDS，关联 Mat Rempit|
|Lvl2|Air monitor · Haze.Air|-1040, 1690, 90|Pressure · COOLANT PRESSURE，恢复采样|
|Lvl2|Cable cut · Haze.Cable|-1305, 2600, 90|Timing · MACHINE SIGNALS，关联 Cable Thief|
|Lvl2|Cargo log · Haze.Cargo|155, 3860, 90|Crane · CORE CARGO ROUTE，追回货单|

## 文件与依赖

- Source/Wira/Characters/WiraCharacter.cpp 和 .h 沿用 Config/DefaultInput.ini 的 WiraScan。未改鼠标捕获、瞄准、输入模式或 PlayerController。
- Source/Wira/Interaction/WiraDetectiveComponent.cpp 和 .h 管理 Toggle、SetScanSource、聚焦、可见性、声音与临时视觉层。关停淡出后停 Tick。开启时按 ScanInterval 采样，间隔刷新入口和奖励弱引用。用 ECC_Visibility 检查目标，排除遮挡，普通装饰物未注册为调查对象。
- Source/Wira/Interaction/WiraFieldNode.cpp 和 .h 定义 FWiraCaseFile 和可复用面板。WiraPuzzleGateway.cpp 和 .h 提供当前入口状态。发现、核验、修复各自独立，可以先修复后阅读。关内重复 ID 会提示警告。
- Source/Wira/Game/WiraField.cpp、WiraCampaign.cpp、WiraGameMode.cpp 和 .h 维护面板注册、引导、UI 切换、设备恢复和任务。WiraProgressSubsystem.cpp 和 .h 在原有 WiraCleanProgress_01 结算时增加 ClosedCases，按地图和稳定 ID 合并记录。旧字段及槽名保留，缺少新字段时默认为空。无关内 checkpoint，新开或 Retry 从初始现场开始。未拿真实旧玩家存档做写入测试。
- Source/Wira/UI/WiraCampaignPanel.cpp、WiraGamePanel.h 和 WiraHUD.cpp 扩展现有 UMG 与 Canvas。使用已有 WiraMedia 和 sfx_ui_navigate、sfx_ui_hover、sfx_ui_click。可调 CueVolume、ScanSound。听感仍需耳机确认。
- Config/DefaultEngine.ini 启用 r.CustomDepth=3。Tools/create_detective_outline.py 通过 Unreal Python 创建 Content/Wira/Campaign/M_WiraInvestigation.uasset。独立 PostProcessComponent 处理冷色渐变和可见边缘。默认从 Stencil 221 开始，跳过原本已使用 Custom Depth 的网格。可按 FilterStrength、FadeSeconds、bUseOutlines、FirstStencil 调整。无新增插件、Widget Blueprint 或地图包。
- Source/Wira/Tests/WiraRouteAutomation.cpp 扩展 Wira.Play.MainRoute。Wira_Context_Tools 生成轻量导出。Level 3 见 [配置与接线指南](LEVEL3_DETECTIVE_MODE_INTEGRATION.md)。VR 后续需接入手柄指向组件、映射 Toggle / Inspect、验证双眼阅读舒适度及性能。

## 初次失败及修复

- Saved/Logs/Detective720.log 首轮在暂停检查失败。输入触发暂停时同帧排队的组件仍可能执行 Stop，清空进度。TickComponent 先检查暂停后再判断任务状态。复测在 47% 保持通过。
- 720p 截图检查发现退出后仍提示 R 退出、屏幕在分析期间重复提示 R，且嫌疑人截图早于 UMG 更新。已精简提示，分析完成后等待界面更新，嫌疑人截图要求 UMG 已显示实际姓名。

## 构建与运行依据

|层次|实际检查|结果|
|---|---|---|
|静态检查|Wira.uproject、Config、现有源码与备份、Actor 和日志、UE 材质脚本|仅配置 TutorialMap、Main、Lvl2 进入 Cook。DefaultInput.ini 的 WiraScan 已绑定 R。调查材质位于原有 AlwaysCook 目录。|
|独立 C++|用本机 g++ -std=c++17 重新编译 Tests 的 3 个程序、06 Verification/Tests 的 5 个用例和 07 guide_tests，均包含当前 Source/Wira 头文件|9 个程序全部成功。含九种规则、H 提示阶梯、房间、收集和出口条件。未在 Level 3 实机运行。|
|Editor 编译|Tools/Build.ps1，WiraEditor Win64 Development|三次通过。见 DetectiveBuild、DetectiveBuild2、DetectiveBuild3。最终增量编译链接 26.61 秒。|
|独立 Editor -game|Detective720B，1280×720，RenderOffscreen，-nosound|MainRoute Success。覆盖三图，8 个面板、遮挡、移开、暂停、两次 Q 提前返回、六谜题各三次 H、奖励、交接与菜单。此轮在最终文字提炼前。|
|独立 PIE|DetectiveConfig，临时附加 QA.Optional|LENS_CONFIG_PASS。现有入口、关闭滤镜、计时、自动核验、暂停和零任务奖励通过，脚本保存在 Tools/test_detective_configuration.py。|
|Windows 编译打包|DetectiveUAT，Win64 Development|BUILD SUCCESSFUL，ExitCode 0，1784 个 Cook 包。0 error，73 个 LogText 警告。目录 Saved/Wira_PC_20261216_Detective/Windows，共 1,783,432,466 字节。|
|实际 Windows 包|Detective1080，1920×1080，RenderOffscreen，AudioMixer|MainRoute Success。START → TutorialMap → Main → Lvl2 → MAIN MENU。调查中受到伤害、Mission Failed、RETRY、重新分析、先取 Codex 再逮捕、部署提醒和重复交接。已检查截图中的身份文案。|

表中日志均在 Saved/Logs 下，后缀为 .log。两次主线都以输入事件驱动，菜单使用 Slate 点击，路径查询只提供行走方向。测试脚本未用 TeleportTo 跳过流程，保留游戏自己的房间进出机制。临时 QA 摄像机只用于定点比较，未改变玩家位置。两轮均记录 WALK_SUCCESS 和 Test Completed. Result={Success}。每轮三次 WIRA_SAVE verified，均用独立临时槽。主线日志未发现 Error、Ensure、Fatal。两轮均在结算时记录 Tutorial 1 件、Main 3 件、Lvl2 3 件 Codex 及每图 1 次逮捕。720p 两个正式关卡各核验 3 条，1080p 最终各只核验 1 条，仍可完成全部系统。

### 环境、截图与性能

- 两份主线日志各记录 Main、Lvl2 × Normal、Detective × 4 个阶段共 16 种组合。Main 镜头 (25,2310,330)，Lvl2 镜头 (-1150,820,490)。Main 按 Records、Code Lock、Circuit 顺序达到 0、2、3、5 盏。Lvl2 按 Crane、Timing、Pressure 达到 0%、33%、67%、100%，指定灯分别为 0、3、6、10 盏，另检查面板灯及 3 个工作灯。实际改变的是独立灯组和设备状态。先修复远处的 Crane 时，入口看到的 33% 变化较小。没有穷举全部排列。
- 原图在 Saved/Screenshots/WindowsEditor 与 Saved/WalkQA/Detective1080/Saved/Screenshots/Windows。轻量版见 Wira_Project_Context/Screenshots/Index.json。普通视图 WalkState2_0 至 WalkState2_3，调查视图 CasePower2_0 至 CasePower2_3。CaseNormal、CaseDetect、CaseAnalyse、CaseActive、CaseVerified、CaseLink、CaseSuspect 对应不同调查画面。
- 同机位各约 1.5 秒，平均帧耗时单位 ms，以普通 / 调查排列。720p Main 为 16.682 / 16.683，Lvl2 为 16.714 / 16.683。1080p Main 首次为 16.671 / 16.757，Retry 后为 16.668 / 16.672，Lvl2 为 16.787 / 16.657。采样集中在约 60 fps，无法据此判断 GPU 余量或 VR 性能。

### 已知限制与人工复核

- 打包时部分已存文本由 FString 生成，例如 Main 的三块线索牌。运行时记录已有 glTF 默认材质缺失 Nanite 用法、玻璃与贴花等半透明材质不兼容 Nanite，以及换图时 CrowdManager 暂时找不到 RecastNavMesh。可能发生局部材质回退。未批量重存地图或更改共享素材。
- 启动 Saved/Wira_PC_20261216_Detective/Windows/Wira.exe，保留完整 Windows 目录。点击 START，握持鼠标自由环视，测试 R、P、Resume、Alt+Tab 返回和 Q 退出房间后的横纵视角。确认无需按住鼠标键。
- 戴耳机分别试听开关、首次发现、进度、核验、环境恢复和结算，反复移开准星确认首遇音不重复轰炸。Windows 日志已初始化 48 kHz 双声道 AudioMixer，未做人工听感或音量平衡验收。
- 进入 Lvl2，尝试以 Pressure 开始，对照第一次灯光变化与沿途指示。检查低亮度显示器上货柜巷道和贴花。真实玩家识路、Selected Viewport、New Editor Window、头显测试、旧存档兼容实测和不同机器性能仍需独立复核。

### 2026-12-17 SGT 交付复核

- Saved/Logs/DetectivePowerRetry.log 记录了 1280×720 打包版 Lvl2 专测。用 -WiraStageProbe -WiraPowerRetry 直接启动已有工业区。完成三项修复后按 F5，灯组从 10/10 回到 0/10，三条记录、3 个收集和逮捕计数重置。重新用键鼠输入核验三条记录、提前 Q 返回、完成三谜题，灯组再次达到 10/10，结算归档为 3 条核验、3 条解决、3 个 Codex 和 1 次逮捕。Continue Exploring 后重新交接并返回 MAIN MENU。Result={Success}，WALK_SUCCESS stage probe to menu。这是单关检查。

- 首次采样 DetectiveObserve.log 曾在 Python 静态调用 NavigationSystemV1 时触发 UE 5.7.4 的 ClassDefaultObject Ensure。检查 NavigationSystem.h、PyWrapperObject.cpp 后，Wira_Context_Tools/observe.py 改用当前 PIE 世界的 NavigationSystem 实例进行反射查询。Export.ps1 也会拒绝包含 Ensure 或 Fatal 的新采集。复测 DetectiveObserveB.log 见 CTX_FINISH，三图均无该错误。Editor 清点 477 / 1030 / 561 个 Actor，PIE 筛出 14 / 38 / 31 个相关对象，1 m 网格投影点 3325 / 2852 / 3087。投影点数不等于可通行面积。
- 三地图数据和压缩截图保存在 Wira_Project_Context。使用 Wira_Context_Tools/Export.ps1 可重新采集和生成。请先完成对应版本的主线自动化。修改路线名称时显式指定 -Route 和 -OtherLogs。导出使用允许清单并移除配置中的敏感值。
