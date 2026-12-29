# Core Tower 接入指南 · 2026-12-17

适用 UE 5.7.4 和现有 Wira 项目。当前生产地图止于 Lvl2。以下是拿到队友地图后的接入工作，未创建第三关，也未预设地图名、出生点、嫌疑人或灯具坐标。

## 2026-12-21 全息面板接入

- 独立房间已使用正式 Station、Gateway 和 Room 在引擎模板完成 Firewall、Memory 和 Integrity。日志 HoloLabD 仅验证三个临时房间，未增加生产关卡。请勿把实验入口或测试坐标复制到正式场景。
- 每个 Station 设置对应 PuzzleKind、PaletteMaterial 和独立的 CodexSphere 奖励。奖励使用唯一 CodexID，启用 Start Locked 和 Hide While Locked。MissionSetup 使用 CollectionStage 3。保持 Evidence Required 与任务引用，避免同一房间由多个入口重复解锁。
- 在前方留足可走空间，入室先能看清约 2.2 m 宽的整屏，走近后能让每个按钮的命中点位于角色中心 150 cm 内。检查门框和装饰没有抢占 Visibility trace。右墙 H 的位置取决于 Room，不能被额外摆件遮挡。
- `UWiraHoloDisplay::Mount` 在首次入室按类型装配屏幕。确保 Cook 包含 `/Game/Wira/Campaign/Foundry/M_AssistGlass` 与现有房间资源，无需手摆额外 UMG 或绑定新的输入事件。瞄准并按 LMB 或 E，测试两键同帧、远距离、墙体阻挡、播放中的 Memory、H 三档、Q 和奖励。验收证据见 WIRA_HOLO_QA.md。

## 现场安装与证据门槛

1. 在目标地图实测表面和返回路线。用 Details > Investigation > File 填写稳定的 EvidenceID、EnvironmentGroup、MountReference 和 Fault。MountReference 记录实测组件标签。当前安装件按测量位置固定在静态结构上，移动父结构后须复核。动态结构需要绑定真实父组件。
2. 对每个正式入口开启 Details > Gateway > Evidence Required，从唯一的证据节点指向该 Gateway 并开启 File > Requires Verification。PuzzleIndex 必须等于相应 PuzzleKind 的整数，Firewall / Memory / Integrity 分别为 6 / 7 / 8。保持 Station.SessionGateway 与 Room.Station 的反向链接。节点经 RegisterFile 注册，HasClearance 核对关联和已核实状态。RevealSeconds 可设 0.5–1.0 秒。站在平台上核实须先离开。
3. 表面安装使用非空 MountReference。选择 Legacy、DeviceMesh、MovingMesh，填写局部 DamagedPose、RestoredPose、DisplayOffset、ScanOffset、ScanExtent，单位 cm。+X 面向玩家。留出 ScanOffset 的可见射线和玩家通道。移动部件不做动态阻挡。用 R 测试实际遮挡和投影追踪，H 验证导航。未来 VR 可从 SetScanSource 接入追踪原点，投影和舒适性还需真机验证。
4. 解题事件经 Station 调用 RegisterSolution。通用分支可更新节点的可动件。第三关仍须依据实图将 EnvironmentGroup 映射到该图灯具和机械组件，接入 Stage、导航与任务统计，验证 Retry、回城、结算和 Cook。Main 与 Lvl2 仍复用 ApplyBanks。核实本身不触发复电。

## 原有落地式设备参考（MountReference 留空）

1. 在 Content Drawer 导入队友的关卡和依赖，先用 Reference Viewer、Map Check、World Settings 检查 GameMode Override、PlayerStart、World Partition、导航和碰撞。保留原图，先做版本备份。不要运行 clean_maps.py。
2. 在 Place Actors 找到 WiraFieldNode，放置 AWiraFieldNode。局部 +X 朝玩家，原点放在地面上方约 90 cm，向下的 Pawn trace 要能命中平地。每个节点至少留出正面 1.5 m 操作区。已有场景采用 WiraField.cpp 的 SetupField 动态创建，不能再放同 ID 实例。
3. 在 Details > Investigation > File 中填写全关唯一且稳定的 EvidenceID，另填 CaseID、ObjectiveID、EnvironmentGroup、Title、ShortDescription、Analysis、Report、Completion。不要用 PIE 的实例名存档。按需要填写 SuspectID。bInspect 决定是否需要 E，bRequired 只记录意图，实际门槛在 GameMode。Category 使用现有 EWiraScanKind。bHighlight 控制标记。FocusSeconds 默认 0.85，RangeCm 默认 1150，必须保持可见。
4. 在 File.Device 选择 EWiraDevice，或在 File.DeviceMesh 引用已有 Static Mesh。默认件位于 /Game/Wira/Campaign/Foundry/，网格名和可动件见 WIRA_CHAMBER_QA.md。自定义静态设备可选 Legacy 加 DeviceMesh，原点/正面要兼容屏幕，设置 OfflineLabel、OnlineLabel。Legacy 不指定网格会保留原面板。配有可动件的枚举按原模型尺寸配合，不能随意互换。确认无悬空、无触发重叠，正面能用 E，侧面不挡道路。配置 Gateway 指向相应 AWiraPuzzleGateway。
5. 玩家复用 UWiraDetectiveComponent，bUseSignals、SignalRangeCm、FadeSeconds、CueVolume 分别控制弱信号、搜索半径、淡入和声音。保持 WiraScan 映射 R，r.CustomDepth=3。AWiraGameMode 的 NearGuidanceCm、GuidanceMarginCm、BearingSeconds 控制 1000 cm、75 cm 和手动 8 秒。不要把远处扇区用作交互命中。Check IsLogged 与 IsResolved 分开，核实不等于修复。

## 三组入口与控制室

1. 只放一个 AWiraMissionSetup，CollectionStage 设为 3。为每个房间各设置一个 AWiraEvidencePickup，选择 CodexSphere，CodexID 在本关唯一，bStartLocked 打开，奖励放在入口旁的安全地面上。不得在多个 Station 之间共享奖励。
2. 逐组设置 AWiraPuzzleStation.PuzzleKind、Reward、SessionGateway。第 1、2、3 组分别用 Firewall、Memory、Integrity，对应枚举整数 6、7、8。Guards 只填确有前置要求的对象。MemorySignalSeconds 默认 1.0。AWiraPuzzleGateway 的 Station、Room、ReturnPoint 都必须有效，CollectionStage 为 3，EntranceNumber 为 1、2、3，SuccessSeconds 默认 3。ReturnPoint 使用入口触发区外地面上的 TargetPoint，不能按胶囊中心高度放置。
3. AWiraPuzzleRoom 的 Station 指回同一台设备，CollectionStage 为 3，填写 RoomTitle，启用 bUseChamberKit，PaletteMaterial 复用 /Game/Wira/Rooms06/M_WiraPalette。沿用现有房间局部坐标布局，玩家从房间中心前方约 80 cm 面向 +X，Station 在 X 约 350 cm 处朝向 -X，右侧是局部 +Y。若旋转整个房间，Station 与相关对象必须一起变换。用 IsBuildAreaClear 排除已有几何重叠。确保远端房间、入口、返回点及奖励的 World Partition 加载策略与现有关卡一致。
4. 右墙 AssistLocation 默认 (95,620,158) cm，UWidgetComponent 朝局部 -Y，1200×540，比例 0.45。AWiraPuzzleRoom.InstallKit 首次访问时装配，UWiraAssistDisplay 按 PuzzleKind 读取 Course 和实际 GuideState。不要另加第二个 H 绑定或独立进度时钟。CueVolume 控制本房间。网络机柜展示十字翻转，回放屏展示时序，取证柜展示三项验证。没有需要导入的视频或 Widget Blueprint。
5. 在 Source/Wira/Game/WiraField.cpp 将新关卡纳入 SetupField、RegisterSolution、ApplyBanks、ReportRestoration，以及现有 CampaignStage、关卡序列和任务条件。当前街区自动恢复只接受 Stage 1 和 2。新关需根据实际地图建立 3 个唯一组，从真实可用设施选择设备与灯，保持 Station、SessionGateway 和 EvidenceID 一一对应。复用 SolvedSystems 去重和 AWiraFieldNode.Refresh(组已完成,案件状态)，避免仅凭 bInspect 或 EnvironmentGroup 字符串直接切灯。回城成功才解锁拾取。将实际地图加入 Packaging 地图清单，核对 AlwaysCook 依赖。

## 验收和 VR 准备

用 Tools/Build.ps1 串行构建 WiraEditor。先在 Standalone 逐个走到设备，用 R 验证无遮挡与遮挡差异。进房测试待机、H 三次、Q、重进、错答、成功 3 秒与 Q 跳过。特别检查 Memory 播放期间不提示答案。按不同顺序完成，回城后只允许拾取一次，检查灯组、Retry、单嫌疑人、关卡出口和包内引用。第三关必须另行扩展 WiraRouteAutomation 的地图识别、导航点和真实输入解法，再从 START 跑到最终结算。

VR 仍未集成。需要验证双眼字体可读性、实际墙距、控制器射线和按键别名、舒适转向、遮挡与 GPU 帧预算。先在 PC 验收，避免把键盘提示、屏幕空间滤镜或固定鼠标输入直接当作 VR 支持。
