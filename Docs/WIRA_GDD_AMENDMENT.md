# Wira: The Broken Code ｜ PC 玩法补充案

> 2026-12-28 · PC 与 VR 共用任务和谜题。七段影片只记录接入时机，不阻塞当前游戏。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

最终章节为 Core Tower 中央平台，无第四关。案件阶段非致命，领取步枪后只允许对指定 VIP 造成致命伤害。胜利指向恢复 Core Codex 与法治。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

实施记录。既有剧情不变，安检、数据核心和司法档案对应 Firewall、Memory 和 Integrity。Boss 章节等待正式地图。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

新增战斗只扩展操作和现有敌人，未改剧情。0 徒手、1 Stun、2 授权步枪、左右键拳击或射击与瞄准、F 前踢。VIP 的最终击败独立于嫌疑人逮捕。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

启动界面使用 WiraVR 来源封面与下方 START、CONTROLS、QUIT 三按钮。PC 鼠标与 VR 右控制器触发同一界面。CONTROLS 按设备展示说明和 BACK。START 进入原 Tutorial，VR 选择通过关卡传递。

## 2026-12-21 · 全息谜题与第一人称交互

PC 房内保持第一人称，用鼠标瞄准，LMB 或 E 单次操作。H 显示提示墙，Q 按原规则退出。城市仍用 LMB 开火、E 交互、R 调查。三块记录板首读才揭示当局数字。保留原验证门槛、奖励、关卡顺序和三秒成功展示。后 3 题只在独立场景验证。

## 2026-12-17 · 现场调查、维修入口与物理恢复

正式城区规则以此为准。发现故障，按 R 持续注视，自动核实，进入对应控制室，解题恢复现场，回城按 E 拾取 Codex。每城三项可不同顺序完成。逮捕仍可在收集前或后，达标后亲自前往 Deployment Terminal。教学 Uplink 可练习 Circuit，不产生额外奖励。

## 2026-12-17 · 控制室与现场设备

保留 Rukun Negara 的 Kedaulatan Undang-Undang 主题。玩家先从器材故障发现线索，调查物流和污染记录，再用现有谜题修复现场。系统把核实与修复分开，玩家不会因为读过一条记录就得到一件 Codex。城市调查保持可选，通关仍需一人逮捕、三件回收和亲自操作 Deployment Terminal。

- R 发出短脉冲，默认 22.5 米内仅给未解设备大致方位。近处仍要有视线并注视约 0.85 秒。10 米内显示相关方向，同目标离开 10.75 米再收起。H 在城里可临时指路 8 秒，出口常显。
- 现场的红色故障、琥珀色已核实和绿色已恢复分别对应运行时状态。电力接点、闸门、风扇、指针、旁路和状态条让玩家关闭扫描后仍看见结果。Main 保持 5 盏街灯，Lvl2 保持 10 盏工业灯和 3 盏工作灯。解题进度为 0 / 33 / 67 / 100%。
- 控制室使用石墨色舱壁、设备框架、线槽和发光状态条。右墙由现有 H 和无进展计时驱动，先演示目标、再演示操作、最后结合当前状态。首两档标明示例，第三档读取真实面板，回放时不剧透。成功停留约 3 秒，Q 跳过，入口旁拾取。
- Code Lock 只在新关卡会话取 100–999 的随机数。三个现场牌与面板使用同一数字组。Q、暂停、错答和 H 都不换码。
- 第三关仅预备网络防护、记忆、记录校验三套规则与显示，具体设备组待实图接入。PC 优先。详见 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md 和 WIRA_CHAMBER_QA.md。

## 2026-12-16 晚间　Cyber Detective Mode 2.0

保留原 GDD 的 Neo-Nusantara、Wira、Core Codex、The Anarchy 和 Rukun Negara 主线。玩家通过核实证据、恢复公共服务、依法逮捕与亲自提交案件，体验 Kedaulatan Undang-Undang。

**核心流程**　按 R 切换视野，观察橙色记录、青色设备与可见的红色嫌疑人。准星持续对准屏幕时出现进度和提示音。移开会停止本次分析。报告交代发现和下一步，技术故障可直接核验，需细读的记录用 E 近距离确认。绿色表示已核验或已恢复，具体看文字。关闭模式恢复城市原有光照。玩家在调查时仍要注意周围危险。

**教学**　学习移动后核对 Patrol log 与 Uplink 的封印，切回普通视野，继续训练逮捕、收集和 Portal。任务卡只显示当前步骤。

**第一关**　Aid receipt 对应 Code Lock，Grid fault 对应 Circuit，Dispatch log 对应 Records。沿路调查可获知救济物资去向与 Mat Rempit 的关联。解题恢复对应街区设施。**第二关**　Air monitor、Cable cut、Cargo log 分别对应 Pressure、Timing、Crane。追查电缆失窃与污染监测中断。每解开一套独立系统恢复对应灯组，工业区电力依次为 0%、33%、67%、100%。相同百分比在不同解题顺序下可能点亮不同区域。

两关保留可选调查与自由解题顺序。按方向到达入口，站稳 1 秒进房。解题后回城手动取 Codex。完成 3 次不同拾取与 1 次逮捕后，到实体终端交接。继续探索和再次交接仍可用。归档在原有结算点发生。

Level 3 交付后按 [接入指南](LEVEL3_DETECTIVE_MODE_INTEGRATION.md) 关联新证据。VR 后续可以用手柄组件提供射线起点，绑定 Toggle 和 Inspect，并在头显中单独调整 FilterStrength 与提示可读性。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

本轮只调整 Tutorial 街道通行、起点、跌落恢复和第一人称鼠标输入。保留现有玩法设计。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

2026-12-15 · 以 2026-11-24 GDD 的世界观和结局为准。本稿补充玩法，不覆盖原 PDF。

**First-Person Cyberpunk Detective Action-Adventure with Environmental Puzzles and Tactical Combat**

Wira 是 Neo-Nusantara 的新任 Cyber-Police。The Anarchy 破坏了 Core Codex。玩家在恢复公共系统时取得证据，依法拘捕嫌疑人，再向 Command Centre 交接。Kedaulatan Undang-Undang 通过核对记录、恢复民生设施和完成合法逮捕来体现。原有 Rukun Negara 主题、后续网络诈骗案、Boss VIP 和课堂结局保留。

| 设计支柱 | 当前实现 |
|---|---|
| Cyber Investigation | 在可见范围内扫描设备，近距离核实记录。调查有独立状态，不消耗或替代 Codex |
| Technological Interaction | 沿用六间解谜房和实体交接屏幕 |
| Environmental Exploration | 沿道路、货车木板、街区和货场寻找记录及奖励，避免强制绕路 |
| Dynamic Environment Restoration | 每一题恢复一个独立灯组和状态屏，允许不同解题顺序 |
| Tactical First-Person Combat | 沿用单人遭遇、制服、逮捕和失败重试。无新增战斗动作 |
| Justice and National Values | 追查援助物资去向、恢复环境监测、收集证据并交接案件 |

## PC 任务流

START → TutorialMap → Main → Lvl2 → 当前版本结算 → 继续探索或返回菜单。

- TutorialMap 按 WASD、鼠标、Left Shift、Space 学习移动。朝向 Patrol log 按 R，靠近准星对准后按 E。对 Uplink 重复操作，验证封印。完成训练遭遇，E 逮捕，领取 Training Codex，步行进入蓝门。木板可选。
- Main 调查援助物资被转运。Code Lock 恢复援助账本，Circuit 恢复街灯，Records 理清时间线并关联 Mat Rempit。沿街日志可选。嫌疑人可先行逮捕。
- Lvl2 调查监测中断和非法倾倒。Pressure 恢复监测泵，Timing 同步电网，Crane 恢复货运记录。电力按已解开的不同系统数显示 0%、33%、67%、100%。Cable Thief 保留已有造型。
- 两关均须解开三题、在入口旁分别领取三件奖励、逮捕一人。完成后可以继续行走，在绿色 Deployment Terminal 按 E 才显示结算。Continue Exploring 返回游戏，Main 的 Next Level 进入工业区。未交付的 Level 3 不开放。
- 生命归零触发失败。Retry 或 F5 重载本关，局内调查及供电重置。存档沿用关卡完成和解锁记录。没有局内 checkpoint。

## 操作与反馈

WiraScan 默认 R。悬停提示、目标方向、距离、30 秒提示和恢复消息使用原有 HUD。解谜使用原操作与 H 提示。调查节点只接受视线内的扫描，普通方向指示给出直线方位。设备信号灯、状态字样和音效共同提示变化。

训练、街区、工业区的首次体验目标分别为 4–6、8–12、10–15 分钟。须由新玩家盲测，自动化耗时不作为体验时长。后续 VR 可向 ScanField 提供控制器射线，复用 Interact、任务与环境事件。本阶段未接入 VR。
