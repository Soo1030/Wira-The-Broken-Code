# Tutorial 街道和第一人称输入验收记录

> 2026-12-28 · 沿用 TutorialMap 街道、训练、坡道和出口。实体头部偏移仍需验证。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

保留街道碰撞、卡车、PlayerStart 与输入捕获设置。新流程继续从主菜单开始，以实体路线进入 Main。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

Tutorial 在正式主线路线中通过远端出生、街道、货车、训练奖励和出口。所有关卡均验证不按鼠标键的视角旋转。未改动街道几何。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

未改街区、PlayerStart 或碰撞资产。新增攻击路线检查并复测 Main 冲刺和侧移。未穷举所有墙角和落差。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

MenuFullRoute 从独立新菜单进入 Tutorial，步行测试、木板、路面及教学流程通过。TutorialMap 文件哈希未变化。

## 2026-12-21 · 全息谜题与第一人称交互

Holo720 从 START 测试教学路线、木板、路面、边界和 Uplink。Holo1080 跳过练习也能继续，三图自由视角均通过。未改变 PlayerStart、人物碰撞或城市几何体。

## 2026-12-17 · 现场调查、维修入口与物理恢复

未改动 PlayerStart、原图地面、路障或鼠标配置。路线实测街道边缘、木板上车、楼体阻挡和木板视线遮挡。Patrol 与 Uplink 装在墙面，新增可选平台。站在隐藏平台上核实不会直接进房。未穷举全部地面。

## 2026-12-17 · 控制室与现场设备

Chamber720C 保留 TutorialMap 出生与街道，WALK_EDGE、WALK_ROOF、WALK_WALL、DETECTIVE_OCCLUDED 和三图 WALK_FREELOOK 均有记录。两台教学设备均能在现有道路交互。鼠标为输入轴自动化，尚需实际硬件复核。

## 2026-12-16 晚间　Cyber Detective Mode 2.0

本轮沿用前次 PlayerStart、道路和碰撞。未更改 PlayerController、鼠标捕获或相机。Detective720B 从 START 自动输入行走、冲刺、跳跃、上货车并完成三图流程。玩家已反馈上轮自由视角正常，本轮自动输入不能替代当前包的真实鼠标与窗口焦点测试。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

2026-12-16 SGT，UE 5.7.4，项目 `E:\Wira_Clean_Project\Wira.uproject`。初始备份在 `WiraPatchBackups/Street_20261215_235010/`。不需要重新运行地图准备脚本。

## 定位与碰撞

- 截图中旧旗标、三根灯柱、路口和倾斜货车与独立 SceneCapture2D 的投影吻合。对照图 `Saved/StreetQA/Reprojection.png` 仅用于几何对位，部分材质在离屏捕获时尚未加载。红圈覆盖一段路，取圈内无遮挡的落点。保留 `/Game/Maps/TutorialMap` 的 `PlayerStart_0`，XYZ 从 (3970,1260,170) 移至 (6940,280,176) cm，Yaw 从 180° 调成 166°，面向训练街道，绕开倾斜货车。路面 Z 67.07，起点半径 40、半高 92，静态底部净空约 16.93 cm。
- UE StaticMeshEditorSubsystem 在 366 个 L1 导入组件上均读到 0 Simple、0 Convex。抽查六处道路和人行道，原组件即使为 BlockAll、Pawn Block，Simple Trace 仍未命中，Complex Trace 可命中。旧 `StreetCollision` 只给路的一部分提供支撑，X 4110 一带就用墙截断。
- 地图局部 `Wira/TutorialCollision`，标签 `WiraTutorialCollision`。103 个简单盒形 `BlockingVolume`，BlockAll，含 4 段道路、20 段步道、20 段边缘、17 个楼体或 Portal 后部、5 段围栏、11 处障碍、18 个立柱和 8 个树干。没有更改共享 Static Mesh、原有 Blueprint 或其他地图。道路 L1_0232、0389、0413，步道 0230、0234、0224、0228、0398、0407、0410、0414。高度 67.07 / 74.50 cm，弯角用分段近似。保留 lorry 木板、车顶、斜车及蓝色 Portal 原有运行时处理。移除旧运行时窄边界和整片包围盒阻挡。NavMeshBoundsVolume 仅扩大 Tutorial 范围。外围沿地面宽度变化，包含远端、交叉口两翼、人行道和训练段，不代表每一个被建筑或道具占据的格点都能走到。
- 世界 Kill Z 保持 -1048575。仅 Tutorial 玩家低于 Z -150 cm 时尝试原起点或周围四个位置，检查静态可站地面和胶囊净空。恢复在同一个 Pawn 上进行，不重开任务。两秒内再次跌落或全部位置不可用时沿用原失败和 Retry，避免自动循环。主线测试不使用 TeleportTo、直接改位置或跳关。

## 鼠标原因及修复

旧 `Saved/Logs/Wira.log` 的备份里，UTC 13:40:02 主菜单设为 CaptureDuringMouseDown。13:40:03 开 TutorialMap、13:41:44 开 Main 时都没有恢复。13:44:24 和 13:44:40 关闭结算才切回 CapturePermanently，随后 13:44:41 进入 Lvl2。START 和 Retry 直接 OpenLevel，旧 Controller 已被换掉，GameViewport 继续沿用前一个菜单的鼠标模式。

三个实际关卡使用 AWiraGameMode、AWiraPlayerController 和 AWiraCharacter。未改 World Settings、角色相机设置、Possession、Level Blueprint、Mapping Context 或 DefaultInput.ini。PC 走现有 BindAxis，MouseX → Turn、MouseY → LookUp，再调用 AddControllerYawInput / AddControllerPitchInput。没有发现强制 RMB 的运行时绑定。关卡初始化和退出菜单时，桌面本地 Controller 隐藏光标、应用 FInputModeGameOnly 并设置 SetConsumeCaptureMouseDown(false)。UE 因此启用 CapturePermanently_IncludingInitialMouseDown、LockOnCapture、Viewport Focus 和高精度鼠标。菜单维持 GameAndUI。谜题现有第一人称交互和 Gateway 临时输入锁不变。测试同时检查捕获模式和轴响应，因为直接注入 MouseX/Y 本身可能绕开操作系统的捕获问题。

## 改动位置

- `Content/Maps/TutorialMap.umap` 由 UE Editor API 保存。
- `Source/Wira/Game/WiraCampaign.cpp` 保留地图已有起点，缺少时才创建后备起点，更新碰撞和导航范围。
- `Source/Wira/UI/WiraPlayerController.cpp` 和同名 `.h`、`Source/Wira/Characters/WiraCharacter.cpp` 和同名 `.h` 分别处理桌面输入恢复、Tutorial 坠落。
- `Source/Wira/Tests/WiraRouteAutomation.cpp` 扩充出生、无鼠标按键转向、捕获状态、路沿、人行道和路口验收。`Tools/verify_tutorial_walk.py` 更新旧坐标和对白名单的校验。不要运行旧 `Tools/prepare_tutorial_walk.py`。
- 本次调查脚本和采样数据保存在 `Saved/StreetQA/`，仅用于本次快照。`saveStreet.py`、`closeSeam.py` 是一次性迁移，勿重跑。

## 已执行的验证

- `Saved/Logs/StreetSurvey.log` 的 World Settings 显示 TutorialMap 无 Override，Main 指向 WiraGameMode，Lvl2 指向 BP_FirstPersonGameMode。Lvl2 经 UWiraGameInstance::OverrideGameModeClass 使用原生类。扫描没有发现预放置的 Pawn 抢占控制权。检查使用实际角色、Controller 和运行时 Viewport 记录，不能据此断言所有 Blueprint 图表均已审阅。
- 9 个独立 C++ 测试程序退出码均为 0，包含九类谜题规则、提示、收集和房间逻辑。规则验证不等于对九个房间逐一进行 Play 测试。
- `Tools/Build.ps1` 使用 -WaitMutex 编译 WiraEditor Win64 Development，UHT、编译、链接成功，74.5 秒，详见 `Saved/Logs/StreetEditorBuild.log`。
- 首轮 Simple Trace 有 32 个空点，修正路沿接缝和建筑下角落。最终 `Saved/Logs/StreetReload.log` 显示磁盘重载 477 个 Actor、1 个起点、103 个阻挡体、MAP CHECK 0 错误 0 警告，胶囊查询无重叠。按导出网格三角面以 50 cm 间隔取 15,156 个 XY 点，忽略立面和道具体后垂直 Simple Trace 命中 15,156 个，高度误差在 8 cm 内，180 条外围横向射线命中。采样无法证明任意连续位置均无问题。未人工目视 BADsize 图标。
- 离屏 PIE 在 START 和 Pause 恢复时均记录 CaptureDuringMouseDown → CapturePermanently_IncludingInitialMouseDown。临时关闭 PIE 副本的脚下支撑，角色自然跌落，重新启用支撑，恢复一次并稳定在 (6940,280,157.22)。前后均为 HP 100、收集 0、逮捕 0，额外观察 2.2 秒无循环。未在已有非零收集时强制坠落。
- `Saved/Logs/StreetEditor720.log` 是渲染的 UnrealEditor-Cmd -game 1280×720，Wira.Play.MainRoute 通过。边缘 X 7542.97 停住，实走两侧步道、路口、训练段、斜板到车顶 Z 863.15，建筑前持续按 W 停在 Y -11.91，穿过 Portal，完成两关六个谜题和提示、三次逮捕和七次拾取，验证继续探索、重新部署、进下一关及返回主菜单。
- `Saved/Logs/StreetUAT.log` 是 Win64 Development 构建、Cook、Pak、Archive 记录。ExitCode 0，Cook 0 错误，73 条 LogText 警告。加载时还有既有 Nanite 材质警告，未重存相关素材。新包为 `Saved/Wira_PC_20261216_Street/Windows/Wira.exe`，需保留同目录的所有文件和子目录。
- `Saved/Logs/Street1080.log` 为 1920×1080 打包版离屏键鼠回归。Wira.Play.MainRoute 返回 Success。方向轴和捕获状态在 Tutorial、Main、Main 失败 RETRY 后及 Lvl2 共验证四次。六次 WALK_SOLVED 均记录 H=3。两关先完成 Codex，再完成逮捕。Level 1 和 Level 2 各在 1 次逮捕、3 个 Codex 后解锁，均能 Continue Exploring，随后分别 Next Level 和 MAIN MENU。两条路线日志未发现 Error、Fatal 或 Ensure 失败。未逐个核验独立的瞄准动作。
- `Saved/Logs/StreetReadbackFinal.log` 的三图只读检查返回 0 错误、0 警告。三个加载世界未查到预放 Pawn、LevelScriptActor 或地图包中的 K2 节点，无法从本次枚举推断未加载图表。此前调查脚本发生的 Python 方法调用错误已修正并重跑通过。
- 旧版和新版截图位于 `Saved/WalkQA/City1080/Saved/Screenshots/Windows/WalkStart00000.png` 和 `Saved/WalkQA/Street1080/Saved/Screenshots/Windows/WalkStart00000.png`。新包同目录还有 WalkPavement、WalkJunction、WalkLorry、WalkFailed 和 WalkEnd。截图展示的是渲染的游戏视图，不能单独证明鼠标的硬件捕获。

## 实机复查步骤

1. 双击 Wira.uproject。打开 Content Drawer → Content → Maps → TutorialMap。在 Outliner 搜索 PlayerStart，按 F 聚焦。检查 Details → Transform 和图标。Build 下拉选择 Map Check，检查 Message Log → Map Check。按 G 可切换 Game View。
2. 在 Play 旁下拉选择 Spawn Player At → Default Player Start。依次试 Selected Viewport、New Editor Window (PIE)、Standalone Game。Editor Preferences → General → Level Editor → Play → Game Gets Mouse Control 关系到 PIE 窗口启动焦点。自动化没有更改个人偏好。普通编辑视口的 RMB 导航与游戏分开。
3. 另行双击新包 Windows/Wira.exe。从 START 开始，松开所有鼠标键，直接水平和垂直移动，检查画面连续转动且无光标。按 P 后用光标点 Resume。退出谜题、关门禁界面、Continue Exploring、Retry、Next Level 后重复。不要在检查时按 Shift+F1，它会主动释放 PIE 鼠标。
4. 在倾斜货车两侧、两条人行道、斑马线和训练木板走动或冲刺，检查是否顶到空气、穿墙、出现悬空。沿道路抵达蓝色 Portal。自动化未覆盖每个可能的移动角度，发现问题时记录截图和附近 Actor。
