# Wira · 在 Unreal Editor 调整现场位置

## 原理和适用范围

PC 和 VR 共用 AWiraGameMode::SetupField 与 WiraPlacement::Apply。项目保留原始坐标、Main 已放置的 Actor、远端 Puzzle Room、谜题规则、证据 ID、Codex ID、修复分组和任务引用。原地图中没有新保存的标记。可以按需在编辑器当前关卡添加一组 TargetPoint，缺少整组时游戏继续使用原位置。

|打开的地图|Outliner 分组|关联|
|---|---|---|
|/Game/Maps/TutorialMap|Tutorial_Patrol_Placement，Tutorial_Uplink_Placement|Patrol 只有日志与本地信号灯。Uplink 有训练电路，Training_01 仍由逮捕解锁|
|/Game/Maps/Main|L1_Puzzle01_Placement 到 L1_Puzzle03_Placement|Code Lock、Circuit、Records|
|/Game/FirstPerson/Lvl2|L2_Puzzle01_Placement 到 L2_Puzzle03_Placement|Pressure、Timing、Crane|
|/Game/FirstPerson/Lvl_FirstPerson|L3_Puzzle01_Placement 到 L3_Puzzle03_Placement|Firewall、Memory、Integrity|

## 放置步骤

1. 先保存手上已有的工作。打开 Wira.uproject。确认 Edit > Plugins 中 Python Editor Script Plugin 已启用。若刚刚启用，请重启 Editor。
2. Content Drawer 中打开上表任意一张地图。停止 PIE，确认编辑的是 Persistent Level。对 World Partition 地图，先在 Window > World Partition > World Partition Editor 载入准备修改的区域，避免对着未载入的路面定位。
3. 在 Tools > Execute Python Script 选项目中的 Tools/SharedXR/place_markers.py。脚本先备份磁盘上的地图和存在的外部 Actor 包，再添加不参与游戏显示的 TargetPoint。脚本不会保存关卡。若同名标记已经存在，请直接修改，脚本会拒绝重复生成。
4. 在 Outliner 搜索 Placement。展开 Wira/Placements 下的目标组。选中子项，按 F 聚焦。若看不见图标，关闭 Game View（G），打开 Show > Sprites。Details > Transform 切换到 World 坐标后调整 Location，单位为 cm。证据和入口也可以改 Yaw。保持比例 1，避免旋转 Pitch 或 Roll。组根用于整体移动多个点，单点调整请选具体子项。
5. EvidenceMarker 对应调查设备中心。先检查设备朝向和安装面。GatewayMarker 放在可站立地面，ReturnMarker 也放在地面，系统自动叠加实际 Capsule 高度。两者平面距离至少 190 cm，返回点应位于垫外。RewardMarker 是拾取物中心，保证有人能在 150 cm 内靠近。RestorationTarget 控制本地显示灯位置，Tutorial 和 Main 使用 LocalIndicator，工业区和高塔使用工作灯。原街区灯组仍按相同 EnvironmentGroup 恢复。
6. 不要复制标记、拆除父子关系、改 Tags、删除原 Gateway 或移动远端谜题房。每个子项通过 Tags 关联地图、序号、Evidence ID、Codex ID、供电组及谜题类型。显示名称可以改，关联由 Tags 控制。保留 Is Spatially Loaded 关闭。
7. Play > Selected Viewport，打开 Window > Output Log，过滤 WIRA_PLACEMENT。bound 表示读取了该组。REVIEW 表示需要现场复核。先看 clearance，再看约 3 秒后的 navProjection。按 P 查看绿色 NavMesh，再用正常输入走到设备，验证墙体遮挡、扫码、解锁、入室、提前返回、解题、拾取、恢复和任务计数。重复一次 VR Preview 检查头部和手部空间。
8. 如果有位置不妥，停止 PIE，使用 Edit > Undo 或修正子项。遇到脚本中途失败，先撤销本次事务。确认满意后才使用 File > Save Current Level，在 Save Content 中核对关联地图和 External Actors 后保存。需要发布时重新 Cook 和 Package。

## 检查边界

代码对改动位置检查地面坡度、Capsule 空间、约 178 cm 高处 14 cm 半径的头部探测、接近位置、交互视线和回程距离。重名、缺成员或编辑后的关键检查失败会保留该组默认位置。导航投影是延迟诊断，不能证明路线全程可达。朝向错误、穿墙安装、实机双眼遮挡和玩家身高差异仍需试走。原坐标不因检测结果自动改变。

模板位于 Tools/SharedXR/Placements，按 0 到 3 对应上表。它们来自开发版的 -WiraPlacementAudit 运行记录。若以后调整默认关卡，先用该参数实际载入受影响的关卡，在 Saved/PlacementAudit 对照 TSV，复核 ID 和位置再更新模板。不要在已有项目中运行旧地图重建脚本。

## 归档复核 · 2026-12-28

XRMarkersA.log 使用 Unreal Editor Python 在临时载入的 TutorialMap、Main、Lvl2 和 Lvl_FirstPerson 中分别生成 9、18、18、18 个 TargetPoint，检查父子、身份、持久加载标记和重复创建保护。共 63 个临时对象，未保存。预设从 Tools/SharedXR/Placements 提供，导出包中的 Source/Placements 为便于对照的 CSV。请以游戏工程中的 TSV 和原关卡位置为准。
