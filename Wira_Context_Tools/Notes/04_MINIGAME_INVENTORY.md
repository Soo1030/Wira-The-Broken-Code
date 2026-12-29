# 04 ｜ 九种小游戏

## 控制室版本

[九题实拍](Screenshots/Boards.md) · [第一人称操作和验收](WIRA_HOLO_QA.md)。主屏、三个记录屏和 H 右墙均显示真实房间数据。未读数字保密，按压动画不会推迟判定。

Code Lock 每次正式关卡初始化抽取 100–999，不会因 H、暂停、错答或 Q 离开改变。WIRA_CHAMBER_QA.md 收录编号、动作范围、错答、重试、动画和恢复组。成功到回城默认有 3 秒，可用 Q 提前返回。右侧世界空间屏幕由 GuideClock 同步，播放例题与实际下一步。

## 共同接口

教学另有不发放奖励的 Uplink 练习。城市的六个入口分别需要对应的核实记录，结构为 AWiraPuzzleGateway → AWiraPuzzleRoom → AWiraPuzzleStation → AWiraEvidencePickup。操作者在房间内瞄准发光控件并按 LMB 或 E，H 获取提示，Q 返回。面板需有效奖励、有效引用及已清除相关守卫。回城后再拾取，UID 见各图 Existing_Objectives.md。房间与 HUD 使用 C++ 组件，无独立小游戏 Widget Blueprint 依赖证据。房间统一复用现有开关、确认和完成提示音。听感仍需单独验证。

| 关卡、目的、代码 | 操作与成功 | 失败与 UI | 奖励与实际验证 |
|---|---|---|---|
| Main P1 Code Lock，现场取证，WiraPuzzleRules + AWiraPuzzleClue | 对三块记录板各按 LMB 或 E，再逐位递增并确认 | 少任一牌或数字不符不通过。显示已读数、未读牌方向和数字 | L1_Fragment_01，实测掩码 7、H 三档与拾取 |
| Main P2 Circuit，恢复通路，WiraPuzzleRules | LMB 或 E 旋转非空格，入口电流经相邻双向匹配路径到出口，自动判定 | 未接通继续操作。界面标出格号和通电路径，提示下一有效格 | L1_Fragment_02，三档与拾取已测 |
| Main P3 Records，重建案情，WiraPuzzleRules | 两次选行互换，四条记录按时间排序后确认 | 顺序错误留在面板。提示选中、交换、下一个建议 | L1_Fragment_03，三档与拾取已测 |
| Lvl2 P1 Pressure，恢复压力，WiraIndustrialRules | 调节三只 0–4 阀门，三表同时进入 60–70、50–60、45–55 后确认 | 越界提示，联动会破坏另一表。显示当前数和目标 | L02_01，三档与拾取已测 |
| Lvl2 P2 Timing，同步信号，WiraIndustrialRules | 对三个尚未锁定的通道在 READY 窗口按 LMB 或 E，全锁自动完成 | 错过可重试，已锁通道保留。显示动态条和 READY | L02_02，三档与拾取已测，低帧率另验 |
| Lvl2 P3 Crane，货物移交，WiraIndustrialRules | 4×4 格子按钮移动，货点 LIFT、码头 DROP，自动完成 | 障碍、出界、错误装卸位置会提示。显示吊钩位置、路径建议 | L02_03，三档与拾取已测 |
| 预留第三关 Firewall，恢复节点，WiraCodexRules | 切换一格及其上下左右邻格，九格全亮自动完成 | 未全亮继续调整。显示翻转反馈与下一步 | 预期 Codex Sphere，独立测试见 WIRA_HOLO_QA，未部署正式关卡 |
| 预留第三关 Memory，复现信号，WiraCodexRules | PLAY SIGNAL 后观看五次闪烁，再按顺序输入，匹配五次自动完成 | 播放期不收输入，错序重新起步，可重播。提示观看或 YOUR TURN | 同上 |
| 预留第三关 Integrity，确认证据，WiraCodexRules | 在六条中选择签名有效、摘要相同且未改动的全集并确认 | 多选、漏选或无效选择均不通过。显示选中状态、分级纠错 | 同上 |

## 规则与提示

WiraGuidance.h 和 WiraRoomHUD.cpp 区分普通目标、15 / 35 / 60 秒无有效进度与主动 H。方向随相机和目标更新。前六间的手动提示记录见 Test_Evidence.json 中 WALK_SOLVED 的 H 字段。完整计时、随机误操作、暂停和 Memory 播放边界应另做回归。源码中含答案和自动化测试解法。
