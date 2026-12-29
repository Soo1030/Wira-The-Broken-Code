# Wira · Core Tower 最终战与战斗动画验收

> 2026-12-28 · 取消 VR 的终局入口排除，保持原有授权、重试、击败和结算流程。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

当前交付为 Saved/Wira_PC_FinalCombatPolish_02/Windows/Wira.exe。保留整个 Windows 文件夹。UE 5.7.4 的 WiraEditor 和 Win64 Development 包构建通过。第二版 FeelGlowB 通过严格全程检查，覆盖九类谜题、四次逮捕、十份不同拾取、终局失败重试、一次胜利和返回主菜单。VisualD 与第一候选包均保留。 终局仍在同一张地图，保留护盾与非致命限制。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

2026-12-22 至 23 日，UE 5.7.4，Win64 Development。项目入口为 Wira.uproject。本文更新此前“等待独立 Boss 地图”和“战斗录制仅供预览”的记录。旧章节仅说明当时的状态。

## 如何游玩

1. 从 L_MainMenu 选 START，依次通过 TutorialMap、Main、Lvl2、Lvl_FirstPerson。三个正式调查关各有 3 份 Codex、1 名需逮捕的嫌疑人。Tutorial 用自己的目标。
2. 第三关完成 Firewall、Memory 和 Integrity，领取全部奖励并非致命击倒 Scavenger，按 E 逮捕。到 Deployment Terminal 按 E。可选 CONTINUE EXPLORING，重新与终端交互后选 FINAL ENCOUNTER。
3. 画面淡出，原地图的任务状态保留。Wira 恢复 100 HP。面向金色标识的武器台，靠近按 E 领取 Bullpup。Boss 在领取前不会攻击或受伤。按 2 切到步枪，RMB 瞄准，LMB 射击。0 切回徒手，1 切换 Stun Gun。
4. VIP 初始 500 HP。观察手掌与橙色区域并侧移。350 HP 及以下开盾，按 R 对准 Boss 检查弱点，用 1 的 Stun Gun 射击破盾，切回 2 输出。护盾恢复后可以重复操作。150 HP 及以下进入过载，留意地面范围。非致命伤害最低保留 1 HP。
5. 失败可点 RETRY，或在战斗中用 F5 重置到当前关卡内的最终战起点。必须重新领取步枪。已完成案件和胜利标记写入现有存档系统，战斗中途重试依赖当前 World。退出程序后没有新增的读档选关界面。
6. 致命一击后，等待机械失控、倒地、停留和消散。GAME COMPLETE 可回 MAIN MENU 或 QUIT。

## 场地和任务

- 复用 /Game/FirstPerson/Lvl_FirstPerson。中央八角平台 Plane23 地面约 Z 1802.73 cm。几何中心是柱体，东侧已有 Memory 设备。使用西侧通道，出生时两者间距约 7.10 m。没有新建 Level 4、覆盖队友地图或添加全局碰撞墙。
- FinalRouteA.log 的两次 FINALE_DECK 都记录 clear=1、nav=1。部署前地面、胶囊与视线检测通过，UNavigationSystemV1 找到完整路线。初始化坐标以 cm 为单位，角色落地时会再贴地。

| 运行时对象 | X | Y | Z |
|---|---:|---:|---:|
| Wira | -614 | 1120 | 1893.733 |
| Boss VIP | -614 | 1830 | 1896.733 |
| Bullpup 武器台 | -695 | 1315 | 1855.733 |

由 AWiraGameMode 控制切换，复用 AWiraEnemyCharacter、AWiraRifleLocker、UWiraCombatComponent、UWiraProgressSubsystem 和原有按钮。Retry 清理本次生成的 Boss 和武器台后重建，清除受击、武器授权、电压、冷却和动作。按键不会绕过授权。保留原有三阶段伤害值，普通地图的嫌疑人仍走非致命逮捕。PC 的 UWiraGamePanel 采用新增的既有样式页面，未新增 Widget Blueprint 文件。普通视野是小型浅色加号，扫描环、弧线和中心测距跟随真实 Scanner 状态与 EffectAlpha。

## 资产和动画

| 数据来源 | 使用情况 | 验收边界 |
|---|---|---|
| Kicking.fbx | Wira 左右脚，裁切起跳位移，前踢 IK 对齐 43% 判定 | 实际右踢命中及击退有测试。左踢只做数据验证 |
| Reaction.fbx、Hit Reaction.fbx | 前者用于 Hurt，后者用于受到击退的 Impact | Wira 的短受击采用 Reaction，后者原动作位移更大。需观察头肩和手部变形 |
| Being Electrocuted.fbx | Shock 取站立片段，避免误播倒地 | 确认片段存在。各电压阶段要分开验收 |
| Dying.fbx | Wira、VIP 的 Fall，VIP 倒地后消散 | VIP 已运行。Wira 的失败界面立即暂停，完整倒地演出未验收 |
| Idle Aiming.fbx | 枪械持握和瞄准基础动作，离线手部 IK，PC 步枪额外使用 Grip、Support Socket | 第一人称按镜头保持稳定。支持手、指节和近距离遮挡待人工复核 |
| Standard Walk.fbx | 移动片段，原地化，保留 Mat Rempit 原有步态 | 未验证所有坡面和步频 |
| Brutal Assassination.fbx | 已检查，未用于游戏 | 旋转和致命动作不适合非致命逮捕 |
| 另行制作的关键姿势 | Guard、左右拳、上铐、跪地、骑行、刹车、抛掷、蓄力、掌击等由 Tools/Finale/motion.py 生成骨骼关键帧 | 手部和机械掌受现有骨架限制，尚未达到逐指精修标准 |
| Suzuki | 导入 SM_FinFrame、SM_FinFront、SM_FinRear。简化车体并拆分轮组，轮胎转速按不同半径调整 | 不替换 Mat Rempit 角色或原有冲撞逻辑 |
| Sci Fi Bullpup Rifle 10k | SM_FinBullpup，原贴图重建材质，Muzzle、Grip、Support Socket。武器台和第一人称使用同一模型 | 保留现有武器状态机，无新增弹药系统。外部视角未增加世界模型 |
| Paragon | Crunch、Feng Mao、Shinbi、Riktor、Kwang、Khaimera、Steel 均未导入 | 本地没有找到可用资源包，未从非官方渠道获取。没有引用其人物或特效 |

在 /Game/Wira/Campaign/Combat/Takes 下新增 A_Fin_* 和 M_A_Fin_*。六套目标骨架为 Guard、Hero、MatRempit、Cable、Rover、VIP。UWiraPoseInstance 从 Montage 的第一轨获取 Sequence，游戏线程选择动作与时钟，动画工作线程采样和混合，成功后跳过旧的整身程序化重置。保留 UFKControlRig 回退、项目原生步态和 OverrideAnimation。没有改写现有 Animation Blueprint，没有单独创建 IK Rig、IK Retargeter 或 Control Rig Blueprint。离线转换以采样的骨骼方向、原骨长和双骨 IK 为主。说明表保留了哪些动作是手工设置关键姿势再插值生成的。

拳击接触在动作 40%，踢击 43%。仅在一次伤害判定完成后的最后 150 ms 接受一次反手缓冲，沿用原冷却。PC 近战命中时只延长当前接触姿势 40 ms，启动参数 -WiraNoImpactHold 可禁用，不暂停世界或镜头。保留现有声音，移除步枪命中时的 Stun Gun 电击音，在步枪命中时复用机械冲击音。复用现有警戒区域、闪电、护盾、枪口、消散材质和音效。没有新下载 Niagara、Cascade 或音频包。

## 编译与检查

- 静态检查。备份 WiraPatchBackups/20261222_185825_Finale 和 20261223_020430_FinaleVerify。后者含新增步枪添加 Socket 前的副本。没有直接编辑二进制包。无 Config、原地图或既有 Blueprint 修改。
- 独立测试。g++ 编译 Tests/rules_tests.cpp，4328 项通过。Tools/Finale/check_keys.py 通过 77 段、2746 帧、77225 个骨骼变换的结构、有限值、骨长与四元数检查。Tests/test_clean_tools.py 的顶层断言有输出，unittest discovery 报 0 个用例，未计入测试总数。
- UE 资产验证。FinalProps 首次 Commandlet 触发 Slate 断言。改成 -ExecutePythonScript 后 FinalPropsB 报 FIN_PROPS_OK。FinalBake 刚保存时的即时校验失败，重新加载后 FinalBakeB 报 FIN_MONTAGES_OK 77。FinalVerifyA 使用 UE AnimPoseExtensions 在每段六个时刻取样，校验了骨架、骨骼名、时长、运动及有限值，并验证三个 Socket，0 error、0 warning。
- Unreal C++。Tools/Build.ps1 对 WiraEditor Win64 Development 的 FinalBuild2、3、4 均成功。FinalBuild4 含步枪双手对齐和后续 HUD 修正。
- UnrealEditor -game。FinalRouteA 单关自动路线通过。包含终端重新进入、武器授权、失败重试、三阶段、真实切枪、消散、胜利存档回读和 MAIN MENU。使用模拟输入。独立 CombatLab 也使用直接状态布置与伤害注入，不能替代流程验证。FinalLabB 的 19 项和 FinalBossLabB 的 22 项检查通过。
- 录屏限制。早期 FinalLabA 开启逐帧 PNG 保存后每帧时间变长，Scavenger 50 伤害和后撤两项失败。FinalLabB 关闭连续写盘后两项通过。低帧率交互仍应补测。FinalBossLabA 连续采样通过。Saved/Finale/FinalLabA.mp4 是 78 个实际样本，FinalBossLabA.mp4 是 109 个实际样本。均为早期、静音、低采样复查片段，按原时间近似排布，未用插值合成动作。
- 这些测试使用 -RenderOffscreen -nosound -NoHMD。没有证明音量、实际扬声器、真人手感、编辑器 Selected Viewport PIE 或 VR 头显体验。

## 需要人工验证

1. 在 Epic Games Launcher → Unreal Engine → Library → Fab Library 中，搜索上述七个包。可使用 UE 5.7 Blank 项目 Wira_Animation_Library 暂存。逐个选 Add to Project，查看受支持版本。无法选择 5.7 时，先在兼容版本的暂存项目检查，再用升级副本验证。只对所需动作与特效使用 Content Browser → Asset Actions → Migrate，先检查依赖和命名冲突。不要把演示地图或整包覆盖进 Wira。
2. 打开 Wira.uproject，在 Content Drawer → Wira → Campaign → Combat → Takes 预览 A_Fin_* 和 M_A_Fin_*。重点看 Guard 近景手指、摩托车把手和脚踏、Boss 掌击接触、枪托与肩的对齐。使用 Play 下拉菜单分别选择 Selected Viewport 和 New Editor Window (PIE)，复核 R 切换、暂停恢复、武器解锁和失败重试。
3. 使用完整 Windows 文件夹运行 Wira.exe，开启声音，人工检查连续左右拳、设备投掷提示、护盾解除、击败后的音效和 QUIT。若要做公开发行，先核对随附步枪及其他团队素材的许可。

## 素材说明

2017 SUZUKI GSX-R 600，作者 dragos12_。[模型来源](https://sketchfab.com/3d-models/2017-suzuki-gsx-r-600-213987aa811240328b97b125e35e22a2) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。修改包括网格减面、移除支架、拆轮、比例和坐标调整、贴图与材质转换。授权说明见 Tools/Finale/ThirdPartyNotices.txt。步枪 ZIP 中未发现足以确认公开分发许可的说明。许可复核入口有 [Adobe Mixamo FAQ](https://helpx.adobe.com/creative-cloud/faq/mixamo-faq.html) 与 [Fab 获取和下载资源](https://dev.epicgames.com/documentation/fab/purchasing-and-downloading-assets-in-fab)。未将源 FBX、GLB 或第三方工程打进轻量上下文。

## 文件清单

- `Source/Wira/AI/WiraEnemyCharacter.cpp`
- `Source/Wira/AI/WiraSignatures.cpp`
- `Source/Wira/Characters/WiraCharacter.cpp`
- `Source/Wira/Characters/WiraCharacter.h`
- `Source/Wira/Combat/WiraCombatComponent.cpp`
- `Source/Wira/Combat/WiraCombatComponent.h`
- `Source/Wira/Combat/WiraPoseInstance.cpp`
- `Source/Wira/Combat/WiraPoseInstance.h`
- `Source/Wira/Combat/WiraRifleLocker.cpp`
- `Source/Wira/Game/WiraCampaign.cpp`
- `Source/Wira/Game/WiraFinale.cpp`
- `Source/Wira/Game/WiraGameMode.cpp`
- `Source/Wira/Game/WiraGameMode.h`
- `Source/Wira/Game/WiraProgressSubsystem.cpp`
- `Source/Wira/Game/WiraProgressSubsystem.h`
- `Source/Wira/Tests/WiraBake.cpp`
- `Source/Wira/Tests/WiraCombatAutomation.cpp`
- `Source/Wira/Tests/WiraRouteAutomation.cpp`
- `Source/Wira/UI/WiraCampaignPanel.cpp`
- `Source/Wira/UI/WiraGamePanel.cpp`
- `Source/Wira/UI/WiraGamePanel.h`
- `Source/Wira/UI/WiraHUD.cpp`
- `Source/Wira/UI/WiraPlayerController.cpp`
- `Source/Wira/UI/WiraVisor.cpp`
- `Tools/Finale/ThirdPartyNotices.txt`
- `Tools/Finale/bake.py`
- `Tools/Finale/check_keys.py`
- `Tools/Finale/check_route.py`
- `Tools/Finale/collect_stills.ps1`
- `Tools/Finale/import_props.py`
- `Tools/Finale/motion.py`
- `Tools/Finale/props.py`
- `Tools/Finale/review.py`
- `Tools/Finale/survey.py`
- `Tools/Finale/verify.py`
- `Wira_Context_Tools/finale_snapshot.py`

本次另更新全部 17 个既有 Docs/WIRA_*.md 条目。新增 UE 资产范围为 Content/Wira/Campaign/Combat 下 4 个 SM_Fin* 网格、8 个材质、25 张纹理，以及 Takes 中的 154 个动画包。

独立补测通过 WiraCampaignCollections、WiraGuidanceProgression 和 WiraMarketCode，覆盖收集及退出条件、九题提示、900 种密码和 2700 次纠正。Win64 Development 打包 FinaleAUAT.log，BuildCookRun 230.76 秒，处理 2375 个包。73 条 LogText 警告全部来自 /Game/Maps/Main 的 FText 序列化，0 error。

## 2026-12-23 打包回归补录

- Windows Development 存档在 `Saved/Wira_PC_20261223_FinaleA/Windows/Wira.exe`。整个 Windows 目录共 1,999,683,021 字节。FinalFullA.log 的 1280×720 键鼠模拟路线和 Tools/Finale/check_route.py 均通过，约 13 分 22 秒，产生 494 张截图。包含 Main 失败、Tower 收集 1 个 Codex 后 F5、终端继续探索与重入、最终战失败重试、三阶段、胜利读档及回主菜单。FINALE_WON 只出现一次。
- FinalDuelMain、FinalDuelLvl2 分别通过了冲撞命中 40、躲开 0 和三次 30 点电击测试。WALK_POS 采样间隔估算 Tutorial、Main、Lvl2、Tower 中位帧率约为 59.3、55.4、43.5、55.2。Main 最低区间约 8.6，无法替代 GPU Profiler。
- 旧版运行仍有 Nanite 透明材质、M_Default/ClearCoat 使用标记、CrowdFollowing 和换图时的 CharacterMovement 警告。记录为历史基线。本报告上文的 Paragon 获取步骤和状态仅适用于 12 月 23 日。12 月 26 日已在 WiraAnimationLibrary 检测到七个包，无需再次 Add to Project。
