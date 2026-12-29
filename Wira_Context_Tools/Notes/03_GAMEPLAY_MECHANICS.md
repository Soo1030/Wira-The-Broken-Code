# 03 ｜ 现有机制和接口

## 设备恢复与远近提示

R 激活产生短脉冲。未核实且未修复的相关设备可产生 22.5 m 内的弱扇区信号，远处不解析。近距离还要满足视线与持续聚焦。H 在街道可请求 8 秒方向，房间内沿用已有提示。常规方向默认 10 m 出现，离开同一目标多留 0.75 m。出口指引不受此距离限制。屏幕、机构和灯组的对应关系见 WIRA_CHAMBER_QA.md。

下表为战役 PC 操作。未注明 Blueprint 的行依赖 C++ 原生 Actor / UMG，未发现必需的独立关卡 Blueprint。音效栏依据代码接线，不表示人工听测。

| 机制、关卡和目的 | 触发与输入 | 成功与收益 | 失败、HUD 与声音 | 实现、依赖与验证 |
|---|---|---|---|---|
| 进入战役，菜单 | 鼠标点击 START | 进入教学，重建任务 | 缺图会提示，悬停、点击音 | UWiraGamePanel、AWiraPlayerController、AWiraGameMode、GameDefaultMap。已测 |
| 第一人称探索，全部 | WASD、鼠标、Left Shift、Space | 420 cm/s 行走，700 cm/s 冲刺，跨越障碍 | 阻挡、暂停或输入锁限制移动。准星、脚步声 | AWiraCharacter、CharacterMovement、DefaultInput。主线和木板已测 |
| 调查，三图 | R 切换，持续注视可见设备。教学首台按 E。城市自动核实 | 标出已知证据、关联平台与结果。教学按序，城市三项必查且顺序自选 | 目标类别、聚焦进度、状态与提示音 | WiraScan、UWiraDetectiveComponent、AWiraFieldNode |
| 环境恢复，Main 与 Lvl2 | 首次解开对应房间 | 恢复机构与灯组。返回时另解锁奖励 | HUD 显示已上线设备数或电力百分比，播报与提示音 | RegisterSolution、ApplyBanks、ReportRestoration |
| 动作教学，Tutorial | 行走、转向、冲刺、跳跃，完成日志与 Uplink 调查，再继续训练 | 教学嫌疑人按既有条件解除被动保护 | 教学目标逐步引导 | AWiraGameMode::TrainingReady、AWiraEnemyCharacter |
| 游戏内非致命制服，全部城市 | 准星指向目标，LMB 单次触发 | 命中使游戏角色失去生命值，倒地后可逮捕 | 遮挡或未命中显示 MISS，命中显示 HIT，发射和命中音 | UWiraCombatComponent、AWiraCharacter、AWiraEnemyCharacter。谜题访问时禁用。已测 |
| 近身动作，城市 | Z / X 左右拳，C / V 左右踢 | 有效命中推进制服 | 距离、朝向与动作间隔限制，OnAttackFeedback，MeleeSound 可选 | UWiraCombatComponent。已绑定，当前路线未覆盖 |
| 旧扩展，非主线 | Q 切换、F EMP、G Grapple | 仅在 bEnableLegacyAbilities 生效时可用 | 默认关闭。无已验证的主线奖励与专属提示音 | AWiraMissionSetup、UWiraCombatComponent。保留接口，不应设计成必需 |
| 巡逻与追击，Main / Lvl2 | 自动感知、视线与距离检查；玩家可后退 | 巡逻、追击、进攻预警、恢复，丢失目标后搜索 | 玩家受到伤害，HP、低血提示、受伤音。任务失败可重试 | AWiraEnemyCharacter、AIController、导航、TargetPoint。遭遇和扣血已测，全部路径未测 |
| 交互与调查，全部 | 靠近并瞄准后 E，重新检查命中点和遮挡 | 读牌、操作台、逮捕或拾取 | 命中点距角色中心超 150 cm 或被挡时可能无法互动。动态提示，声音随目标 | AWiraCharacter::FindInteractionTarget、IWiraInteractable。已测 |
| 逮捕，全部 | 目标在 Downed 状态，靠近按 E | RecordArrest 去重、隐藏目标并计数。教学解锁收集物 | 未倒地提示先制服，同一对象不会重复计数；逮捕提示音 | AWiraEnemyCharacter::TryArrest、WiraMissionRules。成功流程共 3 次 |
| 收集，全部 | 解锁后对奖励按 E | 唯一 ID 和类型符合才计数，显示 CODEX，拾取音 | 锁定、错类、重复或超额不应增加。单独解谜不会代拾取 | AWiraEvidencePickup、AWiraGameMode::CollectCodex。7 件已测 |
| 谜题平台，Main / Lvl2 | 站在有效平台约 1 秒 | 淡入房间，暂停城市敌人，切换 RoomHUD | 离开、守卫未清或引用缺失会阻止进入。充能百分比，未确认专属音 | AWiraPuzzleGateway、AWiraPuzzleRoom、WiraRoomRules。六间已测 |
| 解谜、返回与提示 | WASD、鼠标、LMB 或 E、H、Q | 成功后约 3 s 请求返回，回城解锁对应奖励。Q 可提前返回 | 无效操作或答案不正确显示 Notice。返回受阻有重试提示，未核实专用声音 | AWiraPuzzleStation、UWiraRoomHUD、Gateway。自动返回和分级 H 已测，Q 提前返回记录见 DETECTIVE_EARLY_RETURN |
| 蓝门，Tutorial | 完成教学后步行进入 | 记录完成并加载 Main | 未完成时提示当前目标 | AWiraLevelPortal 的 Overlap 与任务检查 |
| 终端，Main / Lvl2 | 走至机身，瞄准按 E | 全目标达标后显示统计，可继续探索或确认转场 | 锁定时红色显示缺项，解锁后绿灯、导航音、距离与方向 | AWiraExitTerminal、GameMode、UWiraGamePanel |
| 暂停与失败恢复，全部 | P 暂停和继续，F5 或 RETRY 请求重来 | 恢复或重载任务，失败由生命耗尽等条件产生 | 暂停页、失败结算、暂停或失败音 | AWiraPlayerController、GameMode、GamePanel。失败分支以 WALK_CLICK RETRY 日志为准 |
| 完成记录与结算 | Main 确认 NEXT LEVEL 时记录，Lvl2 首次打开结算时记录，最后点击 MAIN MENU | 解锁地图列表，Level 2 显示统计后回菜单 | 缺少第三关时禁用 NEXT LEVEL。完成音，写盘失败不等于主线失败 | UWiraProgressSubsystem、UWiraProgressSave。QA 标志关闭个人读写，临时槽写入与读回通过。未测跨进程恢复 |

## 任务判定

WiraRules::Evaluate 需要初始化完成、玩家存活、目标数量达标、无待处理遭遇以及适用的教学或终端门槛。普通战役运行时关闭 bRequireTerminal，两关的部署终端使用独立的 AwaitingDeployment 与按键交互。没有证据证明每个入口必须先抓完全部人。不要把自动路线的选择当成设计硬门槛。

## 预留能力

AWiraEncounterSpawner、AWiraDamageZone、AWiraMapBoundary、AWiraSecurityTerminal、BossVIP、VR 拳击/手部交互与平滑转向存在于源码或规则中。未证实当前三图部署独立触发点，未验证奖励、音效或交互链。暂不列作玩家必经目标。
