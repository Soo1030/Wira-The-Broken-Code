# Wira 测试清单

## 2026-12-28 · 共享 PC 与 OpenXR

四套独立规则、WiraEditor Win64 Development、Wira.Rules.MissionAndCombat 与不保存的四图标记检查通过。单独执行 Win64 Development 打包与应用内测试。

WiraEditor 的 XRBuildS 和 Windows Development 的 XRUAT5 构建成功。XRPC5 为打包 PC 自动输入，XRVR7 为打包 VR 模拟输入。两条路线均从 START 完成教学、三个章节、Boss 失败重试、胜利及回主菜单。通过日志检查，未连接 HMD。Windows PCVR 实机、VR Preview、Quest 构建安装与设备性能均未验证。

仍需手动执行 [设备测试与回归清单](WIRA_VR_TEST_CHECKLIST.md)。独立规则、Editor、单目模拟和实体设备证据分开保存。

## 2026-12-27 · PC 战斗手感与实测

四项独立 C++ 规则测试、Tests/test_clean_tools.py、UE Wira.Rules.MissionAndCombat 均通过。CombatLab 分别验证玩家 24 条、低帧 22 条、高帧 22 条、闪避 11 条、Boss 22 条断言，包含重复覆盖。Windows 包另测两场 Duel 与完整路线。未人工实玩 PIE、测试实体耳机或 VR。

## 手动复测

1. 保留完整 Windows 目录，运行 Wira.exe。先以默认设置开始。首次加载后再走一遍街道，区分首次加载和持续卡顿。
2. 从 START 完成训练、调查、解谜、逮捕。Main 关闭 Scanner 观察 Mat Rempit 行车方向、车灯和刹车声，再用 A 或 D 躲避。按 R 复查距离框与 HOSTILE。逮捕后确认 E 提示消失。
3. 在 Lvl2 断电时面向 Cable Thief，观察蓄力并离开圆圈，检查普通放电、过载和通电后的差异。确认没有持续的摩托声。
4. 在 Tower 检查落地装置并退到 185 cm 外。完成三题、3/3 Codex 和一次逮捕后，从 Deployment Terminal 进入 FINAL ENCOUNTER。故意战败一次，选择 RETRY。
5. 获取 Bullpup，观察右臂和危险区。按 R 检查护盾，用 1 切换电击枪破盾，再用 2 切回步枪。确认 GAME COMPLETE 仅出现一次，MAIN MENU 可返回。用耳机在正面、侧面和背面核对远近声源。
6. Unreal Editor 的 Play 下拉菜单里另测 Selected Viewport、New Editor Window 和 Standalone Game。开发版 UnrealEditor-Cmd -game 不等于手动 PIE。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

通过 4 个独立 C++ 程序、WiraEditor Win64 Development、53 项 CombatLab、VisualFullD、VisualDuelCMain、VisualDuelCTwo。尚未人工实玩、监听音效或实测 VR。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

LibraryVerifyB 验证 25 对动画和 102 个特效包。LibraryLabB、LibraryBossLabB 分别通过 20、22 项检查。LibraryAvoid 通过 11 项。Win64 LibraryFull、LibraryDuelMain、LibraryDuelLvl2 及两次录制复测均为 Success。未完成项见报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

已覆盖独立规则、动画重新加载、武器 Socket、普通 CombatLab、最终战重试和胜利返回。补做人工 PIE、声音、极低帧率、头显及公开发行素材许可复核。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

独立 C++、WiraEditor、UE Rules、独立战斗场景和 Windows 自动路线已执行。真机鼠标、听感、逆序与全部边界尚需人工复核。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

复测 0 徒手、左右拳、F 前踢、1 电击、2 锁定、E 逮捕、R 扫描、谜题 LMB/E 和暂停。检查 Lvl2 接地与过载、斜面推退、近墙冲刺，以及新地图的 Boss 重试。自动化通过范围以本轮验收为准。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

- [x] MenuBuildE 和 MenuUAT 编译、Cook、打包。
- [x] MenuPCPack 鼠标 START、CONTROLS、BACK 和 MenuPCQuit 实际退出。
- [x] MenuVRPack 模拟世界射线 START、CONTROLS、BACK 和 MenuVRQuit 实际退出，START 后保持 VR Pawn。
- [x] MenuFullRoute 新启动图到 Lvl2 结算与返回，两个日志回归脚本通过。
- [ ] 实际头显、控制器扳机、双眼界面验收。

## 2026-12-21 · 全息谜题与第一人称交互

- [x] HoloRules、HoloAllBuildD、HoloUAT。
- [x] Holo720 / Holo1080 全程与两种顺序、重复键、错答、H / Q、拾取、死亡重试、结算和存档校验。
- [x] HoloLabD / E 后三题、超距与快速按键。
- [ ] 实际鼠标与焦点切换、声音、Timing 边缘、长帧和光照复核。具体方法及证据见 WIRA_HOLO_QA.md。

## 2026-12-17 · 现场调查、维修入口与物理恢复

本次执行项与原始证据见 WIRA_INFRA_QA.md。复验从 START 出发，覆盖遮挡、离焦、暂停、站在未激活平台、Q 后再入、乱序解题、随机码、重复提交、灯组、拾取与逮捕、RETRY、部署后回城和隔离保存。待真人复核桌面焦点、混音以及极端取景。

## 2026-12-17 · 控制室与现场设备

- [x] 10 个独立程序，包括 900 个 Code Lock 目标和 2700 个单数字提示。
- [x] UHT、WiraEditor、游戏目标、Cook、Stage、Pak、Archive，核对 ChamberReleaseEditor 与 ChamberFinalUAT。
- [x] 720p -game 全部 8 台核实、R、H、斜板遮挡、P、Q 重进、六房和工业区 F5 重新断电。
- [x] Win64 Development 1080p 失败重试、换码、另一解题顺序、Q 跳过成功、三图保存、继续探索与返回菜单。
- [ ] 用实鼠在 PIE、Standalone 和全屏包内检查焦点、响度、转场与成功期间暂停和 Retry，进行真人盲测。
- [ ] 第三关实图到位后验证后三间房。参考 WIRA_CHAMBER_QA.md。

## 2026-12-17 交付复核　Cyber Detective Mode 2.0

- [x] Tools/Build.ps1 通过，Win64 Development BuildCookRun 成功，Cook 有 73 个 LogText 警告。
- [x] 独立 C++ 九个测试程序通过。真实入口只覆盖现有两关六谜题。
- [x] Detective720B 覆盖教学移动、货车、遮挡、移开、暂停冻结、8 个节点、两个自动核验、Q 提前返回、H 三档、三关归档读回与两次交接重入。
- [x] Detective1080 覆盖打包版 1080p、Mission Failed、Retry、第一关提醒、两关各核验一个可选记录、先收齐三件后逮捕、重新交接和回主菜单。
- [x] 两种视野对比 Main 和 Lvl2 四阶段固定机位，核对 CITY_POWER 与 CITY_VIEW。
- [x] DetectivePowerRetry 在工业区恢复 100% 后按 F5，确认 0/10 灯、记录清空、准星可转动和面板可重新调查。
- [x] DetectiveConfig 临时配置可选证据通过。DetectiveObserveB 采集三图运行时对象和导航，无首次导出遇到的 Ensure。
- [ ] 真人感受、真实鼠标焦点切换、目标机音量、其他解题排列、不同显示器亮度，以及正式 Level 3 与 VR 设备另测。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

[x] 地面和边缘采样、PIE 模拟坠落、720p 未 Cook 主线、1080p Windows 包 RETRY 与先找 Codex 的主线、三图只读复查。

[ ] 真实鼠标跨窗口测试、BADsize 图标目视、非零任务计数下的跌落与边缘斜向冲刺。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

## 2026-12-15　调查、环境和 Mat Rempit

- [x] WiraEditor、Win64 Development 和完整 Cook / Stage / Pak / Archive。
- [x] CityBP15 的 13 个 Blueprint 编译均成功，CityRules15 的 Wira.Rules.MissionAndCombat 通过。
- [x] 九组独立 C++ 规则测试、三图 PIE 启动与提前转场保护。
- [x] City1080 全路线，P 暂停恢复、木板上车顶、建筑碰撞、训练两台、两关各首台选做调查、六题各 H 三次、奖励、逮捕、交接、继续探索及菜单。每题尝试重复登记应被拒绝。
- [x] Main 与工业区各四张相同镜头对比，HUD 数值、灯组数量、指示灯状态核对。
- [x] CityReverse HP 归零、RETRY、收集优先、30 秒提醒、100% 后 F5 断电及再次完成。两轮各三次独立存档写入与回读。
- [ ] 新玩家盲测、全街道死角、所有设备逐台人工交互、声音与性能验收、全部解题排列和灯组切换。

范围、实测数据和复查步骤见 [WIRA_CITY_QA.md](WIRA_CITY_QA.md)。以下是较早版本记录。

---

## 2026-12-15　单人任务与 Deployment Terminal

- [x] Wira Win64 Development、九组独立 C++ 测试、RunUAT Stage / Pak / Archive。
- [x] Deploy1080 从 START 经教学、Main、Lvl2、MAIN MENU。身份、数量、去重、锁定时 E、六间房每间三档 H、回城奖励、主动结算、取消再进入、下一关禁用。
- [x] DeployReverse 720p 实际 HP 归零、RETRY、两关先收齐三件再逮捕、Main 30 秒提醒。两条路线均完成三次独立存档写入和读回。
- [ ] 关闭 Editor 后重新构建 Editor、全量 Cook、PIE、真实音量、F5 和 Q 中断、跨进程普通存档。

详见 [WIRA_DEPLOYMENT.md](WIRA_DEPLOYMENT.md)。以下保留旧版本记录，冲突时以本节为准。

---

## 2026-12-15　保存地图后的验证

- [x] Tools/Build.ps1 直接构建 WiraEditor Win64 Development，UE 5.7.4，UHT 通过，24 项构建动作成功，链接 UnrealEditor-Wira.dll，总耗时 88.97 秒。
- [x] TutorialSave15.log 和 TutorialAudit15.log。独立进程重载，核对修改前 375 个名称与修改后 374 个名称，仅少 Floor_0。PlayerStart_0 为 (3970,1260,170)，Yaw 180°。三张地图读取成功。
- [x] RoadBP15.log。项目 AllowList 中实际编译了 13 个 Blueprint 相关资产，全部通过，0 错误、0 警告。RoadRules15.log 中 Wira.Rules.MissionAndCombat 通过。本轮未改 C++，独立测试沿用下方上一轮结果。
- [x] RoadUAT15.log。Wira Win64 Development 目标已是最新。重新 Cook、Stage、Pak 和 Archive 成功，0 错误、73 条 LogText 警告。输出 Saved/Wira_PC_20261215_Road/Windows。保留旧包。
- [x] Road1080.log。1920×1080 新 Windows 包最外层启动器从 START 到 Level 2 结算并点击 MAIN MENU，Wira.Play.MainRoute 为 Success。完成 7 次逮捕和 7 次拾取。两关各 3+3，六个房间各 3 档 H。角色由木板登顶再返回，所测建筑外墙有阻挡。Main 与 Lvl2 的最低采样 HP 分别为 68、64。保存 13 张截图至 Saved/WalkQA/Road1080/Saved/Screenshots/Windows。
- [x] RoadEditor720.log。UnrealEditor-Cmd -game 使用未 Cook 的地图和新 Editor 模块，1280×720 离屏键鼠路线通过。WALK_SUCCESS 包含两处步行出口、6 个谜题、7 次逮捕和 7 件收集。测试前后 WiraCleanProgress_01.sav 的 SHA-256 一致。
- [ ] 未操作真人 PIE，未验证全部建筑边角、真实音量、所有任务顺序或第三关。

## 2026-12-15　保存地图前的历史验收

- [x] 1920×1080 离屏。新包最外层启动器运行 Wira.Play.MainRoute，Saved/Logs/WalkHD.log 为 Success。与 720p 包内结果一致，两份日志均无 Error。两套截图分别在 Saved/WalkQA/WalkHD 和 WalkPackage 的 Saved/Screenshots/Windows 下，各 13 张。检查了出生画面、任务数、提示、出口和结算。1080p 结算显示逮捕 3/3、Codex 3/3。两次包内测试前后个人存档哈希一致。

- [x] 静态检查。核对 Wira.uproject、三张地图、Collection 规则和入口。Unreal Python 只读检查见 Saved/Logs/WalkMesh.log，包含 Floor_0、PlayerStart_0、Cube_004 和 BP_WiraExitScreen 的引用。Source 中未找到 TeleportTo 调用。
- [x] 独立逻辑。g++ C++17 运行 9 个测试程序，包含 Tests 下三组、Rooms06 的五组和 Hints07 的 guide_tests。三关的收集类型和数量、拒绝重复、逮捕和出口条件以及九种提示规则通过。未安装旧补丁。
- [x] Unreal 编译。Wira Win64 Development 编译与链接成功，保留 -WaitMutex。初次自动化中的 C3535 已修复。早期模拟点击触发 Slate 指针路径断言，改为按实际窗口命中路径派发。
- [ ] WiraEditor 和 PIE。Tools/Build.ps1 检测到 Editor 打开后中止，本次没有新的 Editor 编译、Blueprint 全量或 PIE 结果。Tools/prepare_tutorial_walk.py 只通过语法检查。
- [x] Windows 打包。RunUAT BuildCookRun 的 Stage、Pak、Archive 返回 0。原始资源未改，复用已有 Cook。归档中的游戏二进制与本次编译的 SHA-256 同为 `0283AF260BCBD9AE98581BA179DDCC7A5AE3B5E230F6C89F7BC3DF35C1E23A7C`。
- [x] 1280×720 离屏。Walk04.log 为编译目标运行。WalkPackage.log 为新包启动器运行。两者 Wira.Play.MainRoute 均成功，START、P 暂停和恢复、冲刺跳跃、木板往返、外墙持续前进阻挡、训练、两关各 3 次逮捕与 3 次拾取、两处步行出口、Level 2 结算、MAIN MENU。包内运行记录敌人造成血量下降，Main 最低 68，Lvl2 最低 56，六间房均出现 H 的三档提示。
- [ ] 人工复核声音、操作舒适度、每栋建筑、额外解题顺序、低帧率、死亡和重试。本次测试不会替代未执行的 PIE 或第三关游玩。

以下为历史验收记录。

---

## 当前版本验收　2026-12-14 晚

- [x] Windows Development 包经 720p 和最外层启动器 1080p 两轮离屏主线回归。PackagedFull.log 的三档提示为 15.00、35.00、60.02 秒，16 条路径可达，普通存档 SHA256 未变化。
- [x] WiraEditor 编译、13 个 Blueprint、8 组独立套件与 Wira.Rules.MissionAndCombat。资源属性和 Sound Class 验证见 VerifyCampaignMix.log。
- [x] PCFull.log 的 Wira.Play.MainRoute 通过。三图 16 个导航探测均 reachable=1。三间实际谜题及六种临时面板有分级提示，暂停排除计时。教程到 Lvl2 完成、失败、重试、返回菜单通过。
- [ ] 按 WIRA_DEVELOPMENT_PROGRESS 的现场演示步骤真人 PIE / Standalone Game 全程步行，不使用定位辅助。额外验证先逮捕后只拿一个奖励、手动返回、无障碍到达门户。
- [ ] 耳机听测、悬停点击、鼠标焦点、F5、全屏比例、帧率和专用动画。VR 仅保留兼容性。

---

## 历史审计快照（早于教学和两关改动，以下旧任务及操作已失效）

## 独立规则测试 — 已通过

- [x] Windows `g++ -std=c++17` 编译并运行 `Wira_Hints_07/Wira_Hints_07/guide_tests.cpp`。覆盖九组 puzzle guidance/规则状态；源文件有两条 `-Wmisleading-indentation` 警告。
- [x] Windows `g++ -std=c++17` 编译并运行 `Tests/WiraGuidanceProgression.cpp`。覆盖 hint 15/35/60 阶段、H 升级、进度重置、九种机制/额外提示和吊机路径。

## Unreal 编译与资产审计

- [x] 2026-12-14 从主机直接运行 Tools/Build.ps1，保留 Build.bat 和 -WaitMutex。UHT 通过，Win64 Development 完成 22 项并成功链接 DLL 与 LIB。详见 Saved/Logs/WiraEditorBuild_1526.log。
- [x] Unreal Python 加载三图并读回包路径，命令返回 0，详见 Saved/Logs/WiraMapAudit.log。三张图各有一个 PlayerStart，仅 Main 有任务和房间。
- [x] 独立 g++ 测试共 8 组通过，含项目 Tests 下 2 组、Rooms06 Verification 下 5 组和 Hints07 guide_tests。全部使用当前 Source/Wira 的头文件。

## 2026-12-14　Unreal Automation 已验证

- [x] EditorContext 的 Wira.Rules.MissionAndCombat 明确返回 Result={Success}，见 Saved/Logs/WiraEditorRules.log。
- [x] CompileAllBlueprints 读取无扩展名的 Saved/WiraAssetAllowList，项目 13 项，0 errors、0 warnings、0 failed loads。见 Saved/Logs/WiraProjectBlueprints.log。
- [x] 1280×720 离屏 Wira.Play.MainRoute 通过。检查 TutorialMap 菜单、Start Level 1 调用、Main 重载、初始 0/3 和出口锁定、三个真实入口、H 三级、Code Lock 的 Q 重进、用 E 解题、返回解锁和重复领取不重复计数，终端完成并进入 Lvl2。见 Saved/Logs/WiraPanels720.log。
- [x] 同一测试在第一次 Main 重载前临时切换 Records 控制台为后六种类型。验证目标、三级提示、具体建议、Q 退出、未解奖励保持锁定，Memory 的 E 播放期间隐藏提示，进入 YOUR TURN 后回到首级。重载后使用原地图数据。没有验证这六种在正式地图的完整解题与奖励。
- [x] WiraPanels1080.log 是计时轮，实际窗口被系统调整为 888×500。Code Lock 静置 12 秒，P 暂停约 4 秒再恢复，首、中、末级分别在有效游戏时间 15.00、35.02、60.02 秒出现。
- [x] 材质接入后重新运行 Wira.Play.MainRoute。Saved/Logs/WiraFinal720.log 和 WiraFinal1080.log 均为 Result={Success}，截图日志分别确认 1280×720 和 1920×1080。首次 1080p 的 Pressure 出现黑块，后续房间及 720p、1080p 重跑正常。对照 Saved/Screenshots/WindowsEditor/WiraHint300003.png、WiraHint300004.png、WiraHint300005.png。2D HUD 标题、目标、方向和底部提示可读。3D 小字需要靠近查看，准星可能遮住瞄准位置的文字。
- [x] 自动化使用 -WiraRouteTest，Saved/SaveGames/WiraCleanProgress_01.sav 在测试前后 SHA256 保持 0A39779A6F7C262FB9537BE24209B827313B6BE378FD61D002E518D5962BB7A0。
- [ ] 人工确认带真实鼠标移动、走路、三个标牌、领奖、终端和世界流送的整条路线。自动测试使用 TeleportTo 定位、PC 输入 H/Q/E/P 和程序瞄准。菜单与重试调用 Controller，标牌、奖励、终端直接调 Interact 接口。未验证逐点步行和全部射线交互。

### 本机复测

先在项目根目录执行第一条命令，等成功后再运行第二条。只开一个构建，保留 -WaitMutex。第二条命令仅适用于开发测试，-WiraRouteTest 隔离用户存档。可省略 -WiraTestClock 跳过一分钟静置，省略 -WiraTestPanels 只跑真实房间。检查日志的 Test Completed 和 Result={Success}，不能只看进程码。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\Build.ps1 -EngineRoot D:\EpicGames\UE_5.7
& 'D:\EpicGames\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' 'E:\Wira_Clean_Project\Wira.uproject' /Game/Maps/TutorialMap -game -WiraRouteTest -WiraTestPanels -WiraTestClock -ForceRes -windowed -ResX=1920 -ResY=1080 -NoScreenMessages '-ExecCmds=Automation RunTests Wira.Play.MainRoute' '-TestExit=Automation Test Queue Empty' -unattended -nop4 -nosplash -RenderOffscreen -NoVSync -NoHMD -NoLoadingScreen -nosound -NoLiveCoding -NoAnalytics -NoCompile -abslog=E:/Wira_Clean_Project/Saved/Logs/WiraRetest.log
```

## Unreal Editor / PIE 待验收

- [ ] 无 Blueprint 编译错误或 Missing Class。
- [ ] Editor Startup Map 打开 `Main`；Game Default Map 打开 `TutorialMap`。
- [ ] 检查三处 PlayerStart 的实际落地和可步行路径。Lvl2 仍使用 BP_FirstPersonGameMode。
- [ ] 每关 `WiraMissionSetup` 的目标数、关卡类型、NextLevel、ShowMainMenuAtStart 和 FinalMission 属性正确。
- [ ] 收集物 ID/数量唯一，敌人/遭遇计数匹配，逮捕后目标与门状态更新。
- [ ] Exit Terminal 被锁时给出清晰原因；完成后可转到存在且已 cook 的下一关。
- [ ] Retry/F5 返回当前地图起点；主菜单、Pause/Resume、Settings、Victory/Defeat 路径可用。
- [ ] 九谜题分别检查交互准星、反馈、通关奖励、回城、可重复进入与输入解锁。
- [ ] H 第一次显示 mechanic hint，重复按逐级升级；静置约 15/35/60 秒触发 tier；有实质进度后计时归零。
- [ ] Pause 时提示计时不增长；Memory 播放期间提示隐藏且计时暂停；Solved 后不再递增。
- [ ] Code Lock 指向真实 unread clue；Console 方向与水平距离随镜头旋转正确。
- [ ] 1280×720 与 1920×1080 无重叠，UI 可读。

## Windows 打包 — 未执行

- [ ] Development Windows cook 完成；Cook 日志无缺图、地图或 World Partition cell 错误。
- [ ] Main、TutorialMap、Lvl2 都在包内并能打开。
- [ ] 从打包版执行 Tutorial → Main → 关卡出口 → Victory/Menu，确认 Hints、Retry、奖励、输入解锁。
