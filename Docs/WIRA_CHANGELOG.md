# Wira 变更日志

## 2026-12-28 · 共享 PC 与 OpenXR

扩展 WiraVRCharacter、Combat、Detective、Gateway、Campaign、Finale、HUD 和自动路线，新增 WiraXRTools、WiraXRDisplay、WiraXRUse、WiraPlacement、SK_XRLeft、SK_XRRight、两个 Skeleton、独立 Android 配置和 Tools/SharedXR。修改 DefaultInput.ini 及上下文导出器。完整文件范围与问题修正见 [迁移报告](WIRA_VR_MIGRATION_REPORT.md)。

WiraEditor 的 XRBuildS 和 Windows Development 的 XRUAT5 构建成功。XRPC5 为打包 PC 自动输入，XRVR7 为打包 VR 模拟输入。两条路线均从 START 完成教学、三个章节、Boss 失败重试、胜利及回主菜单。通过日志检查，未连接 HMD。Windows PCVR 实机、VR Preview、Quest 构建安装与设备性能均未验证。

## 2026-12-27 · PC 战斗手感与实测

本次在原项目调整战斗局部光、空间音效、命中反馈、受击方向、敌人特殊招式、长帧判断和 Scanner。保留现有地图、任务、谜题、按键、武器权限、逮捕、存档格式和战斗数值。 当前交付为 Saved/Wira_PC_FinalCombatPolish_02/Windows/Wira.exe。保留整个 Windows 文件夹。UE 5.7.4 的 WiraEditor 和 Win64 Development 包构建通过。第二版 FeelGlowB 通过严格全程检查，覆盖九类谜题、四次逮捕、十份不同拾取、终局失败重试、一次胜利和返回主菜单。VisualD 与第一候选包均保留。

修复长帧采样、空旷踢击位移、Scanner 标签与逮捕后提示残留，以及一次伤害跨两阶段时的重复进阶音。两个历史存档在内存中读取成功。仍有 Nanite 透明材质、地图初始化时的 RecastNavMesh 警告、训练专用动作缺失、敌人手指和部分远灯亮度待查。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

新增 SK_Visor、41 对动作与 Montage、7 个材质及 40 个特效包。修复手指 bind 旋转、肩部过中线、实体预警和 Scanner 文案。保留地图、任务、逮捕判定、HP、武器伤害与关卡进度。备份在 WiraPatchBackups/20261227_005054_Visual 等目录。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

接入 25 对新动画、4 组 Cascade 特效与 98 个依赖，修正 14 段动作的手臂翻转、投掷起点和 CombatLab 时序，补记 FinaleA 打包验收。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

在 Core Tower 终端增加 FINAL ENCOUNTER，保留继续探索。新增同地图战斗检查点、胜利存档、结局 UI、77 组 Sequence 与 Montage、Suzuki 和 Bullpup。R 关闭时收起瞄准弧与证据测距。修正第三阶段仍显示护盾及步枪播放电击音。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

新增队友的 World Partition 地图与 24 个 HUD 纹理，接入 Scavenger、三组调查和 Deployment Terminal。修复 HUD 读取受保护成员的编译错误、练习场关卡名称与 F5 重试变灰。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

增加实时 FK/IK、近战与步枪权限、Mat Rempit 冲刺、Cable Thief 过载、Scavenger 与 VIP 模板测试。保留菜单、谜题、Scanner、逮捕和现有关卡。详细文件范围、失败修正和测试见本轮验收记录。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

新增 L_MainMenu.umap、T_MenuCover.uasset 和 SourceArt/MainMenu/menu_cover.jpg。改动 WiraCampaignPanel、WiraGamePanel、WiraPlayerController、WiraVRCharacter、WiraGameMode、WiraCampaign、WiraRouteAutomation 及 DefaultEngine.ini、DefaultGame.ini。新增打包目录 PC 与 VR 启动入口。MenuBuildE、MenuUAT、MenuPCPack、MenuVRPack、MenuPCQuit、MenuVRQuit、MenuFullRoute 通过。已有游戏地图及外部包哈希一致。备份 WiraPatchBackups/Menu_20261221_123611。完整变更及限制见 WIRA_MENU_QA.md。

## 2026-12-21 · 全息谜题与第一人称交互

新增 WiraGlass.h、WiraHoloDisplay.h/.cpp、Tools/check_holo.py 与 WIRA_HOLO_QA.md。改动 WiraCharacter、WiraPuzzleStation、WiraPuzzleRoom、WiraGuidance、WiraAssistDisplay、WiraRoomHUD、WiraRouteAutomation、WiraMarketCode 和上下文导出程序。相机射线与原房间状态统一处理 LMB / E。保留战斗、三组谜题规则、奖励和队友 HUD，未修改地图或 Blueprint。HoloAllBuildD、HoloUAT、Holo720、Holo1080、HoloLabD / E 通过。完整文件清单、失败记录和人工步骤见 WIRA_HOLO_QA.md。

## 2026-12-17 · 现场调查、维修入口与物理恢复

备份 WiraPatchBackups/Infrastructure_20261217_101715。新增 13 个 Foundry Static Mesh，复用既有场景、材质和控制室。调整现场设备、R 自动核实、逐个开启的入口、训练练习、投影信息卡和回归自动化。修正教学无奖励分支和压力表遮挡。保留九题规则、队友主 HUD、单嫌疑人、结算与存档。完整路径和测试记录见 WIRA_INFRA_QA.md。

## 2026-12-17 · 控制室与现场设备

基于 Cyber Detective Mode 2.0 增加 8 台现场设备与离线、核实、恢复三种表现，复用 5 / 10 个场景灯及 3 个工业工作灯。新增右墙提示和控制室装配，随机三位密码来自单一会话状态，加入成功展示与 Q。调整 Air Monitor 并保留 Pressure 原入口。WiraEditor Win64 Development 编译与链接成功。RunUAT 完整 Cook、Pak、Archive 通过，0 错误，73 条 LogText 警告。独立 -game 720p 与重新 Cook 的 Windows Development 1080p 均从 START 走到 Lvl2 结算并返回主菜单。记录在 Saved/Logs/ChamberReleaseEditor.log、ChamberFinalUAT.log、Chamber720C.log、Chamber1080.log。

实际修改范围如下。文件均相对项目根目录，WiraPatchBackups/Chamber_20261217_031439/ 保存改前 Source、Config、Tests、Docs、Wira_Context_Tools 和旧资料包。

- Source/Wira/Characters/WiraCharacter.h、.cpp 只增加 H 的街道协作和整理 include。Game 下调整 WiraCampaign.cpp、WiraField.cpp、WiraGameMode.h、WiraGuidance.h、WiraProgressSubsystem.h、WiraPuzzleRules.h。
- Source/Wira/Interaction 下调整 WiraDetectiveComponent、WiraFieldNode、WiraPuzzleGateway、WiraPuzzleRoom、WiraPuzzleStation 的 .h 和 .cpp，新增 WiraFoundry.h。UI 下新增 WiraAssistDisplay.h/.cpp，更新 WiraCampaignPanel.cpp、WiraHUD.cpp 和 WiraRoomHUD.cpp。
- AI/WiraEnemyCharacter.cpp、Interaction/WiraLevelPortal.cpp、UI/WiraEnemyHealthBar.cpp、UI/WiraPlayerController.cpp 仅将本类头文件移到首行。未改敌人、逮捕、既有鼠标逻辑、主 HUD 布局、故事、通关门槛或终端交互。
- Source/Wira/Tests/WiraRouteAutomation.cpp，Tests/WiraMarketCode.cpp，Tools/fabricate_wira.py、import_foundry.py、create_wira_assist_material.py。新增 Content/Wira/Campaign/Foundry 下的 20 个 Static Mesh、2 个 Material。无地图、既有 Blueprint、原模型或配置变更。
- Wira_Context_Tools 的 Export.ps1、bundle.py、finish.py、survey.py、visuals.ps1 及 Notes 下 00、03、04、06、07，Wira_Project_Context 文件夹和 zip。Docs 下 WIRA_*.md 和 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md。

## 2026-12-17　交付复核

打包版 Lvl2 在 100% 电力时 F5 重开，通过完整的再次调查、恢复供电与终端交接。修订 Wira_Context_Tools 的 PIE 导航查询和验收证据筛选。更新 11 份 WIRA 记录及 Level 3 接入指南。可复测配置脚本见 Tools/test_detective_configuration.py。未再次修改游戏源代码或关卡。结果与已知限制见 [WIRA_DETECTIVE_QA.md](WIRA_DETECTIVE_QA.md)。

## 2026-12-16 晚间　Cyber Detective Mode 2.0

沿用 WiraScan 绑定，增加 UWiraDetectiveComponent、FWiraCaseFile、调查 HUD 和 M_WiraInvestigation。原有八个面板按案件配置，关联现有六个入口并复用动态照明。补充结算归档、自动化主线、可配置证据 PIE 检查、三图数据与截图导出。修复暂停清空进度、残留 R 提示和截图早于身份刷新问题。保留九个谜题规则、现有鼠标、AI、Mat Rempit、逮捕、Codex、终端和剧情。未修改 .umap、Blueprint 或现有模型。详细路径、修复原因与测试结果列于验收记录。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

修改 TutorialMap.umap、WiraCampaign.cpp、WiraCharacter.cpp/.h、WiraPlayerController.cpp/.h、WiraRouteAutomation.cpp、Tools/verify_tutorial_walk.py 和项目记录。世界几何、BP、Config、Main、Lvl2 和共享 Mesh 未改。原始快照 `WiraPatchBackups/Street_20261215_235010/`。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

## 2026-12-15　调查、环境和 Mat Rempit

先完成单人旧版验证，再接入现场调查、任务提示、谜题恢复事件、四档电力和 Mat Rempit。修改 Game、Interaction、AI、Characters、UI、Tests 及 DefaultInput.ini，导入 10 个独立角色资产。实际变动文件详见本次验收。三图和外部包哈希无变化。同步更新导出脚本与 GDD 补充案。

WiraEditor 与 Win64 Development 编译成功。13 个 Blueprint、UE 任务规则、九组独立规则、三图 PIE 启动、City1080 和 CityReverse 均通过。旧版和本版 Cook 均有 73 条文本警告。

范围、实测数据和复查步骤见 [WIRA_CITY_QA.md](WIRA_CITY_QA.md)。以下是较早版本记录。

---

## 2026-12-15　单人任务与 Deployment Terminal

从 3 人改为各 1 人，保留 3 个独立奖励及三间房。复用 AWiraExitTerminal、UWiraGamePanel、UWiraProgressSubsystem。新增 AwaitingDeployment 和 Transitioning、红绿状态、5 秒反馈、30 秒一次提醒、可取消的结算和独立 QA 存档读回。未改地图或 Blueprint 资产。备份 WiraPatchBackups/Deployment_20261215_123240。

详见 [WIRA_DEPLOYMENT.md](WIRA_DEPLOYMENT.md)。以下保留旧版本记录，冲突时以本节为准。

---

## 2026-12-15　保存 TutorialMap 并重新 Cook

- 确认 Editor 和构建进程退出，直接运行 Tools/Build.ps1。UE 5.7.4 的 WiraEditor Win64 Development 构建成功。
- 保存前备份到 `WiraPatchBackups/TutorialSave_20261215_102453`。通过 Tools/prepare_tutorial_walk.py 保存 `Content/Maps/TutorialMap.umap`，仅删除模板 Floor_0，调整原 PlayerStart_0 的位置与朝向。其余地图、外部 Actor、素材和 C++ 保持原样。
- 新增只读工具 `Tools/verify_tutorial_walk.py`，在独立 Editor 中重载三图，利用上次街道清单核对 Actor 名称差异。更新 Docs 下全部六份 WIRA 记录。
- RunUAT 全新 Cook、Stage、Pak、Archive 成功，位置为 `Saved/Wira_PC_20261215_Road/Windows`。旧包保留。详见 WIRA_TEST_CHECKLIST。

## 2026-12-15　步行流程与三件收集

- 备份 `WiraPatchBackups/Walk_20261215_015542`。保留三张地图、已有谜题、Room HUD、UI 与音频素材、个人存档和旧演示目录。
- `Source/Wira/Game/` 下的 WiraCampaign.cpp、WiraGameMode.h/.cpp、WiraMissionSetup.cpp 处理教程碰撞、出生点、门槛、终端和工业关三个独立房间。采用 Tools/Collections02/collection_presets.py 及 WiraMissionRules.h 中的类型和数量。
- `Source/Wira/Interaction/` 下的 WiraPuzzleGateway.cpp、WiraPuzzleStation.cpp 处理房间出入与结算提示。`Source/Wira/UI/` 下的 WiraCampaignPanel.cpp、WiraPlayerController.cpp 更新 HUD 和步行出口规则。
- 重写 `Source/Wira/Tests/WiraRouteAutomation.cpp` 的输入测试。增加 `Tests/WiraCampaignCollections.cpp`、`Tools/walk_survey.py`、`Tools/prepare_tutorial_walk.py`。更新 Docs 下六份 WIRA 记录。
- 本次实际编译、回归及剩余限制见 WIRA_TEST_CHECKLIST 和 WIRA_BUGS。

---
 
## 2026-12-14　PC 教学与两关任务

- Windows Development 编译和 Cook 通过。首包 PSO 运行时断言，新增 Config/Windows/WindowsEngine.ini 后重打包，PackagedFixed.log 的主线通过。交付目录 Saved/Wira_PC_20261214/Windows。

- 用户已关闭 Editor。仅用 Tools/Build.ps1 串行编译，保留 WaitMutex。没有终止进程或清除锁。
- 新增运行时的出生点、街道路面与建筑碰撞、蓝门触发器、导航范围、巡逻、任务和计数。复用原谜题及奖励。Lvl2 结束时禁用 NEXT LEVEL，返回菜单可重开教学。
- 加入 Mannequin、队友的第一人称道具、UI v2 和音频。新内容仅在 Content/Wira/Campaign。对照基线的 565 个地图及外部文件内容一致。Editor 中看到的旧关卡配置与 Play 时不同。
- QA 修正了 UMG 在贴图异步编译时的边距、HUD 事件更新、无声设备时脚步重复请求、Sound Class 父子绑定及教学按键测试。WiraCampaignPanel.cpp 的 C3861 已修复，Saved/Logs/WiraCampaignBuild1810.log 为成功重编记录。
- 代码、工具、资源、自动化和手工步骤详见 [WIRA_DEVELOPMENT_PROGRESS.md](WIRA_DEVELOPMENT_PROGRESS.md)。后续请按最新交接操作，下面的旧流程只记录当时实现。
 

## 2026-12-14　重启后构建、地图审计和关卡实测

### 成果和边界

- 主机检查未发现并行 UE 构建，已有 Build.bat.lock 可独占读取。保留文件及 -WaitMutex。直接调用 Tools/Build.ps1，首次为 up to date。代码修改后执行 UHT、22 项编译与链接，后续串行增量构建也通过。最终 9 项用时 25.29 秒。见 Saved/Logs/WiraEditorBuild_1526.log、WiraEditorBuild_1550.log。
- 只读加载三张地图。缺少任务的 TutorialMap 现在显示现有主菜单，提供 Start Level 1 和自由练习。原有 MissionSetup 优先。未改地图、旧资产、Config、存档和谜题解法。
- 三级提示保留具体建议。采用原调色板的曝光补偿方式，通过 UE Python 新建文字材质。已撤回临时补光，WiraPuzzleRoom.cpp 与备份哈希一致。
- 8 组独立 g++ 测试、Wira.Rules.MissionAndCombat、Wira.Play.MainRoute 通过。Main 实际三间房完成解题、回城、奖励去重和出口旅行。另六种仅临时测试 HUD、提示、Q 退出和奖励锁定。计时、Memory 和运行限制见 WIRA_TEST_CHECKLIST.md。
- 早期 NullRHI 测试等不到 UMG，改用 RenderOffscreen。Circuit 中心定位失败，增加踏板范围内地面检查后通过。首次 CompileAllBlueprints 命令截掉清单后缀，返回 1，修正为无后缀清单复跑，13 项全部通过。首次 1080p 被限制分辨率，使用 -ForceRes 后实测截图为 1920×1080。
- 未执行人工 PIE、Windows Cook 或打包版测试。Lvl2 仍生成模板 GameMode，没有 Wira 任务。没有第三关。下一步先确认保留地图内容的接入方案。人工步骤见 WIRA_NEXT_TASKS.md。

### 文件

- 修改 Source/Wira/Game/WiraGameMode.h 和 .cpp、WiraProgressSubsystem.cpp。仅开发自动化启用 -WiraRouteTest 时隔离游戏存档。
- 修改 Source/Wira/UI/WiraGamePanel.cpp、WiraPlayerController.cpp、WiraRoomHUD.cpp。
- 修改 Source/Wira/Interaction/WiraPuzzleVisuals.h、WiraPuzzleStation.cpp。新增 Content/Wira/Rooms06/M_WiraRoomText.uasset 和 Tools/create_room_text_material.py。已有材质时工具拒绝覆盖。
- 修改 Tools/audit_maps_read_only.py。新增 Source/Wira/Tests/WiraRouteAutomation.cpp。更新 Docs 下五份 WIRA_*.md。
- 备份在 WiraPatchBackups/BuildAudit_20261214_152042_659/。测试输出、诊断脚本、清单和截图在 Saved 下。

以下为较早会话的记录，构建锁问题已解除。

## 2026-12-14 — 项目审计与提示系统合并

### 完成

- 确认活动项目为 `E:\Wira_Clean_Project\Wira.uproject`，Engine association 为 UE 5.7，本机安装/日志为 5.7.4。
- 将 Editor 启动地图、游戏默认地图和打包地图列表改为磁盘上实际存在的 `Main`、`TutorialMap`、`Lvl2`。
- 修正 `AWiraMissionSetup::ConfigureCleanMission()` 的教程下一关路径。
- 修正 ProgressSubsystem 首次解锁的 Tutorial 路径，并阻止不存在的地图包出现在关卡菜单。
- 将 `Wira_Hints_07` 的思路合并到当前源码而非覆盖整个补丁：新增 `WiraGuidance.h`；扩展 `WiraRoomHUD`；添加 H；Station 给 HUD 提供规则状态和变更 Revision。
- 加入 15/35/60 秒提示层级、逐级 H 请求、暂停/转场/Memory 播放/解谜完成计时门控、相机方向与距离、Code Lock 线索导航及九种谜题的动态建议。
- 增加操作反馈、无效距离提示、已保存线索重复提示、正确/错误提交反馈、记忆播放结束事件；解谜成功回城延迟改为 1.8 秒。
- 使用独立规则测试发现并修复 Crane BFS 返回方向问题。
- 新增 `Tests/WiraGuidanceProgression.cpp`。
- 新增项目审计文档、`AGENTS.md`，并在 `START_HERE_ZH.md` 标注旧地图/步骤已过时。

### 修改文件

- `Config/DefaultEngine.ini`
- `Config/DefaultGame.ini`
- `Source/Wira/Game/WiraMissionSetup.cpp`
- `Source/Wira/Game/WiraProgressSubsystem.cpp`
- `Source/Wira/Game/WiraGuidance.h`（新增）
- `Source/Wira/Interaction/WiraPuzzleGateway.cpp/.h`
- `Source/Wira/Interaction/WiraPuzzleStation.cpp/.h`
- `Source/Wira/UI/WiraRoomHUD.cpp/.h`
- `Source/Wira/UI/WiraGamePanel.cpp`
- `Tools/audit_maps_read_only.py`（新增；Editor/headless 执行未验证）
- `START_HERE_ZH.md`
- `Tests/WiraGuidanceProgression.cpp`（新增）
- `AGENTS.md` 与 `Docs/WIRA_*.md`（新增）

### 备份

改动前文件位于 `WiraPatchBackups/Codex_AuditHints_20261214_124712/`。

### 验证

- `guide_tests.cpp` 与 `WiraGuidanceProgression.cpp`：Windows g++ C++17 独立编译并通过。
- Unreal Editor 构建：两次都收到全局 `Build.bat` 已运行提示；第一次等待约十分钟，第二次复试仍被锁后取消了自己的排队调用。未触及持锁进程，尚无 UHT/C++ 结果。
- PIE / 地图资产检查 / Windows 打包：未执行。

### 保留

- 保留全部 `.umap`、`.uasset`、Blueprint、地图生成历史和 patch payload；没有直接编辑二进制资产。
- 保留现有九种谜题规则与交互类，不重建谜题。
