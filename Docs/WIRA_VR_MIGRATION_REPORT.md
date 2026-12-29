# Wira · PC 与 VR 共用项目迁移记录

2026-12-28，UE 5.7.4，Wira.uproject，Game Pro MIGRATE。此报告记录软件实现，设备验收单独列在 [测试清单](WIRA_VR_TEST_CHECKLIST.md)。本轮没有真实头显、立体画面或独立 Android 运行证据。

## 迁移边界

- 继续维护同一套 Source/Wira、Content、地图和任务数据。AWiraGameMode 仍负责关卡、证物、部署和终局。AWiraCharacter 的共享 Interact 和 TraceUseRay 继续检查距离、遮挡与任务状态。AWiraVRCharacter 提供手柄输入、瞄准来源、VR 移动和显示。保留 AWiraVRGameMode、已有 UWidgetComponent / UWidgetInteractionComponent 菜单、OpenXR、XRBase 和默认 PC 键鼠路径。
- 默认 Windows 使用原启动方式。-vr -WiraVR 明确请求 VR，切图继续传 WiraVR=1，Android 请求 VR Pawn。VR 启用与真实设备连接属于不同检查项。重试、关卡交接和 Boss 仍使用共享进度。新增舒适度选项保存在当前 GameInstance，不更改原有 SaveGame 结构。
- 本轮开始时备份已有源文件、配置、记录、工具和旧上下文到 WiraPatchBackups/20261228_011734_SharedXR。Saved/SharedXR/baseline.json 记录文件摘要。Saved/Logs/XRPreserve.log 复核 5 个 .umap 和旧 Windows 包 49 个文件，另按已有导出清单核对含外部包的关卡集合。未复制整个 Content。原正式存档最后写入时间早于本轮，未纳入初始哈希。自动路线显式使用 -WiraRouteTest -WiraSaveProbe，写入独立的 QA 槽。

## 实际改动

|范围|源文件与结果|
|---|---|
|选择与持久状态|Game/WiraCampaign.cpp、WiraProgressSubsystem.h、WiraFinale.cpp。保留现有 PC 选择和解锁条件。解除 CanStartFinale 对 VR Pawn 的显式排除。VR 在原高塔终局场地对齐位置，不设置玩家头部朝向。|
|角色|Characters/WiraCharacter.h 和 .cpp、WiraVRCharacter.h 和 .cpp、WiraXRUse.cpp、WiraXRTools.cpp、WiraXRDisplay.cpp。控制器姿势驱动手部、装备、射线、腕表、空间提示和触觉请求。支持 LocalFloor、坐姿偏移、Snap 与 Smooth、重新定位和追踪丢失时取消交互。|
|手部资产|读取已有 Wira 手部和动画源，在 Blender 裁分左右手，由 Unreal Python 导入 Content/Wira/Campaign/Combat/SK_XRLeft、SK_XRRight 和各自 Skeleton，使用 M_Hero。每侧 4 根骨骼、7 个 Morph Target。基础开手、Rest、Fist、Sidearm、Bullpup、Support、Point、Press 混合。需要实机核对不同控制器的轴向、袖口、比例和握把。|
|战斗|Combat/WiraCombatComponent.cpp。沿用 TrackedPunch、现有冷却、伤害数值、墙体判定和反馈。按握持状态、局部速度、前向位移和有效跟踪判定左右拳。踢击由 A 执行。枪口源自实际武器，步枪依旧需要终局授权。保留敌人的技能、受击、灯光、空间音频和世界预警。|
|调查和房间|Interaction/WiraDetectiveComponent.cpp、WiraPuzzleGateway.cpp。左手扫描并使用，右手操作原有控制面板。保持调查时长、IDs、交互距离、提示升级、提前返回与奖励锁。沿用入室淡入淡出和安全位置检查。VR 返回时不强制转头。|
|UI|UI/WiraCampaignPanel.cpp、WiraGamePanel.h 和 .cpp、WiraRoomHUD.cpp、WiraHUD.cpp。跳过 PC 屏幕准星与扫描绘制。手腕、目标文字和手边控件显示当前信息。暂停与结算使用世界空间按钮、原按钮贴图和 M_AssistGlass。按开始时视线和遮挡选择面板落点，重新追踪时重新定位。|
|放置|Game/WiraField.cpp、WiraPlacement.h 和 .cpp。可选的 TargetPoint 组读取已有资料，未添加组时保持原坐标。标记面向编辑器，不生成新的敌人、证物、奖励或解谜房。详见 [放置指南](WIRA_EDITOR_PLACEMENT_GUIDE.md)。|
|配置、检测与工具|Config/DefaultInput.ini、Config/Android/AndroidEngine.ini、AndroidGame.ini。Tests/WiraRouteAutomation.cpp 和 WiraXRFlow.h 仅在 Development 自动化中提供手柄姿态与输入适配。Tools/SharedXR 中提供手部处理脚本、标记模板、编辑器校验、Windows VR 启动脚本和日志复核。Wira_Context_Tools/finale_snapshot.py 同步新手套、源码、坐标和报告。|

没有追加剧情 MP4、修改原敌人动画、重建九个谜题、重置任务条件或另建项目。没有保存原有 Blueprint 与地图的修改。

## 发现和修复

- 首次增量编译有 Rifle 局部变量遮蔽以及测试分支 UE_LOG 宏作用域错误，分别更名和增加明确的作用域。XRBuildN.log 是后续完整源码 Editor 目标编译结果。
- 组件射线已写入 ImpactPoint，但 bBlockingHit 为 false，导致按钮没有 Hover。TraceMenuRay 只在真实的 WidgetComponent 命中后补全阻挡位。XRTitleB.log 与 XRSliceC.log 记录不同入口的成功点击。
- VR 原先遗漏扫描对象名称，后来加入 Mark.Label 和当前状态，只有真实证据分析时显示百分比。修正设备或轨迹也关联同一目标时的姓名优先级。
- 移除 VR 画面里的 PC 准星。将装备文字移开射线中心。对着终端低头时旧菜单可能在墙后或偏暗，改为打开时测距并使用不受环境光控制的材质。结果页隐藏不可用按钮，舒适选项保留在 Pause。
- 测试路线的手铐动作和 HUD 刷新不同步，已从实际握下 Grip 开始计时。保留逮捕计数、HUD 文本和重复逮捕检查。同步载入较慢时，9 秒的菜单超时仅检查是否仍在旧世界。保留独立的整步超时。
- 位置检查标出 Main 中 Aid.Receipt 的 GatewayMarker 及 Aid.Fault 的 GatewayMarker、ReturnMarker。三个位置在原路线可使用，检查器对修改后的地面高度和净空比较保守。若要移动请按指南复测。未因此重排原场景。

## 验收入口

[操作说明](WIRA_VR_CONTROLS.md) · [测试与未验收项](WIRA_VR_TEST_CHECKLIST.md) · [性能与 Android 安装](WIRA_VR_PERFORMANCE_REPORT.md) · [七段剧情计划](WIRA_CINEMATIC_INTEGRATION_PLAN.md)

## 平衡与输入复核

|核查对象|读取结果|证据|
|---|---|---|
|左右拳、脚踢|10、10、10。KickTravel 为 80 cm，受实际碰撞约束。|WiraCombatComponent.h 的 PunchDamage、KickDamage 和 KickTravel。XRVR1.log 的 XR_SIM_PUNCH 与 XR_SIM_KICK 记录训练目标 HP 100 → 90 → 80 → 70。这是脚本提供的手部轨迹。|
|Stun Gun、Bullpup|15、20。普通敌人走 ReceiveStrike，步枪检查 Authorized 和 LicensedBoss。|WiraCombatComponent.h 和 .cpp 的 FireFrom、ClaimRifle、SweepAttack。|
|Mat Rempit、Cable Thief|HP / 普通 / 特殊分别为 200 / 10 / 40 和 200 / 10 / 30。|XRVR1.log 中 FIGHTER kind=1 和 2。|
|Scavenger、VIP|250 / 10 / 50 和 500 / 15 / 50。|XRTowerA.log 中 FIGHTER kind=0 和 3。|

本机 OpenXRInput.cpp 根据 Input Mapping Context 配置选择 BuildEnhancedActions 或 BuildLegacyActions。当前沿用项目的 ActionMappings、AxisMappings 和 OculusTouch 键名。WiraVRMenu 在 AWiraPlayerController 中绑定，其他 VR 操作在 AWiraVRCharacter 中绑定。未在真实 Runtime 上验证驱动生成的绑定，也未主动切换系统 Runtime。未来若启用默认 Enhanced Input Mapping Context，请先复测这些实际设备绑定。

## Windows 首轮复核

XRUAT1.log 的 Win64 Development 构建与归档成功，耗时 3 分 47 秒。Cook 汇总为 0 错误、73 警告，涉及 Main 原关卡由 FString 初始化的 FText。未为消除警告而重存地图。两个目录内 Windows payload 的 48 个文件逐一比较 SHA-256 一致。主程序位于 Wira/Binaries/Win64 下，第一版摘要为 f517f846a7ed636a4340d6c9d62e43eee9c33db3f358fe3c5c375c7d66c0244a。

第一次打包模拟 XRVR1 在 Level 2 的 Engage 超时。记录显示进入该步约 27 秒时 Cable Thief 播放 A_Fin_Cable_Kneel。角色开始靠近，29 秒时止测。这个步骤原有计时同时包含接近、扫码、14 次命中、触电停顿、再次靠近及上铐。保留失败日志，只对模拟工业区该步使用既有 52 秒上限，未改敌人生命、眩晕、冷却、计数或接近条件。

通过 WalkStart 与 CaseAnalyse 截图观察到亮路面上浅色腕部文字对比度偏低。第二次备份位于 WiraPatchBackups/20261228_101448_XRReview。为 VR 腕部和装备提示添加依文本宽高变化的深色底板。底板无碰撞和阴影，随手部显隐。模拟器调整左手观察点，真实手柄依旧由追踪系统定位。

## 复测和问题范围

- 第一版和第二版归档已分别移至 Saved/SharedXR/Candidate01 和 Candidate02。XRPC1、XRPC2 两次独立打包 PC 自动路线均完成。均通过 Tools/Finale/check_route.py 及 Tools/SharedXR/check_run.py 检查。首轮 XRPC1 运行期间也执行过后续 Editor 编译，性能参考应使用没有同时编译的样本。
- XRBuildO 因 GetAttachChildren 的 TObjectPtr 元素无法推导 auto* 而报 C3535，改为 USceneComponent* 后 XRBuildP 成功。XRUAT2 的共享 Windows 包 48 个文件内容一致。手持装备与左腕文字有深色衬底。真实双眼可读性仍需验证。
- XRVR2、XRVR4 的双拳及踢击分别成功，接着在距训练目标约 81–83 cm 处停止推进。两次都只记录到两次 Stun Gun 命中特效。WiraCombatComponent::FireFrom 仅在 Connected 且没有护盾拦截时生成该特效，无法据此确定实际扳机次数或未命中的原因。XRVR3 相同设置下打出五次命中并完成教学，随后在 Main 的第 678 帧日志时间跳过 1,781 秒，UE 报告 very large delta，下一帧自动化超时。三次均保留失败状态。
- 第三次范围复核前备份位于 WiraPatchBackups/20261228_111742_XRRange。测试在近距离目标生命值不再变化超过 2.1 秒时，使用既有移动输入主动后退再瞄准，记录手部、枪口和射线命中组件。未改动正式玩家位置、武器射速、敌人抗性、碰撞检查、任务成功条件或教学超时。正式 VR 在装备因遮挡而隐藏时显示退手提示，并把 Scan with R 适配为 Scan with X。XRBuildQ.log 记录 Editor 目标成功。
- 额外备份与历史版本均保留。手部工具为 Tools/SharedXR/hands.py 和 import_gloves.py。创建标记使用 place_markers.py，临时验收使用 test_markers.py。模板为 Placements/0.tsv 至 3.tsv。QA 日志检查器为 check_run.py，PCVR 启动使用 Launch_Wira_VR.cmd。实际控制表见 WIRA_VR_CONTROLS.md。

## 归档复核 · 2026-12-28

WiraEditor 的 XRBuildS 和 Windows Development 的 XRUAT5 构建成功。XRPC5 为打包 PC 自动输入，XRVR7 为打包 VR 模拟输入。两条路线均从 START 完成教学、三个章节、Boss 失败重试、胜利及回主菜单。通过日志检查，未连接 HMD。Windows PCVR 实机、VR Preview、Quest 构建安装与设备性能均未验证。

- PC 启动文件为 Saved/Wira_PC_SharedArchitecture/Windows/Wira.exe。PCVR 使用 Saved/Wira_VR_PC/Launch_Wira_VR.cmd，启动前先确认 Runtime、头显和手柄均已就绪。两个目录都应完整保留。Development 可执行文件在 Windows/Wira/Binaries/Win64/Wira.exe。同一份项目编译出一个 Win64 游戏，运行参数决定模式。启动脚本未在物理头显上执行。
- XRUAT3 完成全部 Cook，0 错误、73 条 Main 的 FText 警告。XRVR5 路线仅在教程与第一关通过。训练中 HP 停在 40，距离 82.9 cm，手部和枪口净空均为 1，枪口射线指向 Level1_Current_Street_node_65。后撤至 197.2 cm 后重新瞄准，射线命中嫌疑人 CollisionCylinder，HP 降至 25、10、0。没有放宽遮挡判定。在实际设备上仍需验证握持、近距离和手腕读数。角色不会替玩家自动后撤。
- 该轮在 Level 2 站着承受三次 Voltage 后死亡，保留 WALK_FAIL。复核 AI 的 EWiraMove::Voltage 蓄力与半径后，在自动化模拟中加入后撤和重新接近。仅修改 Source/Wira/Tests/WiraRouteAutomation.cpp，备份为 WiraPatchBackups/20261228_112926_XRVoltage。敌人、移动速度、任务和伤害规则未改。前一版归档保存于 Saved/SharedXR/Candidate03。
- XRBuildR 通过 Tools/Build.ps1 构建 WiraEditor Win64 Development。XRUAT4 重建 Win64 Development 目标并使用 -skipcook 复用 XRUAT3 关卡和资源，重新 Stage、Pak、Archive，退出码 0。PC 与 VR 归档中 48 个 Windows 文件逐一比对 SHA-256 相同，共 2,034,772,442 字节，不含启动脚本。游戏模块摘要 bf2123583cd484b058ad6ab8ec681637accc95c8b46c18bc4ef50cdc738e2c95。
- XRPreserve2 和 XRPreserveFinal 再次比对原稳定归档 49 个文件、5 张地图、工程描述文件和外部关卡包。还应单独复核头显上的设备按键、双眼、音效和舒适性。记录见 [设备清单](WIRA_VR_TEST_CHECKLIST.md)。

## 腕部提示板修订和最终归档

- 观察 XRVR6 的 HoloPlay0 和 HoloPlay5，发现房间中左腕两条提示随场景变暗。之前截图留在 Saved/WalkQA/XRVR6/Saved/Screenshots/Windows。备份在 WiraPatchBackups/20261228_115107_XRGuide。
- Tools/SharedXR/create_guide.py 调用 Unreal Python 复制项目原有 M_AssistGlass 并单独创建 Content/Wira/Campaign/Foundry/M_XRGuide.uasset。保留 SlateUI 纹理、曝光补偿及自发光，连接透明通道至 Opacity Mask。原材质未改。XRGuideA.log 记录命令执行完成。WiraXRTools.cpp 仅给 ChamberHUD 使用该材质。调整 Wira_Context_Tools/finale_snapshot.py 记录资产和压缩的模拟截图。
- XRBuildS.log 记录最新 Editor 编译成功。XRUAT5.log 确认重新 Cook 2,687 个包并编译新材质 SM5、SM6，Cook 0 错误，73 条 Main FText 警告。BuildCookRun 成功退出。PC 与 VR 使用相同 Windows 文件，共 48 个，2,034,818,459 字节，逐文件校验 SHA-256。最终 Windows/Wira/Binaries/Win64/Wira.exe 的 SHA-256 为 0e8095f7bf39d9d736d74052554bae10449d6017b9e54616af99ca7b8a296fd3。
- 前版移至 Saved/SharedXR/Candidate04。该版 XRPC4 与 XRVR6 两条打包全流程均通过，主菜单和退出也已分别测试。最终版路线取证为 XRPC5.log 与 XRVR7.log。XRPC4 和 XRVR6 运行期间有独立的构建或 Editor 检查，性能表使用最终版的单进程路线。
- 最终包 XRVR7 已从 START 连续通过全部章节与 Boss，脚本记录 XR_GUIDE unlit masked M_XRGuide。对照 Saved/WalkQA 下 XRVR6 与 XRVR7 的 Saved/Screenshots/Windows/HoloPlay000000.png 和 HoloPlay500000.png，确认 Market Record Lock 和 Core Cargo Route 的左腕文字亮度改善，两个文字条之间仍可见后方的谜题板。小字运动清晰度、过亮实物上的扫描标签、手持枪遮挡左腕和双眼观看仍需手测。该轮教学近距离射线未继续命中时使用移动输入后撤至约 197 cm，重新瞄准后完成。
- 第四版归档上的 XRTitlePC2.log 和 XRTitleVR2.log 均通过 Wira.Play.MainMenu，覆盖 CONTROLS → BACK → START → Tutorial。XRQuitPC2.log 和 XRQuitVR2.log 分别记录 WIRA_MENU_QUIT screen=2 以及 UGameEngine::HandleExitCommand，进程退出码为 0。退出会结束当前游戏进程，此项依据点击和退出日志判断。
