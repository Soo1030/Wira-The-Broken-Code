# VR 与 PC 共用流程验收

2026-12-28。以下结果区分独立规则、Editor 构建、UE -game、Windows 归档和实体设备。日志路径相对于 Saved/Logs。

## 已完成的软件检查

|试验|观察和证据|
|---|---|
|独立 C++|XRRulesStandalone.log。四个程序通过。包含 4,328 项生产规则检查、任务收集、九种提示、Crane 路径、900 组市场码和 2,700 次提示修正。|
|Editor 编译|XRBuildN.log。Tools/Build.ps1 的 WiraEditor Win64 Development 完成。|
|Editor 自动化|XRRulesEditor.log 的 Wira.Rules.MissionAndCombat 成功。XRMarkersA.log 中四张地图共 9 + 18 + 18 + 18 个临时标记均能建立且拒绝重复执行。没有保存。没有以人工编辑位置跑完战役。|
|主菜单|XRTitleB.log。-game -NoHMD，世界射线 CONTROLS、BACK、START 成功。XRSliceC.log 经 Trigger 路径点击 START 后完成教学并抵达 Main。|
|Tutorial|XRSliceC.log。人工合成手部轨迹，经原 SwingGate 和碰撞检测命中 100 → 90。原道路、坡道、移动、暂停恢复、巡逻日志、Uplink、三档提示、提前返回、Stun Gun、逮捕、Training_01 与蓝色出口均受路线检查。|
|Level 1 和 Level 2|XRLevelsC.log。通过两关后进入高塔。该次总测试在后续高塔手铐 HUD 采样失败，因此只作为分段证据。更早的 XRLevelsA.log 验证普通失败 RETRY 后在姓名标签处中断，XRLevelsB.log 在等待逮捕处超时。|
|Level 3 和 Boss|XRTowerA.log。原始出生点启动。Scavenger、第三个 Codex、Continue Exploring、FINAL ENCOUNTER、首次失败、RETRY、重新领枪、护盾、Stun Gun、步枪、结束与 MAIN MENU。该分段最终 Result={Success}。|

## 谜题覆盖

|章节|原有规则与模拟验证范围|
|---|---|
|教学|Uplink 训练电路，奖励仍由逮捕发放|
|Main|Code Lock 实体线索和确认、Circuit 旋转、Records 选择及调序|
|Lvl2|Pressure 阀门、Timing 采样窗口、Crane 绕障和送货|
|Lvl_FirstPerson|Firewall 翻转、Memory 播放及复现、Integrity 选择及核验|

取证使用 WALK_SOLVED kind=0 到 8 与各关不同的 WALK_COLLECT ID。H=3 表示测试请求过三档提示。VR 通过 X 请求提示、B 退出、右 Trigger 选择。腕部可视按钮仍需真实手柄的人体工学复核。模拟以脚本驱动手柄位置和输入处理函数，使用角色移动、原射线、Gameplay、UMG、碰撞及任务系统。它没有验证 OpenXR 的硬件按键分发。

## 必须保留为待测

- [ ] Windows PCVR 启动后在日志确认 hmd=1 和两只控制器跟踪。分别检查左右眼、实际 FOV、手腕和手指方向、扳机、握把、左右震动、关闭与恢复跟踪。
- [ ] PCVR 从 START 不跳关完成整条路线。坐姿、站姿、Snap 长按与回中、Smooth、长距离移动、边缘阻挡、墙体遮挡、楼梯、房间进出、重定位、暂停菜单恢复逐项确认。
- [ ] 静止接触、低速晃动、墙后、持枪时、菜单中、同一次挥拳以及追踪中断不得重复伤害。测试双手支持步枪、踢击、近距离拾取、逮捕、房间内禁止开枪、每个题目的提示、返回及已有 Reset / Confirm。
- [ ] 核对左右眼都能看到摩托冲锋、充电圈、干扰器、VIP 掌击与护盾。检查空间音频、受击提示和真实头部运动。用真实用户操作 CONTROLS、QUIT、Resume、所有设置、Retry 和终局按钮。
- [ ] 分别复测 Editor Selected Viewport、New Editor Window、VR Preview、独立 Windows 和 Quest。Android 先补齐平台、SDK、NDK、JDK、ADB 和设备，再完成 Cook、安装、冷启动、断开 Link、重新加载、存档、性能及温度检查。

## 重复测试

Development 编译中需 -WiraRouteTest -WiraSaveProbe，避免读取和覆盖正式进度。用独立 -userdir、-game、-RenderOffscreen、-NoHMD，再指定 -ExecCmds="Automation RunTests Wira.Play.MainRoute" 和 -TestExit="Automation Test Queue Empty"。PC 不传 XR 参数，模拟另加 -WiraVR -WiraXRSim。-WiraXRBoth 增加左拳和虚拟踢击测试。只有 -WiraXRTutorialOnly 会在 Tutorial 进入 Main 后结束。-WiraStageProbe 用于独立章节，不能算全流程。正式验收禁止使用这些模拟开关。以日志中的测试结果与失败标记为准，进程退出码 0 不能代替验证。

## 打包回归记录

- [x] XRPC1 与 XRPC2 均从 START 进入教学，逐关取得 Training_01、三个 L1_Fragment、三个 L02 和三个 L03，四次逮捕，九类谜题全部请求三档提示。案例中包含 Continue Exploring、两次 Next Level、Final Encounter、第一次失败、Retry、再次授权、胜利及返回。两个日志复核器均通过。XRPC2 三次躲开 Scavenger 的装置，离开危险范围后 HP 分别维持 100、90、70。
- [x] Tests/rules_tests.cpp 检查第一次高速采样、静止、松开、同次命中后连续 100 次采样、恢复后再次挥拳、跟踪中断和重复逮捕。XRRulesStandalone.log 中该组通过。该层不检测实际物理控制器。
- [ ] XRVR1、XRVR2、XRVR3、XRVR4 均有 WALK_FAIL。分别见工业区超时、教学近距离停滞、同一帧的大幅时间跳变和再次教学停滞。详见 [迁移记录](WIRA_VR_MIGRATION_REPORT.md)。新一轮通过时也请保留这些记录。
- [ ] 使用真实手柄时贴近训练目标，分别在约 80 cm 和后退到 2 m 时测试。观察枪体、手柄跟踪和遮挡提示，核对扳机、命中、嫌疑人 HP。贴墙、手穿墙、目标倒地和失去跟踪时不得意外造成伤害。截图只作单目构图参考。应在双眼复核高亮设备上的扫描标签与举枪时的手腕遮挡。

## 归档复核 · 2026-12-28

WiraEditor 的 XRBuildS 和 Windows Development 的 XRUAT5 构建成功。XRPC5 为打包 PC 自动输入，XRVR7 为打包 VR 模拟输入。两条路线均从 START 完成教学、三个章节、Boss 失败重试、胜利及回主菜单。通过日志检查，未连接 HMD。Windows PCVR 实机、VR Preview、Quest 构建安装与设备性能均未验证。

- 证据位于 Saved/Logs/XRPC5.log、XRVR7.log 和各自的 Saved/WalkQA 目录。均使用 -NoHMD、-RenderOffscreen、-nosound 和隔离的 -userdir。PC 走游戏内键鼠输入路径，模拟器注入姿态并调用控制器处理函数，未用实物硬件。脚本会读取关卡目标与谜题规则来选择操作，不代表真人盲测。
- 两次均通过 check_run.py。核对教学和每关递增的拾取计数、每关一次 WIRA_UNLOCK、九种 WALK_SOLVED 且 H=3、两次 NEXT LEVEL、一次 FINAL ENCOUNTER、两次武器授权、一次 VIP 结算、一次胜利、至少五次存档验证和返回主菜单。正式进度槽未用作 QA。
- XRVR7 的教学模拟右拳、左拳、A 踢分别为 100 → 90、90 → 80、80 → 70。各章节继续使用 XR Pawn，世界菜单经 WidgetInteraction 触发。VR 自动路线额外参数为 -WiraXRBoth -WiraDodgePalm。PC 使用 -WiraDodgeDevice -WiraDodgePalm。
- 模拟器记录的工业区预警期间移动量及 HP 为 253.3 cm（范围 188.0，HP 100 → 100）、253.4 cm（范围 188.0，HP 100 → 100）、253.4 cm（范围 188.0，HP 90 → 90）、253.4 cm（范围 188.0，HP 80 → 80）。所列移动量从测试观察到预警的位置开始计算，与攻击中心距离可能不同。
- 第四版归档上的 XRTitlePC2.log 和 XRTitleVR2.log 均通过 Wira.Play.MainMenu，覆盖 CONTROLS → BACK → START → Tutorial。XRQuitPC2.log 和 XRQuitVR2.log 分别记录 WIRA_MENU_QUIT screen=2 以及 UGameEngine::HandleExitCommand，进程退出码为 0。退出会结束当前游戏进程，此项依据点击和退出日志判断。
- XRSliceC、XRLevelsC 和 XRTowerA 是早期 -game 分段证据。Editor 自动化及临时点位校验先于最终显示与测试修改。未执行人工 PIE、VR Preview 或头显验收。

最终包 XRVR7 已从 START 连续通过全部章节与 Boss，脚本记录 XR_GUIDE unlit masked M_XRGuide。对照 Saved/WalkQA 下 XRVR6 与 XRVR7 的 Saved/Screenshots/Windows/HoloPlay000000.png 和 HoloPlay500000.png，确认 Market Record Lock 和 Core Cargo Route 的左腕文字亮度改善，两个文字条之间仍可见后方的谜题板。小字运动清晰度、过亮实物上的扫描标签、手持枪遮挡左腕和双眼观看仍需手测。该轮教学近距离射线未继续命中时使用移动输入后撤至约 197 cm，重新瞄准后完成。
