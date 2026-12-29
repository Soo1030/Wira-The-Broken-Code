# Wira 下一步

## 2026-12-28 · 共享 PC 与 OpenXR

1. 先检查 Windows PC 包并保留旧稳定包。连接头显，启用对应的 OpenXR Runtime，按 [硬件清单](WIRA_VR_TEST_CHECKLIST.md) 完成真实左右手、头部、双眼、暂停、重新定位、振动、音效与全流程复核。
2. 按 [Android 准备步骤](WIRA_VR_PERFORMANCE_REPORT.md) 补全环境，再做 ASTC Cook、安装、冷启动、存档与帧时间测试。优先复核 Main 的材质、灯光和长帧。
3. 如需挪动 Quiz，按 [标记指南](WIRA_EDITOR_PLACEMENT_GUIDE.md) 在地图里创建一次标记，先移动一组，PC 与 VR 各实走一次再保存。等正式 MP4 提供后按 [剧情计划](WIRA_CINEMATIC_INTEGRATION_PLAN.md) 接入。

## 2026-12-27 · PC 战斗手感与实测

优先在 Windows 包手测远处灯光淡出、近战手指与车把、耳机方位和远近衰减。随后用 Unreal Insights 分离 Main 的 PSO、阴影和截图读回开销。PC 尚未稳定 60 FPS，未做头显实测。

当前交付为 Saved/Wira_PC_FinalCombatPolish_02/Windows/Wira.exe。保留整个 Windows 文件夹。UE 5.7.4 的 WiraEditor 和 Win64 Development 包构建通过。第二版 FeelGlowB 通过严格全程检查，覆盖九类谜题、四次逮捕、十份不同拾取、终局失败重试、一次胜利和返回主菜单。VisualD 与第一候选包均保留。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

最终 Windows Development 包加 -WiraDodgeDevice 通过完整路线。当前归档为 VisualD。 请先复核握枪、车把、特效遮挡和快速切换，确认极低帧率踢击、旧存档恢复及人工输入。PC 观感通过后再评估 VR。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

先查看本轮报告中的已测项，人工复查盔甲边缘、拳头、持枪、连续动作和音量。七包已安装，跳过旧版获取步骤。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

先补做真人 PC 手感、低帧率战斗、带声音的结束流程。Fab 的七个动画包需在授权账户的临时项目安装后才能继续比对。保留现有 PC 基线，VR 尚未验收。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

先在目标 PC 复核 Lvl2 固定镜头与出口附近的长帧、玻璃和 glTF 外观。之后人工逆序跑塔内折返、测试实体鼠标与声音。Boss 章节等待正式地图。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

先复查手指握点、VIP 机械臂和裤腿权重，按实机测试检验视角与声效。在新地图交付后按战斗记录配置 Scavenger 撤退点及 Boss 步枪柜。VR 需另外接设备验收。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

当前 PC 主菜单与通关已验收。下次接真实 OpenXR 头显测试右手瞄准线、扳机点击、START 与 BACK、QUIT。此前剩余 Main 光照警告、Lvl2 长帧和实体听测照常列入任务。等第三关实际地图后再接入。

## 2026-12-21 · 全息谜题与第一人称交互

先用真鼠标、实际显示器与耳机按 WIRA_HOLO_QA.md 复核焦点、低帧率 Timing 与音效。优先定位 Main 和 Lvl2 长帧并检查 Main 静态光照，未经确认不要重建或覆盖美术。第三关拿到地图后按 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md 接入。

## 2026-12-17 · 现场调查、维修入口与物理恢复

优先复核实际显示器和鼠标下的窗口焦点、训练引导可读性、音量及电缆全景武器遮挡。用正常分辨率和不同视角走一条反向调查路线。后续在队友授权下评估原场景的 Nanite 材质和 RecastNavMesh 警告。Level 3 待实图，按 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md 接入。

## 2026-12-17 · 控制室与现场设备

1. 用最终 Win64 包做一次真人盲测，重点看远处信号、第三档提示、设备可辨识度、音量和成功后的拾取。检查真实鼠标、全屏和不同帧率。复核 WIRA_CHAMBER_QA.md 未测项。
2. 下一项集中处理各嫌疑人的独特战斗表现和动画，保留任务、逮捕与单人条件。本轮未改这些行为。
3. 收到真实第三关后按 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md 接入。之后再评估 VR，未创建临时生产地图。

## 2026-12-16 晚间　Cyber Detective Mode 2.0

1. 在新 Win64 Development 包做真人复核。按 R，扫描 Patrol log 时暂停、恢复、转身，检查 P、E、H 和 Q 后的鼠标、对话长度、声音层次。对比 Lvl2 不同解题顺序下的路标和实际照明。
2. 对照 Wira_Project_Context/Maps 的可达性候选点复核街角和货柜遮挡，重点检查先完成 Crane 时距离入口较远的灯组。先验证玩家路径再决定是否挪动物件。
3. 确认现有调查、单人逮捕和部署体验稳定后，再单独设计敌人差异化动作与动画。本轮未扩展战斗。Level 3 等地图交付后按 LEVEL3_DETECTIVE_MODE_INTEGRATION.md 配置。VR 留到 PC 体验稳定后。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

优先在本地显示器验收 Selected Viewport、New Editor Window、Standalone 和新包的真实鼠标。查看出生图标和远端支路。避免运行旧地图准备脚本。若复现失焦，记录地图名、前一界面、窗口模式和 LogViewport 日志。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

## 2026-12-15　调查、环境和 Mat Rempit

1. 先让新玩家独立完成训练，记录能否找到日志和 Uplink、是否误以为木板必经、何时需要提醒。
2. 在目标 PC 盲测两关可选线索、照明变化、返回拾取、帧时间和声音。复核 Nanite 材质警告与地图文本本地化。
3. 保留现有 PC 包作回滚。收到 Level 3 后先核实地图、World Partition、出生点及任务条件，再接通第三关。尚未接入 VR。

范围、实测数据和复查步骤见 [WIRA_CITY_QA.md](WIRA_CITY_QA.md)。以下是较早版本记录。

---

## 2026-12-15　单人任务与 Deployment Terminal

1. 保存并退出编辑器，运行 Tools/Build.ps1，检查新 DLL、Blueprint 和完整 Cook。不要重跑旧地图安装脚本。
2. 在 PIE 中验证提前尝试蓝门、携带进度 F5、Q 中断、低帧率 Timing、音量和新玩家是否能找到工业区坡道。
3. 等待第三关地图交付，再接 Scavenger 和下一关配置。Boss VIP 及独特 1v1 动作属于后续独立任务。

详见 [WIRA_DEPLOYMENT.md](WIRA_DEPLOYMENT.md)。以下保留旧版本记录，冲突时以本节为准。

---

## 2026-12-15 下一步

1. 本次已完成 Editor 构建、永久保存 TutorialMap 和完整 Cook。不要再运行一次性脚本 Tools/prepare_tutorial_walk.py。保留备份 WiraPatchBackups/TutorialSave_20261215_102453。
2. 真人验收用 `Saved/Wira_PC_20261215_Road/Windows/Wira.exe`，从 START 开始。如需 PIE，打开 Wira.uproject 后进入 Content Drawer > Content > Maps > TutorialMap，再点 Play。EditorStartupMap 仍为 Main。
3. 验证两侧墙角和车顶边缘、Q 提前退出与重新进入、先收集后逮捕、失败和 F5 重试、低帧率下的 Timing、实际音量。已测路线见 WIRA_TEST_CHECKLIST。
4. 等待第三关实际地图和队友资产，使用 CollectionStage 3 的三个 Codex Sphere。避免在素材交接前启用无效跳转。

以下为历史记录。

---

## 当前优先级　2026-12-14 晚

从 Saved/Wira_PC_20261214/Windows/Wira.exe 启动手动验收。不要使用 PC_20261214_1812。保留 Config/Windows/WindowsEngine.ini，若以后改回预缓存，须在冷缓存下复测首次进入 Main 和重复加载。

1. 开始前阅读 WIRA_PROJECT_STATUS、WIRA_BUGS、WIRA_DEVELOPMENT_PROGRESS 和 WIRA_TEST_CHECKLIST，并复查本机日志。不要按旧任务重建地图。
2. 按开发记录的现场验收步骤从 TutorialMap 开始，验证全程手动步行、鼠标 UI、蓝门和 Lvl2 重试。先记录能重现的卡点，再微调运行时碰撞与导航。
3. 复核 720p、1080p、实际音量、低帧率和第一人称动作。保留原 Mannequin 兼容方案，等队友交付专用动画。
4. 未经确认保持第三关和 Final 地图不动。队友交付后按开发记录的交接方案接入。不要把六种测试面板算作已部署房间。

---

## 历史审计快照（早于教学和两关改动，以下旧任务及操作已失效）

## 2026-12-14　P0 主线接续

1. 先读本目录的状态、问题与测试清单。构建锁已释放，已有 Unreal 编译结果。不要根据旧日志删除 lock，或按 Build.ps1 成功后的旧文字运行地图生成脚本。
2. 在 Content Drawer 打开 Content > FirstPerson > Lvl2。通过 World Settings > GameMode Override 确认 BP_FirstPersonGameMode 的使用目的，在 World Outliner 检查关卡已有内容和 World Partition 加载范围。当前没有 Wira 任务实例。先与项目负责人确定现有地图保留范围、三处入口位置和终局地图方案。
3. 确认设计后备份地图、外部 Actor 与相关配置。使用 Unreal Editor 或受支持的 Unreal Python API 接入 WiraGameMode、唯一 WiraMissionSetup、Stage 2 的 Pressure、Timing、Crane，以及对应的独立 DataCore、返回点和出口。避免运行会清空或覆盖 Actor 的旧工具。
4. 为 Stage 3 确定关卡和旅行路径。验证 Firewall、Memory、Integrity 和 CodexSphere，设置最终任务，确认 Victory → Main Menu。再次执行只读审计和实机流程。新增关卡后同步 MapsToCook 和自动化预期。

## P1 手动验收

1. 打开 Wira.uproject，在 Content Drawer 双击 Content > Maps > TutorialMap。Editor Startup Map 是 Main，直接在默认地图 Play 会跳过开场菜单。
2. 在 Play 下拉菜单选择 New Editor Window (PIE)，点击 Start Level 1。先走到三个入口，尤其检查 Warehouse Power 的踏板能否自然走上。这样可覆盖离屏测试用定位代替的路程。
3. 实际瞄准三块标牌按 E。测试 H、Q、暂停和重进，手动拾取每个奖励，确认出口前计数 3/3。到 Lvl2 后结束本轮路线检查。详细验收见 WIRA_TEST_CHECKLIST.md。
4. 重测自由练习、F5、失败重试、存档重开。补充真正的 Tutorial 任务后复核 IsPracticeMap 的退出条件。

## P1 — Windows Submission Build

- 在 `Project Settings → Packaging` 使用 Development Windows 打包。
- 检查 Cook 是否包含 `Main`、`TutorialMap`、`Lvl2` 与 World Partition 依赖；运行打包版完成关卡流。

## P2/P3

- P2：评估日志中的 Nanite 半透明窗材质警告；确认玩家/敌人是否应改用现有 Mannequin 动画资源。
- P3：仅在 PC 完整通关与稳定后考虑 VR/OpenXR。
