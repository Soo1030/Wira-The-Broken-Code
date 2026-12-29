# Wira 单人任务与部署终端验收

## 2026-12-28 · 共享 PC 与 OpenXR

PC 与 VR 延用同一任务条件与终端。普通关每关 1 次逮捕、3 个不同 Codex。终局在 Lvl_FirstPerson 内进行，继续探索不触发战斗。PC 使用 Saved/Wira_PC_SharedArchitecture/Windows/Wira.exe，Windows OpenXR 使用 Saved/Wira_VR_PC/Launch_Wira_VR.cmd。后者需连接头显。独立 Quest 安装条件见 [部署指南](WIRA_VR_PERFORMANCE_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

当前交付为 Saved/Wira_PC_FinalCombatPolish_02/Windows/Wira.exe。保留整个 Windows 文件夹。UE 5.7.4 的 WiraEditor 和 Win64 Development 包构建通过。第二版 FeelGlowB 通过严格全程检查，覆盖九类谜题、四次逮捕、十份不同拾取、终局失败重试、一次胜利和返回主菜单。VisualD 与第一候选包均保留。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

第三关 3/3 与 1/1 后，玩家仍需到终端按 E。FINAL ENCOUNTER 在同世界部署，失败重试保留案件。胜利后 MAIN MENU 或 QUIT。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

三关分别要求 3 枚 Codex 和 1 次逮捕。Level 3 有手动终端，可继续探索、再次结算或回菜单。没有可进入的下一关。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

本轮不变更关卡次序和手动 Deployment。新敌人只用于未来地图，未把 Lvl2 接到不存在的地图。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

新版已测包 Saved/Wira_PC_20261221_Menu/Windows。Start_Wira_PC.bat 使用 -nohmd，Start_Wira_VR.bat 使用 -vr -WiraVR。保留完整 Windows 文件夹。MenuUAT 0 errors、73 warnings，MenuFullRoute PC 完整主线通过。VR 菜单模拟射线通过，实体设备未验。

## 2026-12-21 · 全息谜题与第一人称交互

当前已测 Win64 Development 位于 Saved/Wira_PC_20261221_Holo/Windows/Wira.exe。分发时保留整个 Windows 文件夹。HoloUAT.log 记录 ExitCode 0 和 73 条 Cook 警告。Holo1080.log 从 START 经 RETRY、NEXT LEVEL 到 MAIN MENU 通过。Development 仍可能显示光照红字，未测试 Shipping。

## 2026-12-17 · 现场调查、维修入口与物理恢复

部署条件不变。正式关卡的三个 Codex 仍各自需要完成一间房，现在入室前需用 R 核实对应故障。终端 E、Continue Exploring、重新打开终端、Main 进入 Lvl2、最后返回主菜单及隔离存档通过实跑。终端仍享有远距离指引例外。

## 2026-12-17 · 控制室与现场设备

两条成功路线均保留每个城区一次逮捕与三件回收。Chamber1080 的 Main 先收齐再逮捕，WIRA_UNLOCK 在两项满足后出现。Continue Exploring 后重新操作部署终端可继续。Lvl2 结算后返回主菜单。包位置和步骤见 WIRA_CHAMBER_QA.md。

## 2026-12-16 晚间　Cyber Detective Mode 2.0

本轮保留 Main 和 Lvl2 每关 1 次逮捕及 3 个唯一 Codex。分析和核验只提供案情或引导。WiraProgressSubsystem 在已有结算点额外归档本关记录。打开任务菜单、切换地图或进入独立谜题房时停止调查视效。Detective720B 通过了两关的 Continue Exploring 与再次交接、Main 的 Next Level 和 Lvl2 的 Main Menu。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

本轮新包 `Saved/Wira_PC_20261216_Street/Windows/Wira.exe`，Win64 Development，保留整个 Windows 文件夹。旧包没有本轮出生与输入修正。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

## 2026-12-15　调查、环境和 Mat Rempit

旧版单人目标、手动确认交接和可继续探索已在新包保留。三题首次完成现在各恢复一套设备。训练两台为必做，城区与工业区调查位可跳过。TrainingReady 包含两台训练设备。CanDeploy 只检查目标地图可用性，解锁由任务状态及交接入口共同决定。

范围、实测数据和复查步骤见 [WIRA_CITY_QA.md](WIRA_CITY_QA.md)。以下是较早版本记录。

---

2026-12-15 · UE 5.7.4 · Win64 Development

## 玩法与关卡

| 地图 | 活动人数 | 本轮生成的身份 | 配置位置 cm | 实测生成位置 cm | 旧 PIE 不再生成的实例 |
|---|---|---|---|---|---|
| TutorialMap | 1 → 1 | Training Enemy，沿用 Scavenger 教学类型 | 160,230,168 | 160,230,157.22 | 无 |
| Main | 3 → 1 | Mat Rempit | 110,40,125 | 110,40,115.15 | WiraEnemyCharacter_0 和 _2 |
| Lvl2 | 3 → 1 | Cable Thief | -45,3200,102 | -45,3200,90.15 | WiraEnemyCharacter_0 和 _1 |

Deploy1080 日志中点击 START 后的实际 Actor 名字依次为 WiraEnemyCharacter_2147481861、WiraEnemyCharacter_2147481537 和 WiraEnemyCharacter_2147480837。Lvl2 的交互 Actor 为 WiraExitTerminal_2147480844。

旧 PIE 名字是上一版采样序号。保留的是原 Main 的 _1 和 Lvl2 的 _2 对应的身份、出生点及 Y 轴 ±165 cm 巡逻点。三个地图的敌人均为 AWiraEnemyCharacter 延迟生成，运行时名字会变化。原组中另两位从生成逻辑中排除，没有隐藏碰撞或重生任务。既有 AI、动画、伤害和逮捕流程未改。两处 2 m 半径内旧 NavMesh 连通样本分别有 13 和 12 个，实走复核能接近并逮捕。第二关避开开场入口与第二件奖励附近的出生点，保留 Crane 约 3 m 外的 Cable Thief。巡逻、视线和玩家引导可能相互影响，仍需真人体验。

| 地图 | 场景与交互对象 | 交互参考点 cm | 解锁及目的地 |
|---|---|---|---|
| /Game/Maps/TutorialMap | /Script/Wira.WiraLevelPortal，保留 /Game/Maps/Level1_Current_Street/StaticMeshes/ 下九件模型，包括 L1_0227_Object_12_002_Mesh | Trigger 中心 (-1430,805,208)，半长 (175,375,170)，模型原点约 (-2209,897,918) | 走动、转向、冲刺、跳跃、教学操作、一次逮捕、Training_01 后进入蓝门，前往 /Game/Maps/Main |
| /Game/Maps/Main | StaticMeshActor_583，/Game/MyAssets/wallshutter/StaticMeshes/Cube_004，/Game/Maps/BP_WiraExitScreen 的 BP_WiraExitScreen_C_3 | 屏幕 (55,-1880,220)，机身交互点 (54.985,-1816.485,226.264) | 1 次逮捕、Code Lock、Circuit、Records 对应 3 件 Data Fragment，沿坡道走至控制台，E 后 NEXT LEVEL 进入 /Game/FirstPerson/Lvl2 |
| /Game/FirstPerson/Lvl2 | StaticMeshActor_UAID_644ED7180891231C03_1257898589，/Game/assets/endingTerminalSlums/StaticMeshes/Cube_004，运行时 AWiraExitTerminal | (-1895.264,4414.264,171.806) | 1 次逮捕、Pressure、Timing、Crane 对应 3 件 Data Core，走过吊机旁通道后上坡按 E。暂未配置下一张地图，禁用 NEXT LEVEL，保留继续探索与主菜单 |

奖励仍需回城按 E 收集，按 ID 和种类去重。逮捕由原对象集合去重。通用任务条件继续检查生命、遭遇和教学。bRequireTerminal 是原可选破解机制，与这次移交独立。手动 H 的三档提示和自动提示原样保留。第三组 Firewall、Memory、Integrity 目前只有代码与规则验证。未来 Core Tower 的 Scavenger 和 Boss Arena 的 Boss VIP 等待队友交付，未添加占位图或软引用。

## 状态、输入与存档

- Playing 阶段可瞄准红色 LOCKED 控制台查缺项。复用 DefaultInput 中的 Interact、角色射线与遮挡检查。机身加运行时查询盒，默认交互范围 150 cm，可在 AWiraExitTerminal 配置。没有改原材质。
- 达标后进入 AwaitingDeployment，HUD 保留操作，五秒解锁通知，sfx_ui_navigate，READY 绿灯及目标方向。距离为相机至机身参考点的直线米数，蓝门使用平面距离。没有路径长度承诺。30 秒不到场提醒一次，终端访问、死亡或换图后不继续提醒。使用文字反馈，未发现可直接复用的剧情无线电对话系统。
- 有效 E 打开同一 UWiraGamePanel 的 Mission Complete 页面，CONTINUE EXPLORING 回到 AwaitingDeployment。确认后校验目标、目的地与重复请求。记录进度后进入 Transitioning，短淡出，再 OpenLevel。Tutorial 保留走入触发。
- 原 UWiraProgressSave 只持久化 CompletedMaps、UnlockedMaps 和转向偏好。Tutorial 在有效进门时、Main 在确认时、Lvl2 在首次主动打开结算时记录完成。Main 仅查看后取消不会解锁下一张地图。F5、RETRY 均重载原关，局内状态从头开始。没有中途 checkpoint 可恢复，不新增存档格式。QA 仅用独立临时槽验证，正常槽 WiraCleanProgress_01 保留。

## 文件范围

- Source/Wira/Game 下的 WiraCampaign.cpp、WiraGameMode.h/.cpp、WiraGameplayTypes.h、WiraMissionRules.h、WiraProgressSubsystem.cpp。
- Source/Wira 下的 Characters/WiraCharacter.cpp、Interaction/WiraLevelPortal.cpp、Interaction/WiraPuzzleStation.h/.cpp、UI/WiraCampaignPanel.cpp、UI/WiraPlayerController.cpp、Tests/WiraRouteAutomation.cpp。另有 Tests/WiraCampaignCollections.cpp。
- 调整原生 UMG 的 HUD 和 Mission Complete 层。没有改 Blueprint 资产、地图、配置或其他 Content。未触碰未交付关卡。
- Wira_Context_Tools 中 assemble.py、bundle.py、finish.py、visuals.ps1、Level2.md 与 Notes 中相关说明。更新现有 Docs/WIRA_*.md、新增本验收记录，重建 Wira_Project_Context 文件夹及 ZIP。
- 备份位于 WiraPatchBackups/Deployment_20261215_123240。旧的 Road 演示包仍保留。

## 编译和复核

| 分类 | 结果 |
|---|---|
| 静态 | 核对现有三图、实际终端模型、任务、输入、反馈、存档和转场。与上次 Editor 调查相比，三张地图及外部包的合并哈希均未变化 |
| 独立逻辑 | 九个独立 C++ 测试程序成功，含单嫌疑人配额、任意目标顺序、未完成遭遇阻塞、九谜题规则、提示和返回。部分测试源来自 06 和 07 归档，编译时使用当前 Source/Wira 的头文件 |
| UE 游戏编译 | UE 5.7.4 Wira Win64 Development、UHT、链接成功。Saved/Logs/DeployGameBuild.log |
| Windows 包 | Saved/Logs/DeployUAT15.log 的 Stage、Pak、Archive 成功。使用已 Cook 的相同地图和资产。包内游戏二进制与最新编译 SHA-256 均为 43E4F369C2384003AA258C254DCACBF011E86F250B09444E4C7B852493D0CCC1 |
| Editor 复核 2026-12-15 17:45 | 关闭 Editor 后按 Tools/Build.ps1 编译 WiraEditor 成功。DeployBP15 的 13 项 Blueprint 通过，0 错误 0 警告。DeployRules15 通过。DeployFreshUAT 完整 Cook 成功，0 错误 73 条 LogText 警告。新包位于 Saved/Wira_PC_20261215_DeploymentFresh/Windows。以下为更早的验证范围。 |
| 旧版收尾复测 | DeployFreshPIE 三图初始状态、早退请求拒绝和角色数通过，DeployFresh720 在完整重 Cook 的 720p 包中从 START 至 Lvl2 结算、菜单通过。|
| 初版 Editor 及 Cook | 当时 UnrealEditor.exe 28948 仍运行，Tools/Build.ps1 设有关闭检查。本轮未重新构建 WiraEditor、CompileAllBlueprints、重新 Cook 或 PIE。地图环境、NavMesh 图来自同日上次 UE 调查，当前角色位置、终端、任务和实际路线来自新包 |
| 1920×1080 | Saved/Logs/Deploy1080.log 全程成功。从 START 开始，P 暂停恢复，步行上木板、验证墙体，完成教学后进蓝门。两关分别校验唯一目标类型，先逮捕，再实走锁定终端按 E 查询缺项，离开时隐藏提示。各完成三个谜题，每间三次 H，所有奖励按 E 拾取。验证解锁时不弹窗、不暂停、持续移动、提示和距离、E 结算、取消恢复光标与输入状态、再次访问。Main 确认转场，Lvl2 禁用 NEXT LEVEL，返回 MAIN MENU。三次独立槽读回成功，无 Error 或 Fatal error |
| 1280×720 | Saved/Logs/DeployReverse.log 全程成功。Main 自然受伤至零，Mission Failed 点击 RETRY 后 HP 100、任务归零、房间奖励锁定、一个目标。两关均先使目标倒地，暂不逮捕，收齐三件后才执行逮捕。确认 0/3（逮捕数 0，收集数 3）时终端仍锁定。Main 解锁 30.003 秒后单次提醒。再次完成两个结算的取消和重进、进入 Lvl2、返回菜单及三次独立槽读回。无 Error 或 Fatal error |

输入测试经 Slate 鼠标与 PlayerController 键鼠输入，使用导航、已知位置与解法辅助，不设置玩家坐标。房间进出保留游戏原流程。测试专用参数为 -WiraRouteTest 和 -WiraSaveProbe，第二条路线另带 -WiraCodexFirst -WiraRetryTest。截图在 Saved/WalkQA 下对应运行名的 Saved/Screenshots/Windows。

初轮 DProbe1 加载 Main 时出现 BP_WiraExitScreen 的 Serial size mismatch。改用运行时成员及组件，保留原序列化布局。DProbe2 复现对准斜面下沿时无提示，补充只响应 Visibility 的面板命中区。DProbe3 从 Main 开始的专项测试与正式全程回归通过。旧 Nanite 半透明材质警告仍在，例如 SpotLight。未改动美术资产。

## 仍需人工复核

1. 直接演示时双击 Saved/Wira_PC_20261215_Deployment/Windows/Wira.exe，保留整个 Windows 文件夹。选择 START。测试低帧率下的 Timing、贴墙斜视、房间 Q 退出重入、角色音量、终端红绿提示在真实显示器的可读性。
2. 编辑器验收前先用 File > Save All 保存自己的工作并关闭 Unreal Editor。在 E:\Wira_Clean_Project 打开 PowerShell，执行 `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\Build.ps1 -EngineRoot D:\EpicGames\UE_5.7`。确认 BUILD SUCCEEDED，再双击 Wira.uproject。直接使用旧 Editor 会运行旧 DLL。
3. 进入 Content Drawer > Content > Maps > TutorialMap，双击后在 Play 下拉菜单选择 Selected Viewport，确认从 Default Player Start 开始。先尝试未达标进入蓝门，再完成教学。Main 和 Lvl2 分别核对红灯查缺、绿灯交互和离开后重进。测试带进度的 F5 重载，核对重新显示 0/1、0/3 且只有一个目标。
4. 仍需 Editor 版 Blueprint 编译、新 Cook 验证与跨进程普通存档检查。没有关内 checkpoint，无法测试恢复至某个谜题中途。未逐一测试瞬间重复点击、所有解谜排列、任意掉落点或 VR。等第三关实际资源交付后再接入关卡配置与 MapsToCook。
