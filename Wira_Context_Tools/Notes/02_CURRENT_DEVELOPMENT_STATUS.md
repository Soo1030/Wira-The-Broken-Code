# 02 ｜ 已有能力与边界

| 系统 | 状态与验收范围 | 证据 |
|---|---|---|
| 三张地图与战役 | 磁盘可加载，PIE 观测到 WiraGameMode。PC 键鼠自动化跑通至第二关结算后返回菜单 | 三图 Map_Bounds、{{run}} |
| 教学 | 保留远端新起点、103 个局部碰撞体和蓝色 Portal。教学路线涵盖木板、调查、逮捕、拾取 | WIRA_STREET_QA、WALK_ROOF、WALK_WALL、WALK_EDGE |
| Level 1 / Level 2 | 各 1 人、3 件、3 个真实房间已测。第一关步行交接，第二关结束 | WIRA_DEPLOY、WALK_SOLVED、WALK_COLLECT |
| 敌人、交互和 UI | 已测正常路线、实际扣血、三档手动提示、暂停恢复、返回菜单。随机顺序、低帧率、全部死角未测 | WiraRouteAutomation.cpp |
| 现场调查与灯组 | 教学两台按序，两关各三台必查，顺序自选。唯一解题事件恢复灯组 | DETECTIVE_VERIFIED、CITY_POWER、CITY_VIEW、Investigation.json |
| 九种规则 | 代码都有。后 3 题的独立房间验收见 WIRA_HOLO_QA.md，尚无第三关地图或正式入口 | WiraCodexRules.h、WiraGuidance.h |
| 资产与动画 | 有角色骨骼、动画、界面和声音。具体手部动作、全部声音触发、响度需人工检查 | 07 和资产索引 |
| 失败、重试、存档 | 代码存在。最新全程成功路径不证明每个失败恢复分支。无房间中途精确存档证据 | WiraGameMode、WiraProgressSubsystem |
| 第三关、Boss、VR | 未纳入当前 PC 通关验收 | 地图清单与 Stage 判定 |

## 测试来源

{{tests}}

WindowsEditor -game 使用 Editor 可执行程序运行独立游戏。Windows 使用打包版可执行程序。PIE 快照另见地图数据。开关和事件来自原始日志，表内按事件条数统计，重试可产生重复记录。单独的构建成功不能证明游戏通过。当前版本截图取自成功运行的时间窗，Before_ 来自原型开发前的基准测试，压缩后可能被缩放。真人首次游玩、完整听测和 VR 设备测试仍需单独验收。测试明细见 Test_Evidence.json、WIRA_DETECTIVE_QA.md 与 WIRA_TEST_CHECKLIST.md。
