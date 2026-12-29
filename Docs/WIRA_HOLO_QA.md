# WIRA 全息控制室与第一人称操作验收

> 2026-12-28 · VR 的手边面板显示当前谜题进度，控制台沿用原九种规则。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

九题规则保留。三道塔内谜题沿用正式解锁流程，Boss 从终端结果页进入。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

九种正式谜题已在打包主线完成。H、LMB、E 和同时按键探测见 TowerFull。第三关画面以 F5 修复后复测为准。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

独立 C++ 检查覆盖九种提示机制。PC 主线本轮验证训练 Circuit 和两城六个谜题，后三种未作为正式地图游玩。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

主菜单集成后，MenuFullRoute 包内七次房间测试和 check_holo.py 通过，七次同帧输入探针通过。全息谜题界面和规则未改动。

2026-12-21　·　Wira.uproject　·　UE 5.7.4　·　Win64 Development

[按谜题打开实拍](../Wira_Project_Context/Screenshots/Boards.md)　·　[Level 3 接入](LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md)

## 操作

| 场景 | 操作 | 结果 |
|---|---|---|
| 城市 | WASD 和鼠标，LMB，E，R | 移动和转向，原有武器，交互，切换调查 |
| 房间 | WASD 和鼠标 | 保持第一人称，靠近后瞄准亮边控件，无需右键或桌面光标 |
| 面板或记录板 | LMB 或 E | 按下时操作一次。两键同帧只处理一次。松开后可再次操作 |
| 右墙 | H | 逐步提示。解题时钟沿用原有 15、35、60 秒分级，暂停和播放 Memory 时不升级 |
| 离开 | Q | 提前退出或跳过完成展示。正常成功会显示约三秒再返回。城市奖励仍需按 E 拾取 |
| 暂停 | P | 沿用已有菜单和恢复方式 |

## 交互与表现分层

1. `AWiraCharacter::PrimaryPressed` 沿用 Fire 的 Pressed 绑定。权威的 `AWiraGameMode::IsPuzzleVisitActive()` 决定开火或调用 `Interact`。房内只允许 Station 和 Clue。E 共用同一入口，`GFrameCounter` 防止同一帧重复提交。原战斗组件保留自身的 `CanAct` 保护。
2. `FindInteractionTarget` 使用摄像机起点、方向和 `TraceUseRay`。先检查 Visibility 首次命中，再检查角色中心至命中点距离和身体到目标之间的挡物。面板按 150 cm 上限判定，视角和按钮高度都会影响可达性。Deployment Terminal 的原有距离分支保留。显示焦点不能代替按下时的复检。
3. Station 复核玩家、会话归属、入口授权、奖励和配置。UI 读取 `GuideState`，反馈用 `GuideRevision`、按压索引、时间和拒绝标记。规则仍在 WiraPuzzleRules、WiraIndustrialRules、WiraCodexRules 与 WiraRoomRules 中。Pressure 预览在状态副本上调一次原规则，不写入实际阀门。
4. `UWiraHoloDisplay::Layout` 同时定义发光区域与原 Button 组件的命中区域。原网格隐藏，用 QueryOnly 接收射线。Circuit 中央固定格关闭查询。实际画面由 World Space UWidgetComponent 渲染，无碰撞、不抢焦点、不投影阴影。主屏 1000 × 1000，宽 220 cm。记录屏 1000 × 286，宽 140 cm。使用原有屏框和房间组件。屏幕挂载失败时保留原文字和网格。
5. `WiraGlass::FGlass` 统一绘制警徽、斜角边框、刻度、扫描线与动态标识。青色为可操作，白边为焦点，绿色为有效或完成，琥珀为等待，红色为失败，灰色为不可用。文字同时说明状态。主屏约 20 Hz，记录板约 15 Hz，Timing 每帧允许重绘，使用当前规则相位与窗口。按压脉冲约 0.2 秒，解密约 0.44 秒，均不延迟输入判定。离开后停用显示组件。
6. `UWiraRoomHUD` 在瞄准时收起长说明，把近期反馈与操作动词分时显示。原 `UWiraAssistDisplay` 使用右墙演示解释当前谜题。房间继续使用 `M_AssistGlass`、`M_WiraPalette` 和已有文字资源。无新材质资产、Blueprint、地图、贴图、Niagara 或额外灯光。提示、按键、拒绝和完成复用 sfx_ui_pause_open、sfx_ui_click、sfx_ui_pause_close 和 sfx_arrest_chime。按键提示音限频 0.14 秒，只限声音。

## 逐题界面

| 编号和使用地点 | 显示与操作 | 保留的判定 |
|---|---|---|
| 0 Market Record Lock · Main | STALL、STAFF、CRATES 各自先显示锁和未读状态，读取后扫描并揭示本局数字。主屏显示三个独立拨盘、已存数字和确认状态 | 正式关卡随机三位码。三块记录均读完且提交匹配才成功，复读不重复计算 |
| 1 Circuit · Uplink 与 Main | 通电线路有沿线运动的亮点，断开端标琥珀色，中央标 FIXED。瞄准非空格旋转 | 两侧端口匹配，从 IN 连到 OUT。练习不发战役奖励 |
| 2 Records · Main | 时间轴和四张记录卡，点两行交换，重复选中同一行取消 | 按时间先后排列并确认 |
| 3 Pressure · Lvl2 | 三个指针表显示当前值和安全区。瞄准阀门可见两表的实际增减量，边界提示限位 | 0–4 档，三表同时落在 60–70、50–60、45–55 内并确认 |
| 4 Timing · Lvl2 | 三条波形、标记和窗口直接取自信号相位。READY 时点击对应按键 | 逐通道锁定。失误只重置该通道，已锁定通道保留 |
| 5 Crane · Lvl2 | 4 × 4 调度图，H 为吊钩，HC 为已吊货，X 为阻挡。方向键区、LIFT / DROP、RESET | 按实际格子和障碍规则，在 CORE 装载后回 DOCK 卸载 |
| 6 Firewall · 独立测试 | ON/OFF、节点编号、邻接线路与翻转范围，连线止于按钮边缘 | 切换当前节点和上下左右相邻节点，全亮通过 |
| 7 Memory · 独立测试 | PLAY SIGNAL、亮起的 A–D 信号、五段进度和 YOUR TURN | 播放后按次序输入五次，错序重试，可重播 |
| 8 Integrity · 独立测试 | 六行签名、预期值与实际值、篡改状态和 KEEP 选择标记 | 选择全部且仅选择签名有效、数值匹配、无篡改的记录并验证 |

第三组使用 `-WiraCodexLab` 和引擎模板 `/Engine/Maps/Templates/Template_Default?game=/Script/Wira.WiraGameMode`。仅开发自动化临时生成对应的正式 Gateway、Room、Station 和锁定的 CodexSphere。角色走上触发器。模板在自动化生成道具之前可能报告初始缺少三个拾取物。这里只验收单房间流程、解锁和离开，不覆盖第三关战役、实际拾取、地图烘焙和终端。第三关没有新建生产地图。

## 实际验收

所有日志在 Saved/Logs。不要仅按进程退出码判定。以下通过要求有对应结果和事件。键盘和鼠标为游戏内自动化注入，移动使用实际输入，入室和回城沿用原 Gateway。相机比较帧和室内视角已在截图索引区分。

| 层级 | 结果与范围 |
|---|---|
| 静态核对 | Legacy Input 的 Fire / Interact，原 GameMode 会话、Gateway、奖励、规则和提示墙的调用链已核对。没有添加重复 Mapping Context 或全屏光标 |
| 独立 C++17 | HoloRules 的 10 个程序通过。覆盖 900 个市场码、2,700 次提示纠正、67,589 项基础谜题检查、7,971 项工业检查、21,405 项 Codex 检查、5,800 项房间检查及引导、任务、收藏与出口条件 |
| UE 编译 | HoloAllBuildD 使用 Tools/Build.ps1 和 -WaitMutex 构建 WiraEditor Win64 Development，UBT 成功，模块编译与链接通过。HoloUAT 另行构建游戏目标并 Cook、Stage、Pak 和 Archive，ExitCode 0 |
| 独立运行 | Holo720，UnrealEditor-Cmd -game，1280 × 720，RenderOffscreen，nosound。START、教学路线、Uplink 练习、Main、Lvl2、结算和返回菜单通过。WALK_SOLVED 顺序 1 / 0,1,2 / 4,5,3。三次 Q 提前退出并重进，三次存档校验，包含遮挡及入口站位探针 |
| PIE 快照 | HoloObserve，独立 Editor 自动化，TutorialMap、Main、Lvl2 各自加载、取景、记录 PIE 对象与导航，CTX_FINISH 并正常退出，没有保存地图。PIE 仅采集状态，完整玩法回归另由 -game 与包执行 |
| Windows 包 | Holo1080，新打包的 Wira.exe，1920 × 1080，RenderOffscreen，AudioMixer，独立用户目录。跳过可选练习，Main 首次死亡后 RETRY，市场码 490 → 124。解题顺序 2,0,1 / 3,4,5，每城先收齐三件再逮捕。终端提醒、继续探索、重新结算、NEXT LEVEL、MAIN MENU、三次存档校验通过 |
| 独立房间 | HoloLabD，1280 × 720，6,7,8 全部通过。3 次同帧双键，主按键 9 次 LMB 与 8 次 E，远距离左键无效，三题 H 均为 3，奖励解锁。测试等待返回稳定后才记账，3.75 秒的记录含额外等待 |
| 日志回归 | Tools/check_infrastructure.py --check-orders 验证两关各有两种完成顺序。Tools/check_holo.py 检查完整结果、三档提示、主界面、按压、成功、线索、错答与返回。Holo720、Holo1080 均通过 |

720p 的 59 次面板主按键中 LMB 34、E 25，1080p 的 44 次中 LMB 26、E 18。各房间第一次操作还在同一帧按 E。13 次双键探针均只推进一次。统计不含读牌。三块记录分别由 LMB、E、LMB 首读，E 复读不增加版本。故意错答保留原记录。Timing 的单独锁定按键这两轮均用 LMB，E 路径沿用相同入口，尚需单独在边界用 E 验收。正常自动返回实测 3.38–3.50 秒，含过场。Windows 包在 Pressure 通过后 Q 跳过，约 2.35 秒回城并拿到奖励。两轮各自含三次逮捕和七次实际拾取。没有更改门槛来通过测试。

**快速输入单项**　HoloLabD 的自动化主结果通过，但全尺寸截图编码跨过了两次按键，实测间隔 205 ms，未达到额外检查脚本的 200 ms 目标。HoloLabE 只把截图分辨率调至 800 × 450，原测试保持不变，间隔 133 ms，每次输入独立生效，三题通过。验收图片优先使用 HoloLabD 的 720p 结果。

**可复跑的检查**　从工程根目录执行。需先有对应日志和原始截图。Saved/WalkQA 下按每个 Windows 运行名隔离存档。使用 UE 的 Python 或本机 Python 3。

```powershell
python Tools/check_infrastructure.py Saved/Logs/Holo720.log Saved/Logs/Holo1080.log --check-orders
python Tools/check_holo.py Saved/Logs/Holo720.log Saved/Logs/Holo1080.log Saved/Logs/HoloLabE.log
```

**实拍索引**　查看 Wira_Project_Context 的 Screenshots/Boards.md 及 Index.json。全景 BayWide 为临时比较镜头，其余题面、按键和线索均来自真实游戏摄像机。Prior 是 12 月 17 日 Infra1080 的城市旧版。Before 是 HoloBase 的旧版取样，不计作成功路线。公开演示前避免泄露测试用解法。连续截图只表示记录了动画的若干时刻。

## 性能、光照和警告

显卡为 GTX 1650 Ti，约 4 GB 独立显存，DX12。使用 `-WiraBoardBench` 在房间入口相同玩家视角、提示前预热 1 秒，随后采样约 3 秒。数值为自动化相邻更新的墙钟间隔，单位 ms，越小越好。包含线程调度和系统负载，没有分离 CPU、GPU 或显存开销。Editor -game 为 720p、NoVSync、t.MaxFPS 0、nosound。包为 1080p、NoVSync、AudioMixer，独立列出。不同路线、分辨率和运行模式不可直接计算性能差值。

| Market 场景 | 帧间隔数 | 平均 | 中位 | P95 |
|---|---:|---:|---:|---:|
| HoloBase，旧版直接从 Main 开始 | 331 | 9.076 | 8.182 | 14.207 |
| HoloP3，首个完整原型 | 247 | 12.157 | 10.586 | 21.364 |
| HoloFinalMarket，新版直接从 Main 开始 | 224 | 13.396 | 8.248 | 46.567 |
| Holo720，教学之后 | 136 | 22.046 | 15.726 | 56.870 |
| Holo1080，Windows 包 | 180 | 16.678 | 16.677 | 17.786 |

同路线新旧中位差 0.066 ms，平均增加 4.320 ms，P95 增加 32.360 ms。本次长帧表现变差，短样本无法将其完全归因于 UI。原型后已将普通屏幕重绘频率从约 30 Hz 调至 20 Hz，非活动屏幕停用。 完整 720p 主线路径下出现过较大的帧间隔。Windows 包 Main 三个房间中位数 16.61–16.72 ms、P95 17.71–17.79 ms。Lvl2 三个房间的中位数 16.69–16.78 ms，P95 分别 49.99、43.40、42.53 ms。Timing 自动化能通过，依然应当在真机用 Stat Unit、Stat GPU 和 Unreal Insights 检查长帧。样本不足以保证持续 60 FPS。

**Main 光照**　引擎按 `NumLightingUnbuiltObjects` 标记未构建的交互。HoloBase、HoloP3 和 Holo720 的 Main 入室前和 Market 入室时都是 17,952。每轮 `DumpUnbuiltLightInteractions` 前后的灯具与 Primitive 集合相同。匹配 91 个灯具名，包括 53 个 SpotLight、35 个 RectLight、3 个 PointLight，另有 864 个不同 Primitive 记录。列表没有找到 WiraPuzzle、WiraHolo 或 WidgetComponent。没有发现 Content 下单独的 *_BuiltData 资源。通过 Unreal Python 按灯具标签逐个匹配，Main 加载的 97 盏灯中有 96 盏 Stationary。警告涉及的 91 盏全部是 Stationary 且 Cast Static Shadows 为真，例如 SpotLight7 和 SpotLight8。提示对应已有场景灯与物体之间未构建的静态阴影交互。灯具清单见导出包 Maps/Level1/Editor_Lights.json。

后续 Main 房间的读数会随流程变化，Holo720 的 Circuit、Records 是 17,968 和 17,990。Holo1080 在 Records、Market、Circuit 分别是 17,952、18,031、18,047。缺少每次状态变化的逐对象快照，不能据此断言增量来源。Tutorial、Lvl2 和独立测试模板采样均为 0。未执行光照重建，未修改全局渲染设置，未关闭屏幕警告。Development 画面左上角仍可出现红字。

**其他警告**　Cook 的最终摘要是 0 error(s)、73 warning(s)，与 InfraUAT 一致，内容包括 FString 初始化的 FText。运行时可见原有 Nanite 不支持的透明材质（例如 dumpster_closed 的 graffiti）、Interchange 材质未启用 bUsedWithNanite 而回退、创建 CrowdManager 时暂缺 RecastNavMesh。Editor 模式还报告引擎 VisionOS 平台图标缺失。测试路径未见 Wira 控制台资源加载失败或致命错误。没有对全项目每一处引用作保证。

## 变更范围与保护

- 新增 `Source/Wira/UI/WiraGlass.h`、`Source/Wira/UI/WiraHoloDisplay.h` 和 `.cpp`，以及 `Tools/check_holo.py`。
- 更新 `Source/Wira/Characters/WiraCharacter.h/.cpp`、`Game/WiraGuidance.h`、`Interaction/WiraPuzzleStation.h/.cpp`、`Interaction/WiraPuzzleRoom.cpp`、`UI/WiraAssistDisplay.cpp`、`UI/WiraRoomHUD.cpp` 和 `Tests/WiraRouteAutomation.cpp`。以上子目录相对 Source/Wira。独立测试 `Tests/WiraMarketCode.cpp` 同步新的提示措辞。
- 导出工具更新 `Wira_Context_Tools/Export.ps1`、`bundle.py`、`finish.py`、`observe.py`、`visuals.ps1` 与 Notes 下 00、02、03、04、06、07、08。更新 Docs/WIRA_*.md 与 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md。
- 备份位于 `WiraPatchBackups/Holograph_20261217_201326` 和 `WiraPatchBackups/HoloResume_20261221_105844`。没有修改城市摆放、关卡、Blueprint、队友 HUD、战斗、嫌疑人、奖励模型、调查与恢复条件、存档或输入配置。构建和测试产物独立保留。

## 开发中发现的问题

- HoloBase 记录旧版 Market，由于测试站位偏远，操作触及不到侧键，后续步骤失败。该次只用作旧外观与性能基线。按真实 150 cm 距离限制调整自动化站位，目标为距主屏 Actor 约 103 cm，不改角色射程。
- HoloP1Build 的 C2248 通过公开只读查询修复。HoloP2 的旧测试要求看见原实体按钮，世界屏幕改为发光图形和隐藏命中组件后不再成立。更新为检查可见 Widget、QueryOnly、Visibility、真实瞄准索引、输入后版本及最终解题。HoloP3 在扩展其余八题前已完成 Market，重新入室、三牌复读、错答、三档提示、解锁和实体恢复通过。
- HoloAllBuild 的 C4458 来自局部 Cursor、Slot 遮蔽 UWidget 成员。改为 SignalX、PlaybackIndex。HoloLabB 在脚下生成测试入口后超时。调整为走上前方平台，保留正式充能与权限检查。HoloLabC 通过后从实拍发现 Firewall 连线穿过状态字，已把连线收在边框之间。压力预览按 LastAction 判断限位。

## 人工复核与后续接入

1. 在 Unreal Editor 的 Content Drawer 打开 `/Game/Maps/TutorialMap`。在 Play 旁的下拉菜单选择 New Editor Window (PIE)，点 Play，再点 START。用鼠标直接转向，按 R 启动调查，完成 Patrol log 和 Uplink，站上练习平台进入 Circuit。确认说明条的 LMB / E、H 和 Q 可读。
2. 站在房间入口看整屏，靠近后将准星移到发光按键。交替按 LMB 和 E，空白处点一下，再按 H 三次看右墙。按 P 暂停并恢复。用 Q 离开，重新进入完成练习。检查没有枪声、准星不会锁死，离开后再试城市射击。用 Selected Viewport 和 Standalone Game 重复失焦、Alt+Tab 和恢复。自动化注入的轴输入无法覆盖真实桌面焦点。
3. 到 Main 调查后进入 Market，分别读取及复读 STALL、STAFF、CRATES。先输错，再按本局读取值提交。查看红色反馈、成功动画、回城和一次性奖励。到 Lvl2 在 READY 边界用两种按键尝试，并在低帧率时检查误差。用耳机复听快速连按、失败、成功和城市声音衔接。
4. 检查照明时先备份当前 Main、外部 Actor 与对应的 MapBuildDataRegistry。打开 `/Game/Maps/Main`，在 Window > Output Log 执行 `DumpUnbuiltLightInteractions`。用 Outliner 按灯具标签找到对应 Actor，在 Details 复核 Mobility、阴影和静态光照意图，并确认 World Settings 的 Lightmass 设置。若美术负责人确认该地图要烘焙，先在隔离副本选择 Build > Lighting Quality > Preview，再用 Build > Build Lighting Only。复查 Map Check、命令输出和三次恢复灯组后的实拍。不要因屏幕警告直接改全局渲染、隐藏消息或覆盖队友的灯光数据。
5. 后续手柄射线需提供控制器世界起点和方向，复用 `TraceUseRay` 的命中、距离和遮挡检查。将复检所用的射线一并传入交互入口与 Station 按键复核，避免控制器瞄准后又改用头显正前方。Trigger 与 E 共用单次提交和授权检查。先验证左右手、跟踪丢失、舒适距离、字号、抖动、误触和性能。本次仅 PC，尚未实现或验收 VR。
