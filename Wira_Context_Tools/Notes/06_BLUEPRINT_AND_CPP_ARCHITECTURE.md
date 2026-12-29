# 06 ｜ 可复用代码与关卡关系

## 第一人称控件

AWiraCharacter.PrimaryPressed 按有效房间会话区分开火与 Interact。E 复用 Interact。TraceUseRay 负责瞄准查询，Station 校验访问权限。UWiraHoloDisplay 使用同一份布局定义世界命中区和绘图矩形。WiraGlass.h 提供 Slate 图形，UWiraAssistDisplay 保留 H 分级演示。视图只读规则状态。

## 设备和控制室依赖

FWiraCaseFile.Device / DeviceMesh → AWiraFieldNode.FitMount → Refresh / PoseMount。AWiraGameMode.RegisterSolution → ApplyBanks 沿用现有恢复组。UWiraRoomHUD.GuideClock → AWiraPuzzleRoom.SetAssistTier → UWiraAssistDisplay.NativePaint。Station.GuideState 是只读来源。AWiraPuzzleGateway 在解题后驱动 RestoreDisplay 和原有返回。材质及网格在 /Game/Wira/Campaign/Foundry/，HasClearance 检查证据、谜题与入口引用。渲染与验证证据见 WIRA_INFRA_QA.md。

Source 文件夹是项目相对目录的文本快照，例 Source/Source/Wira/Game/WiraCampaign.cpp。Source/Classes.csv 给出显式继承类和头文件。另含接口 IWiraInteractable、结构体、枚举、规则 namespace、开发自动化与 Build.cs。Source/Asset_Inventory.json 给出所有普通 Blueprint、WidgetBlueprint、AnimBlueprint 和 ControlRigBlueprint 的包路径、注册表父类信息及主要音频与动画资产。

| 层 | 入口 | 设计时要保留的约束 |
|---|---|---|
| 启动 | DefaultEngine.ini、UWiraGameInstance::OverrideGameModeClass | Lvl2 原 BP_FirstPersonGameMode 在战役被覆盖为 AWiraGameMode。不能只看 World Settings |
| 布置 | AWiraGameMode::InitGame、SetupCampaign、BuildIndustrialRooms | 识别路径和 Stage，选择出生点、补碰撞、生成任务、敌人、NavMeshBoundsVolume 和工业房。复制场景需重新核对路径与阶段 |
| 规则 | AWiraMissionSetup、WiraMissionRules、WiraGameplayTypes | 类型、数量、ID 和已注册敌人都影响完成。Main 原始需要终端标志与运行时配置不同 |
| 交互 | AWiraCharacter、IWiraInteractable、AWiraEvidencePickup | 相机检测、重新校验和奖励锁是不同步骤 |
| 现场 | WiraField.cpp、AWiraFieldNode、FWiraCaseFile、UWiraDetectiveComponent | 角色持有本地调查组件。设备通过 Gateway 指向关联入口。点位与证据参数见各图 Investigation.json，进度由任务系统判定 |
| 敌人 | AWiraEnemyCharacter、UWiraCombatComponent | 主线依靠代码状态、导航与视线。不能仅凭存在 UWiraBTTask_Combat 推断地图部署 Behavior Tree |
| 解谜 | Gateway、Room、Station、Clue、WiraRoomRules、WiraGuidance | 一入口关联一房间、一个面板、一个返回点和一件奖励。房间位于城市上方约 150 m，不能把 Z 轴间距当作街道步行距离 |
| 转场 | AWiraLevelPortal、AWiraExitTerminal、BP_WiraExitScreen | 教学蓝门用 Overlap。两关通过 FindInteractionTarget 命中原机身，ResolveInteraction 分派至 AWiraExitTerminal。Playing → AwaitingDeployment → Complete → Transitioning，取消回到 AwaitingDeployment |
| 界面和存档 | AWiraPlayerController、UWiraGamePanel、UWiraRoomHUD、UWiraProgressSubsystem | UI 页、输入暂停、任务状态与存档应分别检查 |

## 已发现的 Blueprint

- /Game/Maps/BP_WiraExitScreen 的父类是 WiraExitTerminal，可在 Main 找到实例。
- FirstPerson 下有 BP_FirstPersonGameMode、BP_FirstPersonPlayerController、BP_FirstPersonCharacter、BP_FirstPersonCameraManager。存在不等于它们接管了当前战役。
- BPI_TouchInterface、UI_TouchSimple、UI_Thumbstick 是触屏相关资源。ABP_Unarmed 与 ABP_FP_Copy 是动画资源。三件 Control Rig 的完整路径见索引。
- 未导出 Blueprint 二进制或逐节点图。组件引用及类继承可供设计定位，不能据此断言所有 Event Graph 分支都可运行。

## Cyber Detective Mode 2.0

R 经 WiraScan → AWiraCharacter::Scan → UWiraDetectiveComponent::Toggle。该组件处理局部视线、焦点和视觉反馈。SetScanSource 可接收场景组件作为指向来源，FilterStrength 与 bUseOutlines 可调。未来 VR 输入可以调用同一接口，尚未经过头显测试。

| 调查阶段 | 判断依据 | 与任务的关系 |
|---|---|---|
| 尚未发现、当前可见 | 现场节点是否被识别为局部目标 | 装饰物不增加任务计数 |
| 分析中 | 有效焦点和 AnalysisProgress | 视线离开会中断，不保存部分进度 |
| 已分析 | AWiraFieldNode::IsScanned | 解读现场记录，按节点配置提示下一步 |
| 已核实 | IsLogged | 城市入口核实后才激活。训练首个节点保留 E 检查 |
| 已解决 | IsResolved 与 Gateway 关联 | 对应系统解决后显示复原，奖励另行领取 |

各关 Investigation.json 中的 file 字段来自 PIE 的 FWiraCaseFile。D 号只用来对应示意图。联动由 Gateway 和所指向的 Station 决定，不靠翻译后的标题。疑犯身份以任务已核实或已解决的相关记录为准。Main 关联 Dispatch log，Lvl2 关联 Power cable。身份信息独立于逮捕计数，调查不替代逮捕。新内容接入见 LEVEL3_DETECTIVE_MODE_INTEGRATION.md。
