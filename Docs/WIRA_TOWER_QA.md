# Wira · Core Tower 与 HUD v4.2 验收

> 2026-12-28 · 高塔与终局共用 Lvl_FirstPerson。VR 使用左腕信息及世界空间按钮。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

本页为改动前的塔内调查记录。最终战现位于 Plane23 西侧通道，地面与路径检查通过。第三关结算不再显示“下一关不可用”。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

2026-12-22 · PC · UE 5.7.4 · Wira.uproject

## 交付状态

Windows 入口为 `Saved/Wira_PC_20261222_TowerC/Windows/Wira.exe`。请保留整个 Windows 目录。自动化从同包内的 Wira/Binaries/Win64/Wira.exe 进入，使用隔离的 SaveGames。两份较早归档 Tower 和 TowerB 保留作回归参考。

[实测截图、前后对照和场景索引](../Wira_Project_Context/Screenshots/Tower/Index.md) · [部署标注](../Wira_Project_Context/Maps/Level3/Annotated_Map.svg) · [证据与目标](../Wira_Project_Context/Maps/Level3/Existing_Objectives.md)

| 功能 | 状态和依据 |
|---|---|
| 供稿地图、出生、楼梯、导航 | 已完成并运行验证。UE Editor 加载、打包版主路线、6 条完整战术路径 |
| 调查、Firewall、Memory、Integrity、奖励与恢复 | 已完成并运行验证。每处 Pad 独立授权，3 组前后画面。战斗输入拦截和离开后的战斗复用实测 |
| Scavenger 与逮捕 | 已完成并运行验证。真实地图有 1 名嫌疑人。专用场景另外覆盖命中与躲避 |
| Level 2 到 Level 3、部署、存档、重试 | 已完成并运行验证。TowerFull 跨关，TowerFinal 与 TowerFinalC 单关重试。存档为既有关卡粒度 |
| PC HUD、主菜单、战斗与 Boss UI | 已完成并运行验证。常规四图及隔离场景有实测截图，未逐一覆盖所有分辨率和视角 |
| 音乐与环境音 | 已实现，待人工试听。自动化静音 |
| 渲染与性能验收 | 部分完成。路线可完成，仍有材质警告及 Lvl2 长帧 |
| Final Boss 正式战役 | 等待外部资产。Boss VIP 与致命步枪已在隔离场景验证。未创建替代地图 |
| VR 与头显 | 本次范围外，未验证 |

## 项目保护与地图

- 回滚点 `WiraPatchBackups/20261222_123730_Tower` 包含修改前的 Source、Config、Tests、Docs、上下文和相关工具。导入清单见 imports.json。导出脚本与 F5 修复前的副本分别在 20261222_131326_TowerExport 和 20261222_173940_TowerF5。没有 Git 提交。
- `Content (2).zip` 含一张地图。以原始包路径加入 824 个此前不存在的文件，包括地图、493 个 External Actors、1 个 External Object、300 个 assets 和 29 个 LevelPrototyping 包。89 个同路径文件全部沿用本地版本，8 个 CRC 相同，81 个不同。跳过 85 个无关的模板、输入及嵌套项目文件。新增的 824 个包逐项比对供稿 ZIP，CRC 全部一致。TutorialMap、Main、Lvl2 与上次快照的 565 个地图及外部包签名一致。
- 实际关卡 `/Game/FirstPerson/Lvl_FirstPerson` 使用 World Partition。未找到独立 Sublevel。通过项目 GameInstance 的 GameMode override 使用 AWiraGameMode，未重存原图的 BP_FirstPersonGameMode 设置。沿用既有主菜单和前三张地图路径。已加入 MapsToCook。任务 Actor 在 Play 时创建。
- UE Editor 原图检查见 TowerScanA.log 和 Saved/TowerQA/original.json。加载 493 个 Actor，含 380 个 StaticMeshActor、79 盏 RectLight、4 盏 SpotLight、1 盏 PointLight 和 1 个 PlayerStart。StaticMeshActor 均有网格，未发现空材质槽、预放嫌疑人或 SkeletalMeshActor。Asset Registry 递归检查 1,084 个包，未报告缺失的 /Game 包。同名材质与供稿电脑的视觉一致性仍须确认。
- HUD 交接资料保留在 Saved/TowerQA/Soo_HUD_v4.2_Handoff。核对两份说明、六张参考图、24 组 SVG 和 PNG 后，使用 AssetImportTask 把单独的 PNG 导入 /Game/Wira/Campaign/Hud42。UI、RGBA、sRGB、NoMipmaps、Bilinear、Clamp、Never Stream。TowerArt.log 报告 VISOR_OK 24。未使用整张样图覆盖游戏。

## 实地摆位与任务

[标注图](../Saved/TowerQA/Level3/Annotated_Map.svg) · [坐标表](../Saved/TowerQA/Level3/Gameplay_Actors.csv) · [环境包与碰撞](../Saved/TowerQA/Level3/Environment_Layout.json)

按 50 cm 间距垂直采样 7,881 处。图中 +X 向右、+Y 向上，颜色表示顶层命中高度，也可能命中道具。图仅用于定位，不能替代 NavMesh。原图中未放置 NavMeshBoundsVolume。沿用项目 Dynamic Recast 运行时边界，中心 (0,1000,2300)，半尺寸 (2050,3050,840)。地面上表面从 17.00 m 升到 27.81 m，塔井底和天空球不计入游玩空间。七段局部简单碰撞衔接中央台阶、东侧楼梯和两处高层平台。低于 Z 1450 时复用带胶囊净空和地面检查的出生点保护。未改动地图几何。

| 位置 | 证据坐标 cm | 关联和反馈 |
|---|---|---|
| 安检通道 | -719, -1124, 1824 | Tower.Entry，异常通行证，Firewall 恢复访问控制并解锁 L03_01 |
| 中央数据核心 | -219, 1169, 1930 | Tower.Core，认证序列丢失，Memory 恢复认证并解锁 L03_02 |
| 服务器区 | -393, 3629, 2569 | Tower.Archive，伪造签名，Integrity 恢复司法档案并解锁 L03_03 |

- 原 PlayerStart 位于 (-1599,-1380,1852.01)，实测落地胶囊中心约 (-1599,-1380,1790.08)。穿过安检、跨桥、上中央核心和东侧平台，再沿楼梯到服务器通道。部署终端绑定最上层 Cube_004 的正面，交互点 (-1435.74,602.74,2884.81)。
- 每个调查点独立绑定一个 Gateway 和 Station。R 开 Scanner，靠近并保持无遮挡聚焦，在已解锁的 Pad 上站定。沿用原有全息面板、H 提示、LMB/E、Q 返回和奖励领取。修复时切换设备状态、屏幕标签、局部工作灯、提示音和任务计数。未引入固定解题顺序。最近的未完成目标按原短时引导显示。
- 服务器通道有 1 名 SK_Rover，250 HP、普通 10、特殊 50。配置 2 个巡逻点、2 个掩体点和 2 个撤退点。角色沿服务器层搜索，丢失视线时只选择能缩短搜索距离的掩体，撤退使用可通行目标。玩家撤下楼梯后停止跨层追击。复用原追踪痕迹、设备扫描、击倒和 E 逮捕。干扰装置飞行约 0.95 秒，前摇总长 2.45 秒。
- 保留 3/3 Codex Sphere、恢复 3 套系统、1/1 逮捕和手动 E 开启结算。Level 2 完成后可前往 Core Tower。Level 3 不配置下一张地图，Next Level 禁用，仍可继续探索或返回菜单。沿用关卡级存档与 Retry，Retry 从本关入口重新开始。没有额外的关中自动存档。
- 专属音轨为 bgm_level3_core 与 amb_level3_core。自动化使用 -nosound，音量、空间感和听感等待人工试听。

## HUD 与战斗

- UWiraGamePanel 继续负责 PC HUD 与原菜单。UI/WiraVisor.cpp 复用 ScaleBox 和 Canvas，显示面罩、20 段生命、武器、准星射线距离、任务、伤害方向和终端状态。生命、武器、战斗及任务沿用现有事件。OnImpact 和 OnVoltage 在换 Pawn 及销毁时解绑。视线、准星与短时反馈使用原 0.15 秒刷新。没有新增逐帧 UMG 绑定。
- 探索、战斗、Scanner、谜题、逮捕及 Boss 使用同一组游戏数据。Scanner 使用原调查卡。谜题中隐藏普通战斗 HUD，保留 WiraRoomHUD 与全息提示墙。常规敌人血条受距离和视线限制，倒地后切换为手铐和 E 提示。Stun Gun 使用交付线框，徒手与授权步枪采用 UMG 线条绘制。没有增加弹药、装填和热量。
- 保留 Wira 100 HP、左右拳与前踢 10、Stun Gun 15、VIP 步枪 20，以及 Mat Rempit、Cable Thief 的原伤害。Scavenger 复用现有角色、动画、追踪和非致命逮捕。Boss HUD 使用真实 500 HP、BossPhase 和 Shielded，隔离场景验证三阶段。未向前三个任务关投放 Boss 或致命武器。

## 验证范围与结果

| 类别 | 证据 | 结果 |
|---|---|---|
| 独立 C++ | Saved/TowerQA 下 4 个测试 | 均返回 0。4,328 条生产规则、三关收集与逮捕条件、九种提示与起重机路线、900 组 Market Code 和 2,700 次纠错 |
| Unreal 编译 | TowerBuild1 至 4 | 首次 C2248 为 HUD 读取受保护的 WeaponRange。改用只读 AimRange 后 WiraEditor Win64 Development 连续三次成功 |
| Unreal EditorContext | TowerRules | Wira.Rules.MissionAndCombat 成功，NullRHI。未运行人工 PIE |
| UnrealEditor -game | TowerRunA | 原图走完三套设备、H、LMB/E、奖励、逮捕、终端、继续探索、存档回读和主菜单。六条 AI 路径完整 |
| 独立战斗场景 | TowerFighter、TowerAvoid、TowerVIP | 19、11、22 项通过。含 10 普攻、50 干扰、离开范围免伤、追踪、倒地、重复逮捕拦截、Boss 护盾与重试。测试直接布置部分状态。修正测试场景误显示负关卡编号后 TowerFighterB 复测成功 |
| 实图战斗专项 | TowerBike、TowerCable | Mat Rempit 冲刺扣 40，躲开扣 0。Cable Thief 连续扣 30、30、30，三层过载后恢复 |
| Win64 打包 | TowerUAT、TowerBUAT | 首次完整 BuildCookRun 成功，2,191 个包，Cook 0 错误、73 条警告。修正 F5 后复用该次 Cook，重新 Build、Stage、Pak、Archive 成功。最终 UFS 清单包含新 DefaultInput.ini |
| 打包版主菜单 | TowerMenu | 1920×1080 的 CONTROLS、BACK、START 和 Tutorial 加载成功。未实测 QUIT |
| 打包版完整路线 | TowerFull | 首版 1280×720，从 START 到四张可玩地图，四次逮捕、十件有效奖励、九种谜题、主菜单返回。含失败后 RETRY 和第三关按 F5，均重新获得鼠标捕获。Wira.Play.MainRoute 成功。截图暴露 F5 画面问题，详见下文 |

### 主线和输入

- Tutorial 使用一题训练。Level 1 完成 Code Lock、Circuit、Records，Level 2 实际顺序为 Timing、Crane、Pressure。Level 3 为 Firewall、Memory、Integrity。首版路线的 check_holo.py 验证 42 次 LMB、32 次 E 和 11 次同时按键探测，计入训练和 F5 重试。check_infrastructure.py 验证 6 次入图，包含遮挡和站在 Pad 上激活的检查。
- 各关只解锁一次，终端按 E 才结算，三关均可继续探索并重新交互。两次 NEXT LEVEL，保存记录从 Lvl2 正确解锁 Lvl_FirstPerson，通关后四图完成，无 Boss 目的地。
- 通过 Slate 和引擎键鼠事件、路径查询与正常步行执行。保留谜题正常进出机制。自动取景镜头用于对比设备，不曾用传送跳过行走。使用独立测试存档，-RenderOffscreen 和 -nosound。没有使用物理按键、头显或音频设备。

### F5 回归

UE 5.7 的 Engine/Config/BaseInput.ini 第 43 行把 F5 绑定到 viewmode shadercomplexity，同时 AWiraPlayerController::Retry 在 UI/WiraPlayerController.cpp 第 28 行使用 F5。TowerFull 在 05:21:47.233 UTC 同一帧记录 TOWER_RETRY 和 Set new viewmode。只在项目 Config/DefaultInput.ini 减去这一个 DebugExecBindings，未改 Engine。加强 Tools/Tower/verify.py 的断言后，重新检查旧日志能检出该故障。完整路线与最终单关测试分开记录。

TowerFinal.log 为第二版 TowerB 的单关复测。F5 前已领取 L03_01，重试后任务从零开始，重新领取 L03_01、02、03。未再切换 Debug View。验证完成三组修复、Scavenger、3/3 与 1/1、终端、继续探索、再次交互、存档回读和返回菜单。实测常规活动 59 个窗口中位数 21.1 ms，谜题 42 个窗口中位数 22.3 ms。追踪干扰装置时观察到 RECENT 与信号提示局部重叠。修复前单独备份了 UI/WiraCampaignPanel.cpp 至 WiraPatchBackups/20261222_174507_TowerScanner。

### 最终版验证

- 针对 Scanner 的世界标记重叠，复用原有 Threat 文本框。仅在 Level 3 开启 Scanner 时将其从 (416,175) 移到调查卡下方 (0,220)，关闭后立即恢复。没有新增轮询，也没有调整敌人、伤害或任务条件。
- TowerBuild5 的 WiraEditor 编译成功。TowerCUAT 重新编译 Win64 游戏目标、复用 Cook 后的资源并重新 Stage、Pak 和 Archive，ExitCode 0。最终交付 48 个文件，共 1,977,652,227 字节。
- TowerFinalC.log 在最终包以 1280×720 完成重试、自由视角、三个谜题、六条导航路径、追踪、逮捕、终端、继续探索与返回菜单。Tools/Tower/verify.py 通过。没有切换调试渲染，也未触发跌落保护。第二次经过安检时重置后重新取得 L03_01，单次任务仍为三枚球。常规活动 55 个窗口中位数 16.8 ms，谜题 41 个窗口中位数 19.3 ms。Scanner 开关的短时固定采样均为 16.8–17.2 ms。仍有 180 条 LogStaticMesh、8 条 LogMaterial、1 条 CrowdFollowing 和 1 条重试载入时的 Walking 时间步警告。
- 首版的完整路线用于证明跨关流程。后两次修正的范围是项目 F5 快捷键和塔内 Scanner 文本坐标。最终归档单独从第三关进入测试，未在最终归档从 START 重跑全部流程。

- TowerVisual.log 为同一最终归档的 1920×1080 单关测试。无重试地收集三枚不同球，六条路径完整。Wira.Play.MainRoute 与 verify.py 均通过。常规活动 54 个窗口中位数 22.7 ms，最慢 79.0 ms，谜题 32 个窗口中位数 29.5 ms。固定视角下 Scanner 关、开分别为 20.03、20.36 ms。日志有 90 条 LogStaticMesh 和 4 条 LogMaterial 警告。
- 已复核 720p 和 1080p 实图。1080p 同屏的 RECENT、HOSTILE 和攻击警告可分辨。调整后两次截图均未同时捕获 SCANNER SIGNAL AVAILABLE 和 RECENT。位置已改，仍需在装置飞行过程中用 R 持续扫描并观察同时出现的瞬间。

## 更新上下文

重新导出时先生成当前地图和独立 QA 存档的真实测试记录。保留前版 Wira_Project_Context 以便比对。当前会话在项目目录使用以下命令生成全新暂存目录。再次执行需更换未使用的目录名。该脚本会检查地图签名、主线、截图、文件格式、配置隐私及 ZIP 完整性。地图或证据变化时先重新采集对应数据。导出包含精简源码与配置、测量图、历史截图及本轮运行图，不含二进制素材和原始存档。

```powershell
python -B Wira_Context_Tools/tower_snapshot.py prepare TowerRelease TowerFull TowerFinalC TowerBuild4 TowerUAT TowerBUAT TowerRunA TowerViews TowerScanA TowerArt TowerFighterB TowerAvoid TowerVIP TowerBike TowerCable TowerRules TowerMenu TowerFinal TowerBuild5 TowerCUAT TowerVisual
```

## 性能与风险

- GTX 1650 Ti，D3D12，1280×720，Development。Tools/Tower/frames.py 按相邻 WALK_POS 日志的时间和帧号估算每 1.4–2.1 秒窗口的平均帧时间。剔除跨场景、跨活动和过长窗口。数据含自动化、截图和帧率限制，不能代替 GPU profiler 或最低帧率。
- 首版 Tutorial 行走等常规活动的 49 个窗口中位数 16.8 ms，Main 的 62 个窗口为 19.2 ms，Lvl2 的 60 个窗口为 27.1 ms。Lvl2 最慢行走窗口为 65.6 ms，结束在约 (-1270,4410) cm。Lvl2 谜题的 29 个窗口中位数 19.2 ms。入口固定镜头 Scanner 关与开各约 1.5 秒，分别 92.9 和 97.5 ms。不能据此归因于 Scanner。日志还有 PSO 创建卡顿。优先用 Unreal Insights 复查 Lvl2。
- 首版 Cook 警告均为 /Game/Maps/Main 的 FString 初始化 FText。未对地图进行批量 resave。首版运行日志中 LogStaticMesh 1,167 条、LogMaterial 18 条，包含重复加载的 Nanite 半透明限制（如 dumpster_closed 的 graffiti）和 glTF M_Default、M_ClearCoat 的 bUsedWithNanite 警告。只对塔内两类共 9 个组件在运行时禁用 Nanite，未改共享 Mesh。仍需美术复核。
- 首版有 5 次 CrowdManager 初始化时未找到 RecastNavMesh 的警告，首次切入塔内有 1 次 Walking 子步超限。六条后续导航路径均完整，未在主路线触发坠落恢复。不能据此保证所有护栏、台阶和逆序路线都安全。
- 首次 UAT 的 PowerShell 归档参数被当成字面目录名，留下一份约 1.98 GB 的首版副本于 `D:/EpicGames/UE_5.7/$archive/Windows`。已核对回拷到项目的 48 个文件长度。最终版本使用明确的项目内路径。没有清理外部目录。

## 改动索引

| 位置 | 文件与内容 |
|---|---|
| Content | 原始关卡与配套包、24 个 Hud42 纹理，保留原有 Blueprint |
| Config | DefaultGame.ini、DefaultInput.ini |
| Source/Wira/Game | WiraCampaign.cpp、WiraField.cpp、WiraGameMode.cpp、WiraMissionRules.h |
| Source/Wira/AI 与 Characters | WiraEnemyCharacter.cpp/.h、WiraSignatures.cpp、WiraCharacter.cpp |
| Source/Wira/Combat 与 Interaction | WiraCombatComponent.cpp/.h、WiraDetectiveComponent.cpp |
| Source/Wira/UI | WiraCampaignPanel.cpp、WiraGamePanel.cpp/.h、WiraStyle.h、新增 WiraVisor.cpp |
| Tests | Source/Wira/Tests/WiraRouteAutomation.cpp、Tests/WiraCampaignCollections.cpp |
| Tools | check_holo.py、check_infrastructure.py、Tower 下的 survey_tower.py、views.py、placement.py、import_visor.py、verify.py、frames.py、resize.ps1 |
| 导出与文档 | Wira_Context_Tools/finish.py、tower_snapshot.py、Docs/WIRA_*.md、Wira_Project_Context/ 与 ZIP |

## 人工复核

1. Unreal Editor 中打开 **Content Drawer → Content → FirstPerson → Lvl_FirstPerson**。在 **Play** 下拉菜单选择 **Default Player Start** 和 **New Editor Window (PIE)**。测试实体鼠标自由视角、P 暂停、Resume 和 F5 前后光照。
2. R 开 Scanner，依次试未授权的 Pad、验证后上 Pad、Q 提前返回、再次进入。先做中央或档案区再回访安检，检查折返指引及高架通道边缘。
3. 服务器通道按 1 选择 Stun Gun。看到预警后走出危险圈。击倒后靠近按 E，确认逮捕只记一次。留一枚球到达顶部终端检查锁定，补齐后按 E 结算。选择 **Continue Exploring** 后再次使用终端。
4. 运行 Windows 入口，点击 **START**。用实际显示器与耳机确认设备修复、Signal Disruption、关卡音乐、玻璃、角色握姿和亮度。建议在 Lvl2 控制台用 `stat unit` 和 `stat gpu` 确认 CPU 或 GPU 瓶颈。
