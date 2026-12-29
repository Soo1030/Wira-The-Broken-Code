# Wira PC 开发记录

## 2026-12-28 · 共享 PC 与 OpenXR

Game Pro MIGRATE 扩展已有 AWiraVRCharacter，先用 XRSliceC 跑通教学，再复用三关和 Boss。增加分体手套、控制器射线、握持和舒适设置、Android 独立配置、可选点位标记和回归工具。保留 PC、任务、九种规则、原存档结构及旧包。未接入七段剧情视频。

WiraEditor 的 XRBuildS 和 Windows Development 的 XRUAT5 构建成功。XRPC5 为打包 PC 自动输入，XRVR7 为打包 VR 模拟输入。两条路线均从 START 完成教学、三个章节、Boss 失败重试、胜利及回主菜单。通过日志检查，未连接 HMD。Windows PCVR 实机、VR Preview、Quest 构建安装与设备性能均未验证。

首次模拟在 Level 2 等待上铐前超时。已复核目标跪地记录，针对模拟器延长工业战斗步骤的观察时间，改进亮地面上的文字底板并修复 C3535。备份记录、改动文件、已知警告和下一步见 [迁移报告](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

当前交付为 Saved/Wira_PC_FinalCombatPolish_02/Windows/Wira.exe。保留整个 Windows 文件夹。UE 5.7.4 的 WiraEditor 和 Win64 Development 包构建通过。第二版 FeelGlowB 通过严格全程检查，覆盖九类谜题、四次逮捕、十份不同拾取、终局失败重试、一次胜利和返回主菜单。VisualD 与第一候选包均保留。

四项独立 C++ 规则测试、Tests/test_clean_tools.py、UE Wira.Rules.MissionAndCombat 均通过。CombatLab 分别验证玩家 24 条、低帧 22 条、高帧 22 条、闪避 11 条、Boss 22 条断言，包含重复覆盖。Windows 包另测两场 Duel 与完整路线。未人工实玩 PIE、测试实体耳机或 VR。

优先在 Windows 包手测远处灯光淡出、近战手指与车把、耳机方位和远近衰减。随后用 Unreal Insights 分离 Main 的 PSO、阴影和截图读回开销。PC 尚未稳定 60 FPS，未做头显实测。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

扩展 UWiraPoseInstance，加入 Visor、武器对位、摩托约束与分段攻击预警。53 项隔离检查通过。最终 Windows Development 包加 -WiraDodgeDevice 通过完整路线。当前归档为 VisualD。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

PC 流程延伸到第三关终端、VIP 战和结局。旧项目及 TowerC 归档保留。测试证据按当前版本记录。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

已验证 PC 从 START 至第三关结算并返回菜单。首版暴露 F5 调试绑定冲突。新版重新打包，单独检查 F5 与 Core Tower。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

PC 战斗已接入 Tutorial、Main、Lvl2。UE 5.7.4 Editor 编译、独立规则、战斗专项和 19 个动画重载通过。Win64 Development 包从 START 经过 Tutorial、Main 战败重试、两城六个谜题和 3 次逮捕，收集 7 件物品后通关并返回菜单。Scavenger 与 VIP 仅在临时模板验证。真实头显、主观听测与局部蒙皮待验。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

主菜单封面、PC 与 VR 共享菜单和功能已集成。完成 Win64 打包，实际包点击与退出验证，完整 PC 主线回归和两个日志核对。详细情况见 WIRA_MENU_QA.md。

## 2026-12-21 · 全息谜题与第一人称交互

本轮从单题 Market 到九种面板完成适配和操控验证。两条 PC 主线、三间独立测试房、10 个规则程序和 UE 编译打包通过。详情、风险、截图路径、人工复测和变更清单见 WIRA_HOLO_QA.md。

## 2026-12-17 · 现场调查、维修入口与物理恢复

从 Chamber 版延续，已完成实测安装位置、13 个新网格、核实门槛、入口展开、可选教学、现场机械姿态变化、调查卡和路线脚本。UE 5.7.4 编辑器及 Win64 Development 构建成功，完成真实打包版主线。下一步为真人手感与音量复核。详见 WIRA_INFRA_QA.md。

## 2026-12-17 · 控制室与现场设备

项目仍为 UE 5.7.4，Windows 包从 Saved/Wira_PC_20261217_Chamber/Windows/Wira.exe 启动，整个 Windows 目录需一起保留。WiraEditor Win64 Development 编译与链接成功。RunUAT 完整 Cook、Pak、Archive 通过，0 错误，73 条 LogText 警告。独立 -game 720p 与重新 Cook 的 Windows Development 1080p 均从 START 走到 Lvl2 结算并返回主菜单。记录在 Saved/Logs/ChamberReleaseEditor.log、ChamberFinalUAT.log、Chamber720C.log、Chamber1080.log。

8 台设备、六间已部署控制室、三档动画提示、Code Lock 会话随机数、3 秒成功展示、现场恢复与 10 米引导已接入。另三种规则与显示代码已准备，未创建第三关。原有 R 切换、正常自由视角、单嫌疑人、主线门槛和 Deployment Terminal 保留。验收范围、版本差异、失败记录、截图位置和手测步骤见 WIRA_CHAMBER_QA.md。以本节为最新结论，下文为历史记录。

1080p · Chamber1080.log，Win64 Development，独立用户目录，启用 AudioMixer，自动化按键与 Slate 点击。WiraEditor 实际编译记录是 ChamberReleaseEditor.log，游戏编译、Cook、Pak、Archive 是 ChamberFinalUAT.log。BuildCookRun 成功，Cook 1806 项、0 错误、73 条 LogText 警告。包含旧关卡里从 FString 初始化的静态文字，正式运行 BeginPlay 会刷新三张旧牌。先从 START 到 Main，失败后按 RETRY，密码从 372 改为 748，三张牌文本再次验证。000 被拒绝且保持原码，正式提交后成功。Main 先收集完三件再逮捕才解锁。Lvl2 先 Pressure，Q 跳过展示后约 2.36 秒回城并取得 L02_01。

该次 Windows 实例名为 WiraFieldNode_ 加以下数字。Tutorial 开始游戏后为 2147481894、2147481886。Main Retry 后为 2147481151、2147481142、2147481133。Lvl2 为 2147479573、2147479561、2147479551。顺序均按设备表。小样本固定机位平均帧间隔，Main 重试后为 16.676 / 16.891 ms，Lvl2 为 17.205 / 16.769 ms，分别关闭 / 开启调查。仅代表本机的短时自动测试，不能推断音效体验与 VR 性能。

1. 用最终 Win64 包做一次真人盲测，重点看远处信号、第三档提示、设备可辨识度、音量和成功后的拾取。检查真实鼠标、全屏和不同帧率。复核 WIRA_CHAMBER_QA.md 未测项。
2. 下一项集中处理各嫌疑人的独特战斗表现和动画，保留任务、逮捕与单人条件。本轮未改这些行为。
3. 收到真实第三关后按 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md 接入。之后再评估 VR，未创建临时生产地图。

## 2026-12-16 晚间　Cyber Detective Mode 2.0

目标为玩家能说清扫到了什么、为什么有用、该去哪里。案件卡展示调查进度、嫌疑人和当前物件信息。入口按解题状态与真实位置引导，回城后才取奖励。P 暂停、取消聚焦、重复阅读、提前 Q 返回、终端重开和归档均有自动化覆盖。新增的配置用例从干净 Editor 进程在 Main PIE 添加可选记录并连接现有 Gateway，无地图写入。下一步先做实机可读性和听感验收。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

修复 Tutorial 出生点、道路与外围、坠落保护和桌面 Controller 重新捕获。无须重新导入资产。未修改任务条件或玩法。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

## 2026-12-15　调查、环境和 Mat Rempit

截至本轮，主线实测范围是 TutorialMap、Main 和 Lvl2。已完成上一版的 Editor 复核、完整 Cook 和测试，保留 DeploymentFresh 作为回滚。当前 Wira_PC_20261215_City 使用训练顺序引导、两关各三台可选设备、每题独立恢复、Mat Rempit 模型和实体终端。设计与剧情变更边界见 WIRA_GDD_AMENDMENT.md。

范围、实测数据和复查步骤见 [WIRA_CITY_QA.md](WIRA_CITY_QA.md)。以下是较早版本记录。

---

## 2026-12-15　单人任务与 Deployment Terminal

交付单嫌疑人 PC 版本与新版 Wira_Project_Context.zip。任务完成和移交分开，支持继续探索。已验证六间房及第三关相关独立规则。无第三关场景。新包在 Saved/Wira_PC_20261215_Deployment/Windows，旧包保留。

详见 [WIRA_DEPLOYMENT.md](WIRA_DEPLOYMENT.md)。以下保留旧版本记录，冲突时以本节为准。

---

## Windows 演示　2026-12-15

在 File Explorer 打开 `E:/Wira_Clean_Project/Saved/Wira_PC_20261215_Road/Windows`，直接运行 Wira.exe。项目是 Win64 Development。保留 Engine、Wira 子目录。单独复制启动器无法运行。

1. 点击 START。WASD 行走，移动鼠标转向，按住 Left Shift 冲刺，Space 跳跃。P 暂停或继续。沿空车道前进，右转至木板底端，直走可上货车顶，沿坡下来或沿路绕行。
2. 按提示完成训练，靠近被制服的嫌疑人，准星对准并按 E 逮捕。用 E 拾取 Training Codex，步行进入蓝门。
3. Main 的目标是逮捕 3 人并收集 3 个 Data Fragment。依照 HUD 的方向和距离找调查平台，站定一秒。分别完成 Code Lock、Circuit、Records。先在房间内读取 Code Lock 的三块线索牌。按 H 获取分级提示。Q 提前回城，解完自动回城，记得用 E 拾取每个入口旁的奖励。
4. 收齐后按 EXIT TERMINAL 指示走到图片中的铁网巷口。沿护栏中间的坡道走近终端，目标齐全时进入 Lvl2。不需要点击 NEXT LEVEL。
5. Lvl2 逮捕 3 人，并分别完成 Pressure、Timing、Crane，回城后收集各自的 Data Core。结算时点击 MAIN MENU。本演示止于第二关。

### 本次实现边界

- 主线测试只通过 Slate 指针事件、PlayerController 的键盘与鼠标输入驱动。利用 NavMesh、Actor 坐标与已知解法选路和瞄准。没有通过定位接口移动测试角色、直接完成谜题或改计数。
- 普通游戏的隔离房间仍在城市上方，玩家站上平台后由 Gateway 淡出并检查落点，再用 SetActorLocationAndRotation 切换进出房间。城市路线全程步行，普通关卡切换使用 OpenLevel。
- TutorialMap 已永久移除 Floor_0，原 PlayerStart_0 为 (3970,1260,170)，Yaw 180°。路面、建筑、木板和车顶的碰撞由 WiraCampaign.cpp 在游戏启动时建立。编辑视口不会展示这些运行时组件。
- 编译与回归见 WIRA_TEST_CHECKLIST，修改清单和备份位置见 WIRA_CHANGELOG，下一次操作见 WIRA_NEXT_TASKS。

以下为 12 月 14 日历史版本与资产交接记录。请以本节演示流程为准。

---

## 运行 Windows 演示

请在 File Explorer 打开 E:/Wira_Clean_Project/Saved/Wira_PC_20261214/Windows，双击 Wira.exe。保留 Windows 整个文件夹及下级文件。无需运行 Unreal Editor 或批处理。此版本是 Win64 Development，仅到第二关。不要打开 Saved/PC_20261214_1812 下的早期诊断包。

## 范围与保护

- 项目 E:/Wira_Clean_Project，UE 5.7.4。基线位于 WiraPatchBackups/Campaign_20261214_174532，含 Source、Config、Docs、地图和 World Partition 外部文件。已有地图、Blueprint、素材、VR 输入和队友骨架不覆盖。
- 自动审批拒绝一次性持久改写三图。采用独立的运行时配置，Editor 静态 Outliner 中不会出现新增任务。Tools/setup_campaign.py 现在只读检查 Play 世界。禁止通过旧版脚本重新生成场景。
- 最新要求优先于早期演示。START 进入 TutorialMap。正式关卡需要 3 次逮捕和 1 个 Codex。Main 的三处调查仍能各自解题，任一奖励填满唯一的 HUD 槽，其余作为额外调查记录。原 Exit Terminal 不再是强制条件。第三关和 Boss 场景保持队友负责。

## 阶段记录

| 功能 | 状态 | 原因、实现与证据 |
|---|---|---|
| 三图审计 | COMPLETED AND TESTED | Tools/inspect_streets.py 读取 BodySetup、组件包路径、碰撞及边界。Saved/Logs/StreetAudit2.log 和 Saved/*Street.json。 |
| 教学道路 | PARTIALLY COMPLETED | 旧 PlayerStart X=6940，Floor 只到 4000。道路 Z=67.07 且简单碰撞数为零。WiraCampaign.cpp 用临时 Box 补齐地面和部分建筑，选择安全出生点。已检测落地、转向、移动、冲刺。 |
| Portal | COMPLETED AND TESTED | 磁盘 9 件同材质、同变换且不同模型，底部 81.82。仅匹配完整组合时运行时整体下移至地面。复用 AWiraLevelPortal 的玩家重叠和重复请求保护。锁定、安全解锁和进入 Main 通过。视觉与边缘碰撞仍需人工走查。 |
| 教学和任务 | COMPLETED AND TESTED | 空教程与模板 Lvl2 原来缺少 Wira 任务。复用现有 GameMode、MissionSetup、Enemy、Pickup、ProgressSubsystem。GameInstance 仅在 Lvl2 仍用模板时选择 WiraGameMode。 |
| Mannequin | PARTIALLY COMPLETED | SKM_Manny_Simple 和 ABP_Unarmed 提供兼容移动。第一人称沿用原相机和动作组件，身体对本地玩家隐藏。缺少专用动画时保留动作反馈和倒地姿态。 |
| 道具外观 | PARTIALLY COMPLETED | Blender 5.3.1 后台只读载入，1 Mesh、3049 顶点、1 UV。已找到两张外部 JPEG，导出副本并通过 UE 导入。保留原模型，沿用 FPGun，原系统没有弹药和装填。 |
| UMG | PARTIALLY COMPLETED | 实际 ZIP 29 张 PNG、7 张参考图，含 Controls 额外资源。10 页 UI 计划已读取。原 C++ UMG 承担组件职责，未生成同名 WBP。未找到 Inter，使用 UE 默认字体。 |
| 音频 | PARTIALLY COMPLETED | 5 页音频说明已读取。实测 54 WAV，44.1 kHz 16-bit PCM，36 mono、18 stereo。纯 commandlet 导入因 Slate 断言失败，切换 Editor 脚本成功写入。无声模式曾触发 Decoder Factory Ensure。MediaCheck.log 复核全部时长，CampaignMix2.log 确认分组。实际混音仍需听测。 |
| 后续关卡、角色专用动作 | PENDING TEAMMATE ASSETS | 不改 Level 3 / Final。当前 Lvl2 禁止下一关旅行。 |

## 交接

- 新建 Tools/inspect_streets.py、import_campaign_assets.py、verify_campaign_assets.py、setup_campaign.py。资源只在 Content/Wira/Campaign 新建。不要用 Mockup 当游戏界面。
- 最终角色到位后先在副本确认 Skeleton，必要时用 IK Rig 和 IK Retargeter 生成目标动作。将 Skeletal Mesh 和 Anim Class 指定到角色子类，校准脚底和 Capsule。WiraMedia::Mannequin 会优先保留已经指定的资源。分别复测第一人称遮挡、移动、倒地和交互。
- Level 3 获批后在 World Settings 指定项目 GameMode，配置唯一 MissionSetup、PlayerStart、关卡目标、NavMesh 和有效出口。复测后再更新 MapsToCook、Lvl2 目标和 UI 旅行限制。Boss 地图使用 bBossMission 和独立结算条件，隐藏 Codex 行，不套用普通关卡目标。

## 变更范围与复核依据

第二份备份 WiraPatchBackups/QA_20261214_180636 包含分组前的新增资源和 HUD 修改前的源码快照。原始磁盘地图、World Partition 外部 Actor、Blueprint 和 Anim Blueprint 均不需要重存。EditorStartupMap 保持 Main，GameDefaultMap 为 TutorialMap。下列为与 Campaign 基线的文件对比。

- Source/Wira/AI/WiraEnemyCharacter.cpp
- Source/Wira/AI/WiraEnemyCharacter.h
- Source/Wira/Characters/WiraCharacter.cpp
- Source/Wira/Characters/WiraCharacter.h
- Source/Wira/Game/WiraCampaign.cpp（新增）
- Source/Wira/Game/WiraGameInstance.h（新增）
- Source/Wira/Game/WiraGameMode.cpp
- Source/Wira/Game/WiraGameMode.h
- Source/Wira/Game/WiraGameplayTypes.h
- Source/Wira/Game/WiraMedia.h（新增）
- Source/Wira/Interaction/WiraLevelPortal.cpp
- Source/Wira/Tests/WiraRouteAutomation.cpp
- Source/Wira/UI/WiraCampaignPanel.cpp（新增）
- Source/Wira/UI/WiraEnemyHealthBar.cpp
- Source/Wira/UI/WiraGamePanel.cpp
- Source/Wira/UI/WiraGamePanel.h
- Source/Wira/UI/WiraPlayerController.cpp
- Source/Wira/UI/WiraPlayerController.h
- Source/Wira/UI/WiraStyle.h（新增）
- Config/DefaultEngine.ini
- Config/DefaultGame.ini
- Config/Windows/WindowsEngine.ini（首次打包复测后新增）

另有 Tools/campaign_audio_mix.py 和 Docs/WIRA_*.md。Blender 导出中间件在 Saved/CampaignInput。原始外部贴图为 D:/Downloads/stun gun color base.jpeg 和 D:/Downloads/stun gun emission.jpeg，分别用于 Base Color 和 Emissive。原始 .blend 不改写。

## UI 与音频对照

使用现有 UWiraGamePanel 和原生 UMG，未生成新的 Widget Blueprint 文件。WBP_MenuButton 对应 UWiraMenuButton。WBP_MainMenu、WBP_Pause、WBP_HUD、WBP_MissionComplete、WBP_MissionFailed 是命名的 UCanvasPanel 层。WBP_Objective、WBP_Crosshair、WBP_ArrestPrompt 和 WBP_BossHP 的功能合并在 HUD。WBP_EnemyHP 对应 UWiraEnemyHealthBar。CONTROLS 按要求保留占位。任务、生命值、收集和逮捕由事件更新。方向和焦点按短间隔刷新。Boss 只预留血条和隐藏 Codex 的逻辑，未进行 Boss 战测试。

以下文件均位于 Content/Wira/Campaign，资源名省略 .uasset。

### Art（4）

M_WiraProp, PropColor, PropGlow, SM_WiraProp

### Audio 已接线（27）

amb_level1_slums, amb_level2_industrial, bgm_level1_slums, bgm_level2_industrial, bgm_main_menu, sfx_arrest_chime, sfx_codex_pickup, sfx_combat_swing_miss_01, sfx_enemy_knockdown, sfx_handcuff_click, sfx_stungun_equip, sfx_stungun_fire, sfx_stungun_hum, sfx_stungun_zap, sfx_ui_click, sfx_ui_hover, sfx_ui_navigate, sfx_ui_pause_close, sfx_ui_pause_open, sfx_wira_footsteps, sfx_wira_hit_reaction, stinger_mission_complete, stinger_mission_failed, vo_rempit_hit, vo_rempit_spawn, vo_scavenger_hit, vo_scavenger_spawn

### Audio 已导入备用

amb_level3_core, amb_level4_boss, bgm_level3_core, bgm_level4_boss_p1_p3, loop_wira_low_hp, sfx_combat_kick_01, sfx_combat_kick_02, sfx_combat_punch_01, sfx_combat_punch_02, sfx_combat_punch_03, sfx_combat_swing_miss_02, sfx_cutscene_404_alarm, sfx_wira_sprint_panting, vo_beggar_arrested, vo_beggar_hit, vo_beggar_spawn, vo_boss_arrested, vo_boss_hit, vo_boss_spawn, vo_cutscene_hacker, vo_rempit_arrested, vo_scavenger_arrested, vo_wira_arrest_quote, vo_wira_combat_quote, vo_wira_mission_failed, vo_wira_mission_start, vo_wira_victory_quote

### Mix（4）

SC_Wira_Master, SC_Wira_Music, SC_Wira_SFX, SC_Wira_UI

### UI（29）

aim_crosshair, boss_hp_fill, boss_hp_frame, btn_menu_gold_hover, btn_menu_gold_normal, btn_menu_gold_pressed, btn_menu_hover, btn_menu_normal, btn_menu_pressed, btn_menu_red_hover, btn_menu_red_normal, btn_menu_red_pressed, checkbox_checked, checkbox_empty, enemy_hp_fill, enemy_hp_frame, hud_hp_fill, hud_hp_frame, hud_panel_bg, icon_codex_empty, icon_codex_filled, icon_handcuff, icon_handcuff_ring, icon_handcuff_small, icon_quest_controllers, menu_panel_bg, menu_panel_fail_bg, menu_panel_gold_bg, objective_panel_bg

缺少独立传送门素材时，门前环境、解锁和旅行分别复用 hum、equip、navigate。死亡使用任务失败提示。音量可在 Content Drawer > Wira > Campaign > Mix 中打开相应 Sound Class 修改 Volume。没有新增设置菜单。音频导入和接线记录不代表已人工确认所有音效。

## 现场演示与手工验收

1. 双击 E:/Wira_Clean_Project/Wira.uproject。Editor 初始打开 Main。用 Content Drawer > Content > Maps 双击 TutorialMap，然后在 Play 旁下拉选择 Standalone Game，避免直接从 Main 跳过教学。不要运行旧的 03/04/clean_maps 设置脚本。
2. 在主菜单点 START。用 WASD 行走超过 1.5 m，移动 Mouse，按住 Left Shift 移动，再按 Space。确认右上教学目标随真实动作更新，角色落地稳定。提前进入蓝门应提示锁定。
3. 根据 HUD 完成练习，用 E 逮捕倒地的训练对象，再用 E 取得 Training Codex。确认各为 1/1，按方向走向原蓝色传送门，无需再次按键。检查台阶、树木、栏杆、路障附近能否通行。
4. 到 Main 后确认计数清零。完成 3 次逮捕，在任一调查入口解题后用 E 取走奖励。H 逐级提示，Q 离开，P 暂停与恢复。检查正常行走能到入口，暂停后游戏时间不增加，返回后鼠标、移动和相机可用。达成 3/3 和 1/1 后点 NEXT LEVEL。
5. 在 Lvl2 测试受伤、HP 归零、RETRY，以及 P > RESTART 和 F5。重新完成三次逮捕和 Grid Codex 收集。检查 NEXT LEVEL 禁用，点 MAIN MENU，再点 START 应重回教学。CONTROLS 保留占位。
6. 用 Play > New Editor Window (PIE) 复查 1280×720 和 1920×1080 的长提示、手铐、悬停、鼠标点击和菜单缩放。用耳机检查菜单音乐、距离衰减、暂停和跨图有无残留音效。以真实键鼠、步行结果为最终验收。原存档会随普通游玩更新，自动化使用独立模式。
7. 玩家身体和敌人外观来自 Characters/Mannequins，真实手部绑定、专用动画和道具前端 Socket 仍需动画资源及 Editor 校准。在副本中先打开目标 Skeleton > Skeleton Tree，确认手部 Socket，使用 Preview Asset 校对模型，验证第一人称跑跳无遮挡后再替换原临时组件。暂不调整自定义 Rigify/Mixamo。

## 验证记录　2026-12-14

- **COMPLETED AND TESTED**　静态清单与文件保护。对比 Campaign 备份中的 565 个地图及外部文件，内容一致。常规存档 SHA256 为 0A39779A6F7C262FB9537BE24209B827313B6BE378FD61D002E518D5962BB7A0。测试参数 -WiraRouteTest 隔离原存档。
- **COMPLETED AND TESTED**　独立逻辑。使用 g++ C++17 加载当前 Source/Wira 头文件，运行 Tests、Rooms 06 Verification/Tests 和 Hints 07 的共 8 个套件，全数退出 0。没有安装历史补丁。
- **COMPLETED AND TESTED**　WiraEditor Win64 Development。Tools/Build.ps1 保留 -WaitMutex。UI 拆分第一次引发局部 Show 不可见 C3861，已改为直接设置手铐可见性，增量编译与 .dll 链接通过。日志 Saved/Logs/WiraHUDCompileError1809.log、WiraCampaignBuild1810.log。
- **COMPLETED AND TESTED**　Unreal Python 对 29 张 UI 的 UI Group、UserInterface2D、NoMipmaps、sRGB，54 个 SoundWave 的有效时长、分组与父类，以及 4 个 Art 和 4 个 Sound Class 加载做了检查。首次多个子类一起注册仅 Music 获得正确父类，改为逐个设置后重新载入通过。见 VerifyCampaignMix.log。
- **COMPLETED AND TESTED**　CompileAllBlueprints 依项目清单加载 13 件，0 errors、0 warnings、0 failed to load。EditorContext 的 Wira.Rules.MissionAndCombat 返回 Success。见 WiraProjectBlueprints.log 和 WiraEditorRules.log。
- **COMPLETED AND TESTED**　UnrealEditor-Cmd -game -RenderOffscreen。PCJourney.log 为此前 720p 无声路线。PCFull.log 为 HUD 和分组调整后 1080p 的 AudioMixer 全路线。两者 Wira.Play.MainRoute 均返回 Success。首轮 Space 同帧按下和释放未触发跳跃，改为跨帧保持并确认落地。检查角色出生、移动、转向、冲刺、跳跃、锁门和解锁、七次击倒与逮捕、防重复、收集、Next、模拟 HP 归零、Retry、第二关禁止继续、回菜单。16 次 FindPathToLocationSynchronously 都是非 Partial 有效路径。使用 TeleportTo 定位部分交互、模拟输入、Controller 菜单回调及直接触发部分线索和拾取，不能证明手动路线或鼠标每个按钮均可用。
- **COMPLETED AND TESTED**　主关 Code Lock、Circuit、Records 逐一解题、返回、收集。Code Lock 暂停 4 秒后按游戏时间 15.00、35.00、60.01 秒显示提示。另六种通过 -WiraTestPanels 临时切换测试站点，验证动态目标、H 三次、Q 和奖励保持锁定，另检查 Memory 播放及输入阶段。它们没有正式部署在新增地图，也没有做六次完整实机解题。
- **PARTIALLY COMPLETED**　实际截图在 Saved/Screenshots/WindowsEditor。检查过 720p 菜单、教学和第一关结算以及 1080p Memory。保留原场景的 Nanite 透明材质警告，需在原始资产副本上复核。没有为了清理日志而修改队友材质。
- **IMPLEMENTED BUT NOT TESTED**　真人从头步行、全部菜单鼠标点击、边缘碰撞、难度、每条音效听感、VR 和手工 PIE。不要以自动化代替这些验收。

### 独立测试输出

```text
rules_tests.cpp
PASS: 4328 production-rule checks. Not an Unreal build or VR playtest.
WiraGuidanceProgression.cpp
PASS: hint tiers, manual escalation, all nine mechanics, and crane routes
codex_rules_tests.cpp
21405 codex assertions passed; 1 firewall solutions; 1 accepted memory sequence
industrial_rules_tests.cpp
7971 industrial assertions passed; 1 pressure solutions
puzzle_rules_tests.cpp
67589 puzzle rule checks passed; 512 solvable circuit orientations
room_rules_tests.cpp
5800 room-session checks passed; no UE runtime test
rules_tests.cpp
PASS: 5039 production-rule checks. Not an Unreal build or VR playtest.
guide_tests.cpp
PASS: guide clock and 9 puzzle rule groups
```

## 打包及修复

- **COMPLETED AND TESTED**　UE 5.7.4 RunUAT BuildCookRun，Win64 Development 39 步，Game Target UHT、C++、链接完成。Cook 1782 包，0 errors、73 LogText warnings，Stage 和 Archive 首次成功。详见 Saved/Logs/WiraGameBuild.log、CampaignPackage.log。
- **COMPLETED AND TESTED（已解决，保留失败证据）**　首个包在冷启动时街道没有渲染，切入 Main 后在 PSOPrecacheMaterial.cpp 第 574 行有两个仍活动的 PSO 请求，触发 CheckCompilingPSOs 断言。见 Saved/Logs/PackagedJourney.log。旧目录加了 DO_NOT_USE_THIS_TEST_BUILD.txt。没有替换 Engine 组件。
- **COMPLETED AND TESTED**　新增 Config/Windows/WindowsEngine.ini，Windows 的 SystemSettings 设 r.PSOPrecaching=0。按需创建管线可能在首次渲染产生短暂停顿。仅更改运行时配置后用 RunUAT -skipbuild -skipcook 复用同一游戏二进制和熟化资源，重新执行 Stage、Pak 和 Archive。CampaignRestage.log 确认包含项目 Windows 配置并返回 Success。
- **COMPLETED AND TESTED**　包内 Wira/Binaries/Win64/Wira.exe 使用独立 UserDir、AudioMixer 和 RenderOffscreen 运行 1280×720。PackagedFixed.log 记录 r.PSOPrecaching=0、16 条可达路径和 Wira.Play.MainRoute Success。实际截图 Saved/WiraFixedQA/Saved/Screenshots/Windows/CampaignTutorial00000.png 及 CampaignEnd00000.png 可见道路、NPC、HUD 和最终禁用 NEXT LEVEL 的画面。
- **PARTIALLY COMPLETED**　Cook 时的 FString 转 FText 警告和游戏中 Nanite 材质警告仍在。M_Default、M_ClearCoat 有默认材质回退，graffiti 为不兼容透明材质。部分地图初始化 UCrowdManager 时尚无 RecastNavMesh，运行时生成后已完成路径检查。保留地图，不以重存或关闭检查消除警告。首次 PSO 和贴图加载时还需在演示 PC 实测帧时间。
- **COMPLETED AND TESTED**　2026-12-14 18:37 从 Windows/Wira.exe 启动第二次回归。使用 -WiraRouteTest -WiraTestPanels -WiraTestClock -RenderOffscreen -AudioMixer -ForceRes -ResX=1920 -ResY=1080，独立 UserDir。Saved/Logs/PackagedFull.log 返回 Wira.Play.MainRoute Success，16 次路径检查有效，九种 HUD 分级提示、Memory 回放、Code Lock 的 15.00 / 35.00 / 60.02 秒计时、三间解题和关卡结算重试通过。后续核查普通存档哈希未变化。交付截图在 Saved/WiraFullQA/Saved/Screenshots/Windows。
