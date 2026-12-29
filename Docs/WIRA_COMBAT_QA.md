# Wira PC 战斗和角色验收

> 2026-12-28 · VR 复用共享伤害、冷却和逮捕条件。手柄动作来自软件轨迹，真实出拳仍待测。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本次在原项目调整战斗局部光、空间音效、命中反馈、受击方向、敌人特殊招式、长帧判断和 Scanner。保留现有地图、任务、谜题、按键、武器权限、逮捕、存档格式和战斗数值。

四项独立 C++ 规则测试、Tests/test_clean_tools.py、UE Wira.Rules.MissionAndCombat 均通过。CombatLab 分别验证玩家 24 条、低帧 22 条、高帧 22 条、闪避 11 条、Boss 22 条断言，包含重复覆盖。Windows 包另测两场 Duel 与完整路线。未人工实玩 PIE、测试实体耳机或 VR。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

旧的整身 FK 路径调整为回退。主轨使用新片段，枪械支持双手 IK。独立 CombatLab 常规测试中 Scavenger 19 项和 VIP 22 项通过。动画主来源及手工调整见新报告。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

Scavenger 现已在 Core Tower 实装，250 HP、普通 10、干扰 50、倒地后按 E 逮捕。Boss VIP 与致命武器仍只在独立测试场景验证。 [集成与测试报告](WIRA_TOWER_QA.md)

2026-12-21 至 2026-12-22 · UE 5.7.4 · Wira.uproject

本次目标是保留现有 TutorialMap、Main、Lvl2、入口、任务链、Scanner、环境修复和谜题。没有新建生产地图，没有改写旧地图、Blueprint、Animation Blueprint 或 Config。Scavenger 和 Boss VIP 只在临时 QA 世界生成。当前正式战役终点仍为 Lvl2。

## 操作与平衡

| 操作 | 实际行为 |
|---|---|
| 0、1、2 | 徒手、Stun Gun、已领取的 VIP rifle。默认保留 Stun Gun。2 无法解锁武器 |
| LMB、RMB | 徒手分别左拳、右拳，持枪分别射击、按住瞄准。转动视角无需按键 |
| F、Z、X、C、V | F 前踢，Z/X 左右拳，C/V 左右脚。旧扩展任务显式启用 bEnableLegacyAbilities 时 F 保留 EMP |
| E、R、H、Q | 交互或逮捕、Detective Scanner、提示、谜题返回。Q 在授权后的常规战斗可切枪 |
| WASD、Shift、Space、P、F5 | 移动、冲刺、跳跃、暂停、重试。保留谜题 LMB/E 路由。进谜题取消待命中动作，隐藏武器并暂停敌人 |

| 角色 | HP | 普攻 | 特殊攻击和限制 |
|---|---:|---|---|
| Wira | 100 | 拳、踢各 10 | 拳间隔 0.45 s，踢 0.9 s，分别在动作 40% 和 43% 做一次 Sweep。前踢最多推 80 cm，按路面和空间缩短。Stun Gun 15，间隔 1 s，眩晕 1.2 s 后抗性 1.5 s。VIP rifle 20，间隔 0.25 s。枪线长 100 m |
| Training | 100 | 10 | 沿用单一训练目标和原任务门槛。新增拳脚提示与练习，仍须按原流程使用 Stun Gun、制服、E 逮捕、领取训练奖励 |
| Mat Rempit | 200 | 10，126 cm | 40，0.56 s 位移准备后 1.5 s 直线预警，冷却 8 s。检查起点、路线、车头、地面和 NavMesh，方向锁定。冲刺带刹车和可反击窗口 |
| Cable Thief | 200 | 10，350 cm，不叠层 | 30，蓄力 1.8 s，半径 188 cm，冷却 6.6 s。每次有效命中锁 1 s，第三次改为 3 s，恢复清层并留 0.8 s 保护。每 8 s 无新命中减一层。Lvl2 修好 Cable 设备后，在 190 cm 内对准按 E 可打断敌人 3 s，冷却 18 s |
| Scavenger | 250 | 10，132 cm | 50，预警 2.45 s，半径 185 cm，冷却 8 s。检测投掷路径和落点，Scanner 支持追踪。撤离优先选择退路和掩体，缺少目标时尝试安全方向 |
| Boss VIP | 500 | 15，160 cm | 50，右掌蓄力 1.2 s，正面 255 cm。350 HP 开盾，R 查弱点，1 + LMB 暂时破盾 6 s，2 换枪。150 HP 进入过载，蓄力缩短 14%，增加半径 260 cm 的范围攻击，仍保留恢复期 |

三名嫌疑人在 0 HP 先倒地，约 0.72 s 后可逮捕。只有成功交互计数，随后播放约束动作。普通攻击或 Stun Gun 无法把 Boss 打到 1 HP 以下。只有关联该 Boss 的授权步枪可以收尾。倒地约 2.2 s 后开始溶解，约 3.3 s 发出 OnBossResolved，ResolveBoss 保留旧任务兼容标记，不增加逮捕数。场景脚本不应再次记录逮捕。

## 资产、骨骼与动画技术

内容路径为 /Game/Wira/Campaign/Combat。Blender 脚本只读用户提供的角色文件，生成独立中间件。Unreal Editor 使用支持的资产导入、材质和动画 API。未覆盖旧 Mat Rempit、原 Stun Gun、菜单或关卡资产。新增 5 套 Skeletal Mesh 与 Skeleton，15 张材质贴图、10 个材质、SM_RushBike、SM_RushWheel、SM_PulseKit 和 S_Rev、S_Skid、S_Arc、S_Surge、S_Punch、S_Blast 六个声音。合计 44 个基础资源，另计动画。

| 资源 | 输入和处理 | Blender 弯曲抽检，边长倍率 P99 / 最大值 |
|---|---|---|
| SK_Hero、SK_Guard | Wira Combat Form 的有效 Rigify DEF 权重，55,880 个点均转移。另做第一人称手臂与腿部网格 | Hero 1.205 / 2.583 |
| SK_Cable | cable thief，13,772 个点 | 1.626 / 4.318 |
| SK_Rover | scavenger，15,603 个点 | 1.422 / 3.202 |
| SK_VIP | finalbossvip，8,775 个点 | 2.073 / 6.877 |
| SK_MatRempit | 原 65 骨架和 Idle、Walk、Jog，不改原网格 | 沿用旧权重，未在 Blender 重测 |

三个敌人的原始 A pose 没有可直接使用的蒙皮。按身体位置与邻接关系赋权，合并 UV 接缝权重并平滑。新角色使用相同命名的 22 骨层级，各自 Skeleton，每点最多 4 个权重。倍率是局部形变诊断，不能当成最终质量认证。尤其 VIP 肩臂、裤腿及 Wira 握拳、持枪指节仍需复查。没有独立手指、面部或机械活塞控制器。日志见 Saved/Logs/Combatskin.log 和 CombatInB.log。

UWiraPoseInstance 在游戏线程实例化 UE 原生 UFKControlRig，绑定 Skeletal Mesh，使用 URigHierarchy 旋转躯干与双骨 IK 对齐四肢。动画代理评估局部骨变换并混合原有 Mat Rempit 步态。命中由同一动作时钟和可见性检测控制。动作可根据状态、瞄准和移动调整。无独立的新 Control Rig Blueprint、Montage、AnimNotify 或 Animation Blueprint 资产。烘焙样本用于预览与后续编辑，不取代实时求解，也不含枪口粒子、摩托车 Actor 位移、音效或材质动画。

## 后续关卡接法

1. 地图交付后先复制到测试分支验证。World Settings > GameMode Override 选 WiraGameMode，使用现有 WiraCharacter、WiraPlayerController 和有效的 PlayerStart。地面必须 Block Pawn，墙体需同时 Block Pawn 和 Visibility，避免穿墙命中。
2. 在 Place Actors 放置 Nav Mesh Bounds Volume 覆盖战斗区，按 P 检查绿色通道。使用有碰撞的真实门墙限定战场，必要时仅封住危险边缘。起点与敌人之间保留观察或回避空间。不要让 Capsule 穿地、堵住入口或压到出生点。
3. Level 3 放一个 WiraMissionSetup，Collection Stage 选 3，核对三枚不同 ID 的对应类型奖励和调查流程。放 WiraEnemyCharacter，Enemy Kind 选 Scavenger，Use Navigation 开启。用 Target Point 设置 Patrol Points、Cover、Retreat Points，退路应在 950 cm 内、靠近地面且能走到，掩体应实际遮挡视线。先测试一个敌人。未接入新地图前不要在 Lvl2 写入跳转。
4. 最终关放一个 WiraMissionSetup，Collection Stage 选 4，确认 Boss Mission 开启，Tutorial 关闭，Required Codex 为 0。放 WiraEnemyCharacter，Enemy Kind 选 Boss VIP。把 WiraRifleLocker 放在开战前能看到和接近的位置，Details > Linked Boss 指向这一个 Boss。玩家必须面向柜子按 E。保留横移和撤出 260 cm 半径的空间。绑定 OnBossResolved 或 OnMissionEnded 完成演出，避免重复触发结局。
5. 调平衡时，关闭 Use Archetype Defaults 才自行覆盖 HP、速度及 Special 参数。Special 可引用兼容骨架的 Override Animation、Charge Sound 与 Warning Surface。不要直接把含完整收招的长片段塞进只覆盖蓄力的入口。
6. 将经过验收的真实地图加入 Packaging > List of maps to include in a packaged build，再配置 Next Level。验证重试、出生、Scanner、伤害、任务条件、手动退出和完整打包。临时模板测试不会验证正式地图的导航和摆放。

## VR 接入和手工验收

- 使用现有 AWiraVRCharacter 和 OpenXR 输入。保留追踪手的 TrackedPunch 与 RightAim 的 FireFrom，以控制器位置和方向为准。踢击使用离散按键，逮捕用 Grip 和现有 TryArrestAt。要继续实测手势速度、遮挡、左右手冷却、步枪握点、体感舒适度和世界空间 HUD。PC 第一人称动画不应用于追踪手。
- Editor > Content Drawer > Wira > Campaign > Combat > Takes，打开各 Animation Sequence。在 Animation Editor 逐帧查看肩、手指、髋、脚底。按 Skeleton Tree 查看骨链，用 Preview Mesh 检查对应体型。武器接触、骑姿、落地、失能和逮捕还要在游戏内复查。
- Play > Selected Viewport 和 New Editor Window 各测试一遍。进入 Tutorial 练习 0、LMB、RMB、F、1、E。在 Main 检查摩托与路障，在 Lvl2 修好 Cable 后检查面板 E、过载和受击时暂停。开启声音复听。VR Preview 必须连接真实设备后另验。

## 文件范围

- Source/Wira 下修改 AI/WiraEnemyCharacter、Characters/WiraCharacter、Combat/WiraCombatComponent、Game/WiraGameMode、UI/WiraGamePanel.h、UI/WiraCampaignPanel.cpp、Game/WiraCampaign.cpp、Game/WiraGameplayTypes.h、Interaction/WiraDetectiveComponent.cpp、Interaction/WiraFieldNode.cpp、Tests/WiraRouteAutomation.cpp、Wira.Build.cs。
- 新增 AI/WiraSignatures.cpp、Combat/WiraEffects.h、Combat/WiraPoseInstance、Combat/WiraRifleLocker、Tests/WiraCombatAutomation.cpp、Tests/WiraPoseCapture.h、Tests/WiraBake.cpp。无扩展名的类名表示 .h 和 .cpp。
- 工具见 Tools/Combat 下的 audit、skin、props、import_combat、grade、bake、validate、pose_review、joints、check 和 Wira_Context_Tools/combat_snapshot.py。
- 备份见 WiraPatchBackups/Combat_20261221_230603 和 WiraPatchBackups/CombatQA_20261222_073746。导入和烘焙只面向新增资源。不要把中间 FBX、原始模型或整个 Saved 目录放入上下文导出。

## 测试边界与早期结果

- Saved/Logs/CombatBuildA.log 首次编译缺 Navigation/PathFollowingComponent.h。CombatBuildB、C、D 编译成功。一次被 PowerShell 脚本策略拦下，CombatBuildE.log 是误复制的上一次 UBT 记录，不作为新结果。检查 Tools/Build.ps1 后用独立进程调用，未改计算机执行策略。F 成功。G 暴露 VoltageRim 容器指针类型错误，改为 const 引用及 .Get() 后 H 编译链接成功。
- 无声 Commandlet 在导入纹理和解码声音时失败，CombatInA.log 仅作诊断，改用启用音频的 Editor 导入，CombatInB.log 记录 WIRA_ART_READY 44。CombatGrade.log 完成新材质调整。FBX 对 Cable、Hero、Guard 等有 bind pose 警告，需按动作复看局部变形。
- 使用 g++ -std=c++17 -I Source/Wira 在 Saved/CombatArt/RuleTests 中独立构建并执行四项测试。rules_tests 通过 4328 条生产规则检查。WiraCampaignCollections、WiraGuidanceProgression、WiraMarketCode 均通过，含九种玩法提示、900 组密码、2700 项纠错。没有把这类检查算作实际游玩。
- 早期 PC 回归 CombatRouteA.log 来自 UE Editor 的 -game 和 RenderOffscreen，1280×720，自动输入驱动。新菜单 START、Tutorial、货车、训练 Circuit、Main 和 Lvl2 六个城市谜题、3 次逮捕、7 次领取、手动 Deployment、重入和返回菜单成功。三次 WIRA_SAVE verified。Tools/check_infrastructure.py 与 Tools/check_holo.py 分别复核成功，LMB 30、E 21、同帧组合 7。未在这条线路运行未开放的后三个谜题。
- 第一次隔离运行 DuelRoverA、DuelBossA 在输入排队后过早读取 HP，也发现前踢错误耗用电击抗性。修正后 B、C 通过。独立世界使用 Engine 的 Template_Default，指定游戏模式和敌人，部分检查直接安排动作、HP 阈值或镜头，部分由 PC 输入触发。没有新增关卡。不能等同于从玩家入口完整打完尚未制作的两关。
- DuelAvoidC 在临时世界验证 Scavenger 普攻 10、走出投掷区不受伤、躲开高压不叠层、接地打断与冷却、失能后保护及 8 s 衰减。接地使用 Disrupt 接口，未在正式地图完成交互式面板回测。
- CombatRouteA 的 Scanner 开关采样各约 1.5 s，Main 关闭 / 开启为 16.673 / 16.670 ms，Lvl2 为 16.635 / 16.657 ms。受限帧、缓存和测试条件影响，不能据此推断整个关卡的帧率，不能声称消除长帧。既有 Main 灯光、Recast、部分 Nanite 透明材质警告仍需处理。运行测试关闭了音频，音量、空间定位和混音尚未听测。

## 2026-12-22 战斗结果

| 测试 | 证据 |
|---|---|
| DuelMainD | Main 中原输入路线接敌。HP 200、普通命中 10。第一轮冲刺损失 40 HP，第二轮侧移损失 0，检验锁定、骑行、移动和制动状态 |
| DuelLvl2D | Lvl2 中三次过载损失各 30 HP，层数 1、2、3。攻击判定窗口结束时锁定剩余 0.84、0.83、2.83 s，随后恢复清层。早期 CombatRouteA 亦见普通攻击 10 |
| DuelRoverD | 250 HP。挥空 0、左右拳各 10、踢 10、推 80 cm。Stun 15，重复射击不连续锁。投掷 50、无预设掩体撤退、扫描追踪、0 HP 不计数、E 只能结算一次 |
| DuelBossD | 使用 Collection Stage 4。起始 500 HP，未授权 2 无效，E 领取后射击 20。普攻 15、掌击 50、阶段转换、护盾拒绝实弹、扫描和破盾、非致命最低 1 HP、步枪收尾、拒绝逮捕、3.30 s 仅一次 WIRA_VIP_RESOLVED。调用 RetryMission 重新载入，Wira 和 Boss HP、阶段及授权复位。第三阶段 Burst 单次 50 |
| DuelAvoidC | 与上方场景独立，用于闪避、冷却和衰减。跑于 CombatBuildF，之后 HUD 标记、Boss 授权和手部高度有调整 |

测试入口为 Wira.Play.MainRoute 与 Wira.Play.CombatLab。-WiraDuel -WiraStageProbe 只验证指定关卡的接敌部分。-WiraBossLab 和 -WiraAvoidLab 是 Engine 模板测试开关。-WiraCaptureTakes -WiraCleanTakes 写入 Saved/CombatArt/Continuous，按名保护已存在的采样。没有通过 TeleportTo 或移动玩家坐标替代正式路线。QA 会调整镜头和按键，不代表真人可用性或真实鼠标捕获验收。

Tools/Combat/check.py D --avoid C 对日志设了 41 项必要断言和两张城市地图的逐轮条件，并检查 19 段连续采样的时序、有限值与四元数。最差单个采样间隔约 57.36 ms，说明仍有个别长帧。正式演示前应验证转向、墙角、车头和边缘的碰撞，尤其狭窄街道、斜面、护栏和急停。脚本有扫掠和地面验证，未穷举全图。

## 动作时间与误差

Tools/Combat/joints.py 从保存的骨骼局部变换重建模型空间坐标，未将网格比例当成玩家与敌人的世界距离。Wira 左右手在接近 0.18 s 的采样点前伸 61.9 / 62.0 cm，全段峰值约 63 cm。右脚约 0.383 s 前伸 73.9 cm，峰值 76.2 cm。Boss 右掌在 1.2 s 时前伸 88.1 cm。采样时钟含游戏帧和输入队列延迟。近战实际命中仍采用定向 Sweep，有容差，并非逐指骨碰撞。Boss 和 Scavenger 倒地采样最低趾骨分别约 5.1 和 4.5 cm，不能据此排除鞋底或衣物穿插。

历史同分辨率 Holo720.log 对照，Main 关闭 / 开启 Scanner 分别为 15.714 / 22.206 ms，Lvl2 分别为 36.733 / 38.180 ms。此次 CombatRouteA 的 Main 关闭 Scanner 采样慢约 0.96 ms，其余三个样本更低。没有对环境和关卡流送做可控 A/B，不能归因给战斗改造。

## UE 动画导入与验证记录

- 首次 CombatBakeA 在创建空动画后没有初始化 SequencerDataModel 的 MovieScene。命令行虽返回 0，编辑器实际拒绝了所有片段，未保存任何资产。参照本机 UAnimSequenceFactory，补上 InitializeModel 和显式骨轨创建，失败即停止。CombatBuildI 编译成功。
- CombatBakeB 使用 IAnimationDataController 按 30 fps 重采样并保存 19 个非空 AnimSequence，共 1,707,399 字节。CombatReloadB 在另一个 Editor 进程逐段重新读取，每段取 6 个时刻，比较骨架、骨名、有限坐标及姿势变化。RIG_RELOAD_OK clips=19。使用 Tools/Combat/check.py D --avoid C --assets CombatReloadB 复核通过。
- A_Left、A_Right、A_Kick、A_Fire、A_Cuff 使用第一人称 SK_Guard。A_Rush、A_StreetPunch 使用原 Mat Rempit。A_Voltage、A_Discharge 使用 Cable。A_Disruptor、A_Stagger、A_Down、A_Shock、A_Restrain 使用 Rover。A_Brawler、A_Palm、A_Shield、A_Burst、A_Collapse 使用 VIP。动作名有时表示一次状态区间，实际播片不会生成附属 VFX。A_Restrain 主要体现约束后的姿势。不可把短片当作完整 Montage。
- CombatViewsB 的预览组件会保留上段姿势，已放弃该批视图。不要用 Saved/CombatArt/PoseReview 作为验收证据。正式游戏中的实时姿势与 Editor 验收取样使用不同实例。
- DuelRoverE、DuelBossE 验证了调整后的局内提示和步骤。步枪柜交互前可见，领取后才能切换。对战和 Boss 重新加载测试通过，结算回调仅一次。设备交互与 Scanner 不代替正式证物记录。

## 动画验收分组

| 分类 | 检查范围与限制 |
|---|---|
| 新制且看过真实画面 | DuelRoverF 的徒手防御、交替拳、前踢、Stun Gun 开火动作、敌人踉跄、投掷、倒地、逮捕。DuelMainC 的闪现准备、短暂消失、重现、骑行、冲刺、制动。DuelLvl2C 和 D 的充能、放电和过载。DuelBossE 的步枪柜、射击、机械普攻、掌击前摇和接触、护盾、阶段切换、失效、倒地、溶解。观察到关键帧不等于每一帧无穿模 |
| 新制并在 Editor 抽帧检查 | CombatViewsC 的 19 个新序列。每个比较 3 个时刻，髋、左手、右脚、头相对 AnimPose 数据误差均未超过 3 cm。SK_Guard 是第一人称裁剪模型，在外部观察能看到独立四肢，不能用于全身展示。摩托、武器和护盾材质由游戏组件负责，不在烘焙序列里 |
| 复用且看过真实画面 | 原 SK_MatRempit、M_Rempit 与 A_Rempit_Idle、Walk、Jog 均已在 Editor 模板重新取样。第一批旧步态预览有加载时差，等待就绪并重新应用动作后，CombatGaits.log 无关键骨骼偏差警告。有效预览在 Saved/CombatArt/PoseReviewGaits。复用原 Stun Gun 和原任务 HUD，已在游戏截图确认 |
| 已实现但尚未充分验收 | Wira 的全身步态、武器切换与瞄准全过程、击倒失败过渡、不同帧率下的过载反馈、锁定中切关、敌人进出真实掩体、Boss 大范围招式完整衔接，真实设备的追踪拳和扳机 |
| 需人工复查或修整 | 近景手指和握点、VIP 右臂硬质部件及服装蒙皮、摩托把手与足部接触、斜坡和墙角的脚底与推退。倒地姿势为坐倒停留，非物理布娃娃。当前不会给未逐帧检查的内容标记完成 |

最终手部范围修正见 CombatBuildJ 和 DuelRoverF。SK_Guard 原参考姿势不覆盖抬高手的位置，增加仅 PC 第一人称视图组件的 BoundsScale，并在视锥外更新骨骼，平视防御截图可看到双手。35 张运行缩略图位于 Saved/CombatArt/Review，原图位于 Saved/Screenshots/WindowsEditor/Fight_*.png。游戏图与 Editor 单独播放视图分开。有效的 19 组新片段对照图位于 Saved/CombatArt/PoseReviewFinal，其中的 A_Rempit_* 旧预览无效，原步态以单独验证目录为准。

## Win64 Development 候选包

- 最后一次 Editor 编译 CombatBuildJ.log 成功。CombatUAT.log 的 BuildCookRun 编译、Cook、Stage、Pak、Archive 完成，ExitCode=0。路径为 Saved/Wira_PC_20261222_Combat/Windows。包含 Wira.exe 和原先两个启动脚本。旧菜单版未覆盖。
- 处理 1884 个 Package，0 个错误，73 条 FText 警告均指向 /Game/Maps/Main。对照 MenuUAT.log，同一地图也有 73 条。为避免改写地图，未执行 ResavePackages。Cook 期间物理内存一度低于 2048 MiB，Unreal 触发回收，打包成功。
- 对照 Manifest_UFSFiles_Win64.txt 核验 5962 个条目，63 个战斗 .uasset 和四张启动、教学、城市地图全部有记录。50 个发布文件合计 1,834,212,540 字节。本机 PC 使用 Start_Wira_PC.bat。分发须保留整个 Windows 文件夹，尚未做 Shipping 或其他电脑、真实 OpenXR 验收。

## 截图和复查方法

- Saved/Screenshots/WindowsEditor 下的 Fight_Guard00004.png 为修正后的平视待机。Fight_Ride_Side00001.png 是 Main 临时侧机位的骑姿，Fight_Voltage00002.png 为 Lvl2 第三次预警。Fight_Palm_Contact00003.png 和 Fight_Dissolve00003.png 为隔离场景的掌击和溶解。CombatViewsC 与 CombatGaits 仅为 Editor 骨架复核，不能代替游戏内表现。
- Saved/WalkQA/CombatFullRetry/Saved/Screenshots/Windows 的 WalkFailed00000.png、CaseSuspect100000.png 和 CaseSuspect200000.png 来自 Win64 实际运行。Main 左上角原有 LIGHTING NEEDS TO BE REBUILT 会覆盖部分 Scanner 文字。没有重烘、保存关卡或关闭调试信息。先用 Editor 的 Build > Lighting Info > Lighting Static Mesh Info 或控制台 DumpUnbuiltLightInteractions 查明静态组件，再单独处理并回归动态恢复灯光。
- 在项目根目录以 Python 3 运行 Tools/Combat/check.py D --avoid C --assets CombatReloadB 可复核本批测试。Tools/Combat/joints.py 读 Continuous 采样。下轮采样前先单独备份已有采样和资产，使用新的输出位置。Wira.BakeCombatTakes 只创建缺失资产，遇到错误即停止。不要重复运行整套导入替换已调好的资产。
- Wira_Context_Tools/combat_snapshot.py prepare 新批次名 完整通关日志名 其他日志名 可重建候选导出。使用日志短名，不带 .log。先对比三图及外部文件 SHA，变化时须用 UE 重做地图调查。打包前验证 CSV / JSON、源配置脱敏、文件白名单和压缩包可读性。目录为 Saved/DetectiveExport/新批次名。当前没有 Git，使用备份与导出清单追踪。

## 2026-12-22 打包实测结论

CombatFullRetry.log 中 Wira.Play.MainRoute 的结果为 Success，TestExit 状态 0。使用独立 -userdir 和 -WiraRouteTest，1280×720 RenderOffscreen，自启动图点击 START，运行中按键和视角由自动化控制。关闭声音、无头显。没有通过注入任务完成状态跳过流程。不是 Selected Viewport、New Editor Window、真人手感或 VR 验收。

1. Tutorial 完成自由转向、货车车顶、Scanner、训练 Circuit、逮捕、1 枚训练 Codex 和 Portal。
2. Main 首次接敌刻意不反击，40 HP 冲刺及随后攻击使 Wira 战败，出现 Mission Failed，点击 RETRY，重新加载角色和新 200 HP 嫌疑人。再次无按键转向通过。正常重玩完成逮捕、Code Lock、Circuit、Records 和 3 枚 Fragment。在终端选 Continue Exploring，重新进入并选 Next Level。
3. Lvl2 加载 200 HP Cable Thief。普通电击两次各 10 HP。完成逮捕、Timing、Crane、Pressure 和 3 枚 Core，手动通关后返回菜单。两城均在逮捕 1 和 Codex 3 后解锁。三次 WIRA_SAVE verified。检查的是独立存档往返，未覆盖玩家原存档。
4. check_infrastructure.py 通过 4 次地图访问，含中途失败。check_holo.py 通过 LMB 33、E 25、同帧探测 7。未见该回归的 Error、Ensure 或 Fatal。Scanner 重试后 Main 关闭 / 开启均值为 16.691 / 17.101 ms，Lvl2 为 16.687 / 16.883 ms，均为短采样，不是全局性能保证。
5. 下一步先做实际设备听测与手工输入，检查手指、贴墙、窄路、斜坡及 Main 静态灯光。VR 和两张未来地图仍需单独测试。本轮没有正式 Level 3 或 Boss 关卡通关结论。
