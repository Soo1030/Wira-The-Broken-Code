# Wira: The Broken Code — 项目状态

## 2026-12-28 · 共享 PC 与 OpenXR

本轮交付使用同一个 UE 5.7.4 工程。Windows PC 从 Saved/Wira_PC_SharedArchitecture/Windows/Wira.exe 启动。Windows PCVR 使用 Saved/Wira_VR_PC/Launch_Wira_VR.cmd。保留每个 Windows 目录中的运行文件。历史稳定包 Saved/Wira_PC_FinalCombatPolish_02 原样保留。

WiraEditor 的 XRBuildS 和 Windows Development 的 XRUAT5 构建成功。XRPC5 为打包 PC 自动输入，XRVR7 为打包 VR 模拟输入。两条路线均从 START 完成教学、三个章节、Boss 失败重试、胜利及回主菜单。通过日志检查，未连接 HMD。Windows PCVR 实机、VR Preview、Quest 构建安装与设备性能均未验证。

覆盖已实现的运动、转身配置、双手、武器、调查、逮捕、世界空间 HUD、菜单、解谜和终局。编辑位置由用户决定，未改动原地图。实机准备见 [Quest 与性能说明](WIRA_VR_PERFORMANCE_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

当前交付为 Saved/Wira_PC_FinalCombatPolish_02/Windows/Wira.exe。保留整个 Windows 文件夹。UE 5.7.4 的 WiraEditor 和 Win64 Development 包构建通过。第二版 FeelGlowB 通过严格全程检查，覆盖九类谜题、四次逮捕、十份不同拾取、终局失败重试、一次胜利和返回主菜单。VisualD 与第一候选包均保留。

本次在原项目调整战斗局部光、空间音效、命中反馈、受击方向、敌人特殊招式、长帧判断和 Scanner。保留现有地图、任务、谜题、按键、武器权限、逮捕、存档格式和战斗数值。

优先在 Windows 包手测远处灯光淡出、近战手指与车把、耳机方位和远近衰减。随后用 Unreal Insights 分离 Main 的 PSO、阴影和截图读回开销。PC 尚未稳定 60 FPS，未做头显实测。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

UE 5.7.4 通过 WiraEditor 编译和 Windows Development 打包。最终 Windows Development 包加 -WiraDodgeDevice 通过完整路线。当前归档为 VisualD。 当前实测为 Saved/Wira_PC_20261227_VisualD/Windows/Wira.exe。保留旧 LibraryA。新手套 52 骨，41 组动画与 Montage。人工观感和 VR 待复核。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

UE 5.7.4 下已接入 Paragon 动作与战斗特效。现有角色、九个谜题和同地图最终战保留。Windows 版本 Saved/Wira_PC_20261226_LibraryA/Windows/Wira.exe 已通过 LibraryFull 全程与两组 1080p 战斗专项。53 项离屏战斗检查通过。轻量导出见项目根目录 Wira_Project_Context.zip。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

已接入同地图最终战、失败重试、结局、瞄准和动画轨道。当前 PC 流程与限制以本次报告和测试日志为准。先前等待独立 Boss 地图的安排已经取消。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

当前 PC 主线为 TutorialMap → Main → Lvl2 → Lvl_FirstPerson。第三关 Core Tower、Scavenger 和 HUD v4.2 已集成，Win64 Development 已打包。下方旧的关卡限制保留作历史。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

PC 战斗已接入 Tutorial、Main、Lvl2。UE 5.7.4 Editor 编译、独立规则、战斗专项和 19 个动画重载通过。Win64 Development 包从 START 经过 Tutorial、Main 战败重试、两城六个谜题和 3 次逮捕，收集 7 件物品后通关并返回菜单。Scavenger 与 VIP 仅在临时模板验证。真实头显、主观听测与局部蒙皮待验。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

新增 /Game/Maps/L_MainMenu，导入 WiraVR 原始封面，PC 和 VR 共用 START、CONTROLS、BACK、QUIT。UE 5.7.4 编译、Win64 Development 打包和 1080p 两模式菜单验证通过。720p PC 包从新启动图经过 Tutorial、Main、Lvl2 通关并返回主菜单，三次存档验证通过。VR 使用模拟的世界空间射线，真实头显与扳机待验。见 WIRA_MENU_QA.md。

## 2026-12-21 · 全息谜题与第一人称交互

PC 当前版本为 UE 5.7.4。九题主屏、Market 三个线索屏、H 提示墙和 LMB / E 交互已接入。WiraEditor、10 个规则程序、720p -game、Win64 Development 打包和 1080p 包内主线通过。Tutorial 至 Lvl2 已实测，第三组仅引擎模板独立房间通过。三图 PIE 状态和导航采集完成。实拍和验收见 WIRA_HOLO_QA.md。Main 光照红字、长帧、材质与人工听测仍待处理。

## 2026-12-17 · 现场调查、维修入口与物理恢复

当前 PC 入口为 Saved/Wira_PC_20261217_Infra/Windows/Wira.exe，须保留同目录内容。TutorialMap、Main、Lvl2 已通过 Win64 Development 1080p 主线。六项现场调查均为必查，R 核实单独开启入口，解题才物理恢复。Tutorial 的 Circuit 练习可选。UE 5.7.4 编辑器构建成功，Cook 0 errors、73 warnings，独立规则程序 10 个通过。详见 WIRA_INFRA_QA.md。下方各版为历史记录。

## 2026-12-17 · 控制室与现场设备

项目仍为 UE 5.7.4，Windows 包从 Saved/Wira_PC_20261217_Chamber/Windows/Wira.exe 启动，整个 Windows 目录需一起保留。WiraEditor Win64 Development 编译与链接成功。RunUAT 完整 Cook、Pak、Archive 通过，0 错误，73 条 LogText 警告。独立 -game 720p 与重新 Cook 的 Windows Development 1080p 均从 START 走到 Lvl2 结算并返回主菜单。记录在 Saved/Logs/ChamberReleaseEditor.log、ChamberFinalUAT.log、Chamber720C.log、Chamber1080.log。

8 台设备、六间已部署控制室、三档动画提示、Code Lock 会话随机数、3 秒成功展示、现场恢复与 10 米引导已接入。另三种规则与显示代码已准备，未创建第三关。原有 R 切换、正常自由视角、单嫌疑人、主线门槛和 Deployment Terminal 保留。验收范围、版本差异、失败记录、截图位置和手测步骤见 WIRA_CHAMBER_QA.md。以本节为最新结论，下文为历史记录。

## 2026-12-17 交付复核　Cyber Detective Mode 2.0

当前项目为 E:\Wira_Clean_Project\Wira.uproject，UE 5.7.4。最新可执行包为 Saved/Wira_PC_20261216_Detective/Windows/Wira.exe。R 开关调查，稳定聚焦自动分析，E 核验需细读的记录。已接入 TutorialMap 两个教学节点、Main 和 Lvl2 各三个可选节点。逮捕和三件收集的过关条件保留。实体终端可继续探索与再次交接。

WiraEditor 编译成功，9 个独立测试程序通过，PIE 验证额外可配置证据和三图采样。720p Editor -game 和 1080p Windows Development 的 Wira.Play.MainRoute 均从 START 完成 Lvl2 并返回菜单。1080p 包含 Retry 和先收集的顺序。日志与人工验收限制见下。Level 3 未交付。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

当前验证包为 `Saved/Wira_PC_20261216_Street/Windows/Wira.exe`。起点 (6940,280,176) Yaw 166°，103 个关卡局部 BlockingVolume，C++ 以已有起点为准。START、Retry 和关闭菜单时恢复游戏鼠标。保留现有两关任务、谜题、Codex、AI、环境和角色。请使用本节的新包路径。 WiraEditor 与 Windows Development 打包成功，720p 和 1080p 离屏全程回归均通过，尚待真人鼠标验收。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

## 2026-12-15　调查、环境和 Mat Rempit

当前 PC 包为 Saved/Wira_PC_20261215_City/Windows/Wira.exe。运行时保留整个 Windows 文件夹。Editor 与 Win64 Development 已编译，完整 Cook 有 0 个错误、73 个 LogText 警告。CityPIE 的三图启动与提前转场检查通过。City1080 从 START 经训练、Main、Lvl2 回到主菜单通过。

训练用 R 扫描、E 确认 Patrol log 和 Uplink，再完成逮捕、领取并走蓝门。两关各三台设备可选，须解三题、领三件、逮捕一人。解题联动现场灯组和设备，交接仍需到终端按 E。Level 3 未开放。

CityReverse 1280×720 从 START 返回主菜单也通过，覆盖 HP 归零与 RETRY、先收集后逮捕、30 秒交接提醒和工业区满电 F5 重置。关卡存档读写测试使用独立 QA Slot。

范围、实测数据和复查步骤见 [WIRA_CITY_QA.md](WIRA_CITY_QA.md)。以下是较早版本记录。

---

## 2026-12-15　单人任务与 Deployment Terminal

当前 Windows 演示包为 `Saved/Wira_PC_20261215_Deployment/Windows/Wira.exe`，需保留整个 Windows 文件夹。Tutorial 蓝门衔接 Main。Main 的 Mat Rempit、Lvl2 的 Cable Thief 各一人，每关保留三个原始谜题与三件收集。达标后自由探索，在终端按 E 查看结果，Main 选择 NEXT LEVEL 前进。第二关暂无后续地图。

Win64 游戏目标已编译，Stage、Pak、Archive 复用已有 Cook。Deploy1080 与 DeployReverse 均已完成 START 至 MAIN MENU。Editor 模块和全新 Cook 待关闭 Editor 后复核。

详见 [WIRA_DEPLOYMENT.md](WIRA_DEPLOYMENT.md)。以下保留旧版本记录，冲突时以本节为准。

---

## 当前 PC 版本　2026-12-15

当前展示包已重新 Cook，1920×1080 离屏键鼠全程从 START 到第二关通关并点击 MAIN MENU 返回。依据为 `Saved/Logs/Road1080.log`。上一包测试名为 WalkPackage 和 WalkHD。

从 `Saved/Wira_PC_20261215_Road/Windows/Wira.exe` 开始，保留整个 Windows 目录。基于 UE 5.7.4 和 Wira.uproject。旧演示的单件过关条件已取消。

| 项目 | 状态 | 当前行为与证据 |
|---|---|---|
| TutorialMap | [COMPLETE AND TESTED] 主线 | 已保存删除 Floor_0 和调整原 PlayerStart_0。重载后为 374 个 Actor。道路、木板和外墙碰撞仍由 C++ 在游戏时创建。见 TutorialAudit15.log 和 Road1080.log |
| Main | [COMPLETE AND TESTED] 主线 | 3 次逮捕和 3 个 Data Fragment。Code Lock、Circuit、Records 各解锁一件。第三件到手才显示原有终端和屏幕，并创建出口。任务完成后步行触发，禁止通过结算页直接跳关 |
| Lvl2 | [COMPLETE AND TESTED] 主线 | 3 次逮捕和 3 个 Data Core。Pressure、Timing、Crane 复用 Rooms06，奖励 L02_01 至 L02_03。结算后返回菜单 |
| Level 3 | [PARTIALLY IMPLEMENTED] | CollectionStage 3 要求 3 个 Codex Sphere，逻辑通过独立测试。Content 没有第三关地图，未接入游戏路线 |
| AI、HUD、碰撞 | [PARTIALLY IMPLEMENTED] | 离屏输入覆盖战斗、受伤、逮捕、三档 H、拾取与退出。未遍历所有边角和不同操作顺序 |
| Editor | [COMPLETE AND TESTED] 编译与检查 | WiraEditor Win64 Development 编译成功，清单中 13 项 Blueprint 和 Wira.Rules.MissionAndCombat 均通过。未进行人工 PIE |

下方均为历史记录。发生冲突时采用上方本次验收结果。

---

## 当前版本　2026-12-14 晚

Windows 演示入口为 Saved/Wira_PC_20261214/Windows/Wira.exe。修复首次打包的 PSO 断言后，720p 与 1080p 包内路线通过。证据为 Saved/Logs/PackagedFixed.log 和 PackagedFull.log。勿使用早期 PC_20261214_1812。

**START → TutorialMap → Main → Lvl2 → 结算 → MAIN MENU 已在 UE 离屏自动化通过。** 完整 PC 提交仍需人工验收。配置中 EditorStartupMap 仍是 Main，GameDefaultMap 是 TutorialMap。运行时规则见 Source/Wira/Game/WiraCampaign.cpp。没有修改 .umap 或现有 Blueprint。

| 系统 | 实际状态 | 依据 |
|---|---|---|
| WiraEditor、Blueprint、独立逻辑 | [COMPLETE AND TESTED] | UE 5.7.4，Tools/Build.ps1 成功，13 件编译无报错，8 组独立测试通过 |
| TutorialMap | [COMPLETE AND TESTED] | PCFull.log 中动作、落地、训练逮捕、Codex、锁门与旅行通过。全部边缘碰撞仍需走查 |
| Main 和 Lvl2 | [COMPLETE AND TESTED] | 运行时分别需要三次逮捕和一个 Codex。Main 保留三套调查任选其一，Next 到 Lvl2。第二关失败重试和禁用下一关已测 |
| 九种提示 | [COMPLETE AND TESTED] | 实际三房加六种临时面板的 H 升级和目标，Code Lock 定时，Memory 回放。六种额外面板未正式落图 |
| 角色、UI、道具、声音 | [PARTIALLY IMPLEMENTED] | C++ UMG 和 91 件资源。真人听测、全部动画和鼠标操作未验收 |
| Level 3 / Final | [MISSING] | 队友制作中，本次不开发。Lvl2 结束不等于最终胜利 |

变更文件、每日测试证据、打包状态、手工步骤和交接均查阅 [WIRA_DEVELOPMENT_PROGRESS.md](WIRA_DEVELOPMENT_PROGRESS.md)。

---

## 历史审计快照（早于教学和两关改动，以下旧任务及操作已失效）

2026-12-14，Asia/Singapore。活动项目为 `E:\Wira_Clean_Project\Wira.uproject`，没有本地 Git 仓库。修改前备份在 `WiraPatchBackups/BuildAudit_20261214_152042_659/`，此前审计历史见 WIRA_CHANGELOG.md。

**当前可验证的主线到达 Lvl2 加载和角色生成。后续任务和最终通关仍缺失。**

## 项目与地图

| 项目 | 状态 | 本地证据 |
|---|---|---|
| 版本和模块 | [COMPLETE AND TESTED] | EngineAssociation 5.7，D:/EpicGames/UE_5.7/Engine/Build/Build.version 为 5.7.4，CL 51494982。Tools/Build.ps1 实际通过 WiraEditor Win64 Development 的 UHT、C++、链接。见 Saved/Logs/WiraEditorBuild_1526.log 和 WiraEditorBuild_1550.log。 |
| 启动和打包 | [PARTIALLY IMPLEMENTED] | Config/DefaultEngine.ini 中 EditorStartupMap 为 /Game/Maps/Main，GameDefaultMap 为 /Game/Maps/TutorialMap，GlobalDefaultGameMode 为 /Script/Wira.WiraGameMode。DefaultGame.ini 的三个 MapsToCook 均能加载。未 Cook。 |
| TutorialMap | [PARTIALLY IMPLEMENTED] | 375 个已加载 Actor，1 PlayerStart、1 Light，无 GameMode Override、WiraMissionSetup 或终端。无任务时 AWiraGameMode 提供主菜单和自由练习，Start Level 1 已测试，正式教学缺失。 |
| Main 任务流程 | [COMPLETE AND TESTED] | 1030 个已加载 Actor，1 PlayerStart、97 Light、WiraGameMode、1 WiraMissionSetup。Stage 1，RequiredCodex=3，RequireTerminal=true，ShowMainMenuAtStart=false，FinalMission=false。三间谜题房、奖励、出口至 Lvl2 的自动化路线通过。 |
| Main 遭遇 | [MISSING] | 未找到 EnemyCharacter、EncounterSpawner，三个 Station 的 Guards 都为空，当前流程无遭遇要求。 |
| Lvl2 任务 | [BROKEN] | 561 个已加载 Actor，1 PlayerStart、20 Light。/Game/FirstPerson/Lvl2 生成 BP_FirstPersonGameMode_C 和 BP_FirstPersonCharacter_C，无 WiraMissionSetup、PuzzleGateway、ExitTerminal，主线在此中断。 |
| Level 3 和终局 | [MISSING] | AssetRegistry 只有 3 个 World，含 TutorialMap。没有独立 Level 3 或配置好的 Final Mission。 |
| 全程步行、导航、World Partition | [UNKNOWN — REQUIRES EDITOR INSPECTION] | 三图已加载范围内均无 NavMeshBoundsVolume。只读清单和定点进出不能覆盖所有流送单元、道路和重生碰撞。 |

地图数据来自 Tools/audit_maps_read_only.py 和 Saved/Logs/WiraMapAudit.log。三张图通过 Unreal Python 逐个载入，校验世界包名，命令返回 0 errors / 0 warnings。未保存或改动地图。

## 游戏系统

| 功能 | 状态 | 验证范围 |
|---|---|---|
| PC 玩家、镜头、移动和交互 | [PARTIALLY IMPLEMENTED] | AWiraCharacter 的视线瞄准、E 操作和进出房输入解锁在 UE 通过。MoveForward/MoveRight、Jump、Sprint 有绑定，待步行和动画验收。 |
| 生命、伤害、失败、重试 | [IMPLEMENTED BUT UNTESTED] | TakeDamage、FellOutOfWorld、FailMission 路径存在。单独验证了 PC->Retry() 重载 Main，未通过死亡或按 F5 触发。 |
| 主菜单、设置、任务提示、准星 | [PARTIALLY IMPLEMENTED] | UWiraGamePanel、AWiraPlayerController。已检查菜单标题和 Start Level 1 操作、任务计数与房间 HUD，转向设置、手动鼠标和结果页待查。 |
| 九谜题规则和 H 分级 | [COMPLETE AND TESTED] | WiraGuidance.h、WiraRoomHUD.cpp、WiraPuzzleGateway.cpp 已包含 07 引导。独立规则及 UE 九种 HUD 目标、三级 H、具体建议通过。MORE 保留下一步。 |
| Code Lock、Circuit、Records | [COMPLETE AND TESTED] | Main 三组 Gateway → Room → Station → ReturnPoint，ClueIndex 0/1/2。三件 DataFragment 的 ID 唯一、初始隐藏上锁。真实房间测试 E 解题、自动回城、解锁、重复领取去重，Code Lock 另测 Q 返回重进。 |
| Pressure、Timing、Crane、Firewall、Memory、Integrity | [PARTIALLY IMPLEMENTED] | 规则已实现，测试进程中临时切换 Station 类型、阶段和奖励，检查 H、Q、未解锁奖励及 Memory 播放。Retry 重载清除临时状态。缺少正式房间及整关收集流程。 |
| 任务存档、Victory、Game Over | [PARTIALLY IMPLEMENTED] | UWiraProgressSubsystem 保存地图解锁及设置。自动化隔离存档，未验证磁盘恢复和终局界面。 |
| 关内检查点 | [MISSING] | 当前有整关重试和地图解锁，未发现中途恢复。 |

## 资产和剩余工作

- [COMPLETE AND TESTED] CompileAllBlueprints 覆盖项目清单中的 13 项，0 编译错误、0 警告、0 加载失败。见 Saved/Logs/WiraProjectBlueprints.log。

- [IMPLEMENTED BUT UNTESTED] 在 /Game 盘点到 592 StaticMesh、421 Texture2D、17 Material（审计后新增 M_WiraRoomText）、343 MaterialInstanceConstant、2 SkeletalMesh、1 Skeleton、20 AnimSequence、2 AnimBlueprint、2 WidgetBlueprint。Content/Characters/Mannequins 含动作资源。具体角色绑定、Mixamo 来源与所有引用仍需检查。
- [MISSING] /Game 清单未见 SoundWave、SoundCue。尚不能据此排除外部或插件音源。
- [UNKNOWN — REQUIRES EDITOR INSPECTION] Nanite 的半透明材质警告仍存在。VR 延后。
- 测试证据和限制见 WIRA_TEST_CHECKLIST.md。下一步先处理 Lvl2 的 Wira 任务接入和终局路径，参阅 WIRA_NEXT_TASKS.md。
