# Wira · 2026-12-26 动画库接入记录

> 2026-12-28 · 沿用原动画库，增加独立 VR 手套与姿态，不重新烘焙原战斗动作。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

本次沿用 UE 5.7.4、Wira.uproject、PC 键鼠、原有角色、关卡与战斗数值。前一版打包验收及 Mixamo、Suzuki、Bullpup 清单见 [12 月 23 日记录](WIRA_FINALE_QA.md)。备份目录为 `WiraPatchBackups/20261226_165058_Paragon`。尚未完成的验收不能从旧版继承。

## 来源与筛选

UE Asset Registry 在本机 WiraAnimationLibrary 项目中识别出 1,144 个 AnimSequence 和 286 个 Cascade ParticleSystem。未发现 NiagaraSystem。素材由项目所有者放入库。没有下载替代包，也未直接修改源包。Epic Games 的 Fab 说明允许在 Unreal Engine 项目中使用这些素材，并限制将其商标用作游戏名称或广告。链接为 [Crunch](https://www.fab.com/listings/c23ee3a7-4a73-4a83-9061-30b682d269f8)、[Feng Mao](https://www.fab.com/listings/af344d79-eca6-4b6c-aae9-87c617a27ba1)、[Khaimera](https://www.fab.com/listings/e7c665c1-8c13-42f0-9152-0753008853d7)、[Kwang](https://www.fab.com/listings/f4c67e92-b976-4b5b-ab9f-4c25b010f6f3)、[Riktor](https://www.fab.com/listings/edaa6546-f31e-4894-9ee9-0600829e0fff)、[Shinbi](https://www.fab.com/listings/e3b7b93c-2633-4f60-8cf1-8ee5bf7de4a9)、[Steel](https://www.fab.com/listings/5c0e13c1-8d00-4213-8a05-5c501c01548d)。未核验个人账户交易记录或第三方步枪公开分发许可。轻量上下文只记录资产名和动作元数据。

| 库 | AnimSequence | Cascade | 在 Wira 的用途 |
|---|---:|---:|---|
| Crunch | 142 | 25 | Idle_Combat 用于 Guard 和 Hero。Ability_Combo_01、02 用于六套骨骼的左右拳，Mat Rempit 左拳改选 DashingCross。Primary Impact 用于近战命中 |
| Steel | 186 | 49 | VIP 待机、移动、ShieldBlock Deploy 和机械掌。使用 Melee A 的重心和肩膀动作，保留右掌横向蓄力、前推、停留及手腕校正。ShieldBashImpact 用于掌击和过载 |
| Riktor | 164 | 47 | Cable 的战斗站姿、步态、镜像 ShockingPunch v3。VIP 蓄力采用 Hook Cast。ShockPunch Impact Burst 用于 Cable 电击 |
| Khaimera | 146 | 38 | Scavenger 前进和 E_Ability_Throw，移除对原有武器的依赖 |
| Shinbi | 133 | 41 | Scavenger 相对朝向后退时选择 Jog_Bwd。向前撤离沿用前进步态 |
| Kwang | 177 | 35 | LightStrikeImpact 用于护盾破除和致命击倒。已比较 Q Throw 双手投掷，选用更适合右手装置的 Khaimera |
| Feng Mao | 196 | 51 | 采样 Dash_Attack、HitReact_Fwd、Jog_Fwd、Walk_Fwd，未采用持械或 Additive 候选 |

Khaimera 示例地图 Lighting_Background 有旧 BuiltData 警告，Riktor 的另一个候选 ShockingGround_Shockwave 缺少 /Game/Effects/Meshes/Shapes/SM_BowlWave。两项均未迁入。经 AssetTools 的 migrate_packages 迁入 4 个 ParticleSystem、22 个 Material、1 个 MaterialInstanceConstant、14 个 MaterialFunction、7 个 StaticMesh、52 个 Texture2D、2 个 VectorFieldStatic。迁移前所有目标均不存在。没有导入 Paragon 角色、皮肤、关卡、音乐或演示工程。

## 动画与战斗

- 读取 UE 原始 AnimPose、六个目标模型的参考骨骼和骨长，离线重新计算 Hips、脊柱、肩膀、四肢与手腕。通过双骨 IK、原地化和腕部接触约束适配不同体形。按原命中时间把拳和掌击的接触点映射到 40%，投掷释放于 0.43 秒。没有改伤害、弹道终点、预警半径或胜利判定。
- 现有 UWiraPoseInstance 在首次选择每个动作时优先读取对应 M_A_Lib_* 的第一轨，继续保留自定义 OverrideAnimation、Mat Rempit 原生步态、M_A_Fin_*、武器 IK 和旧 FK 回退。参数 -WiraLegacyTakes 与 -WiraNoLibraryFX 可分别用于对照。没有新建 Animation Blueprint、IK Retargeter 或 Control Rig Blueprint。Guard、Hero、Cable、Rover、VIP 的 22 骨模型无法独立弯曲手指。Mat Rempit 为 65 骨。
- 暂存文件在 Saved/Library 下。catalog.json 为源库目录，Samples 为骨骼关键点，manifest.json 为逐动作来源及接触位置，migrated.json 为特效包和依赖的类别，takes.json 为帧数、时长和骨骼数量。运行时无需源库。所有旧 Take 保留。
- 特效仅在已接受近战命中、敌人释放、破盾或击败事件触发。原警告圈、视线和电击逻辑保留。已有声音和步枪、Suzuki 音效接线见旧版报告。本轮没有引入音乐或改动音量。

## 修改范围

- Source/Wira/AI/WiraEnemyCharacter.h、WiraSignatures.cpp
- Source/Wira/Combat/WiraCombatComponent.cpp、WiraPoseInstance.cpp
- Source/Wira/Tests/WiraBake.cpp、Config/DefaultGame.ini
- Tools/Finale/motion.py，新增 Tools/Library 下的 probe、sample、migrate_fx、retarget、check_keys、bake、verify 工具
- Wira_Context_Tools/finale_snapshot.py 及 Docs/WIRA_*.md

## 验收记录

- 独立检查。Tools/Library/check_keys.py 逐帧验证了 25 段、1,583 帧、36,718 个骨骼变换。骨骼顺序、时刻、四元数、骨长、有限值和运动检查通过。重定向工具额外验证了近战及投掷接触帧的方向和高度。实际运行中的时间和形变另验。

- 离线校正。复核时发现 14 段攻击动作出现相邻帧手臂旋转突变，最大约 174°。Tools/Library/smooth.py 使用连续的手臂方向和肘部扭转校正，围绕接触关键帧双向约束。14 段的最大局部跳变降到约 44°。第二次 check_keys.py 对全部 25 段复测通过。骨骼数据合格不能证明近景手指和衣袖已经精修。
- UE 编译。LibraryBuild1 成功。LibraryBuild2 因 UAnimSequence::IsCompiling 为 protected 报 C2248，改用公开的 WaitOnExistingCompression。LibraryBuild3、4 成功。只有 WITH_EDITOR 首次切入片段时会等待未结束的压缩。
- UE 资产。LibraryBake 创建 25 个 A_Lib_* 和 25 个 M_A_Lib_*。校正前在 WiraPatchBackups/20261226_193246_LibrarySmooth 备份了全部 50 个新包。LibraryRefine 只通过 UE API 调整本轮资产，哈希复核显示仅 14 个获选 Sequence 发生变化。LibraryVerify 和 LibraryVerifyB 使用六个时点重载采样、核对 Skeleton、骨骼名、时长、位移与四组 FX 的包依赖，均为 0 error、0 warning。另有一份中途源码备份 WiraPatchBackups/20261226_193111_LibraryQA。
- UnrealEditor -game 渲染。首次 LibraryLab 中 Scavenger 先打普通拳，测试时 HP 90，未在预定时刻进入 Throw，连带后撤、单次逮捕失败。此前用固定秒数安排特殊攻击，可能等到 AI 已进入 160 cm 以内才开放特殊攻击。新测试在电击时预置冷却，通过移动输入保持投掷距离，额外检查实际 Windup，接近逮捕时提前松开前进。没有放宽伤害或逮捕条件。LibraryLabB 通过 20 项，包括左右拳各 10、踢击 10、击退 80 cm、电击 15、投掷 50、后撤、Scanner、击倒和一次 E 逮捕。
- 首次 LibraryBossLab 普通拳未击中，Fight_Brawler00003 显示参考姿势。后续掌击扣了 50，两个依赖普通拳的 HP 断言也随之失败。加入压缩等待、接触窗口内定格、手腕距离日志和离线修正后，LibraryBossLabB 通过 22 项。实测右拳距离 37.1 cm，判定阈值仍为 64 cm，HP 100 → 85 → 35。Fight_Brawler00004 显示真实接触姿势。多项修正共同复测，无法单独确定首次显示参考姿势的唯一原因。CombatLab 有直接布置和注入伤害，使用独立模拟场景，不能代替实际通关。
- 额外文件。Source/Wira/Tests/WiraCombatAutomation.cpp、Tools/Finale/collect_stills.ps1、Tools/Library/smooth.py、refine.py、audit.py。原 77 对 A_Fin_* 和 M_A_Fin_* 保留。资产来源清单按实际引用导出，不包含原始动作包。

## Win64 Development 交付与回归

| 项目 | 结论与证据 |
|---|---|
| 编译、Cook、Stage、Archive | 通过。LibraryAUAT.log 记录 BuildCookRun 382.01 秒，ExitCode=0。Cook 统计 0 error，73 条 LogText 全部来自 /Game/Maps/Main。没有改原图。首次编译特效时可用物理内存一度低于 1 GiB，完成前触发 GC |
| 交付 | Saved/Wira_PC_20261226_LibraryA/Windows/Wira.exe。保留同目录 Engine 和 Wira 子目录及 ThirdPartyNotices.txt。49 个文件共 2,019,170,959 字节。未覆盖 12 月 23 日的 FinaleA |
| 完整流程 | 通过。LibraryFull.log 及 Tools/Finale/check_route.py 均成功。1280×720，从点击 START 到回主菜单约 13 分 30 秒，494 张实际运行截图。自动化使用模拟输入和独立测试存档。QA 路线没有用 TeleportTo 跳过步行环节，游戏本身的房间切换和最终战部署保留 |
| 九题和任务 | 通过。三关各 3 个不同 Codex、1 次逮捕，九种 WALK_SOLVED 均记录 H=3。教学另有练习。包含主关失败重试、Tower 第一个 Codex 后重启，重取 L03_01 计数为 1。两次 NEXT LEVEL、三次 CONTINUE EXPLORING 和一次 FINAL ENCOUNTER |
| 最终战 | 通过。同地图两次 FINALE_DECK clear=1 nav=1。失败重试无需重做第三关，重新取得步枪。三阶段、护盾破除、致命终结、3.32 秒后结算、一次 FINALE_WON、存档回读和 MAIN MENU 均有日志 |
| 1920×1080 专项 | 通过。LibraryDuelMain 的摩托撞击损失 40，成功闪避损失 0。LibraryDuelLvl2 的电击每次 30，层数 1、2、3。只有这两组战斗专项使用 1080p |
| 闪避、冷却和恢复 | LibraryAvoid.log 的 11 项检查通过。包含伏击 10 点、走出装置范围、躲开电击不叠层、接地冷却、一秒释放和保护期、八秒消退。合计 20 + 22 + 11 = 53 项，不重复计算另两次录制回放 |
| 动画和特效 | Tools/Library/audit.py 交叉核对 LibraryLabB、LibraryBossLabB、LibraryFull、LibraryDuelMain、LibraryDuelLvl2。共 71 个片段名，全部 25 个新增片段均有 FIN_CLIP 记录，4 组特效均有 WIRA_FX 记录。表示加载与触发，不能证明每帧外观无误 |
| 复查视频 | 两个 800×450 的 -WiraReviewFrames 测试均通过。Tools/Finale/review.py 按实际画幅编码。Saved/Finale/LibraryPlayerReview.mp4 为 113 个采样，14.46 秒。LibraryBossReview.mp4 为 155 个采样，19.25 秒。二者为无声 H.264，按采样间隔近似排布，时间间隔取整，重试换图处有剪接，无法反映连续实时帧率 |
| 视觉复核 | 从实机画面检查了 Guard、左右拳、命中特效、投掷、摩托、蓄力、掌击、倒地、步枪、最终战和游戏完成页。35 张当前截图及历史对照见 Saved/Library/Stills/Index.md 或轻量包 Screenshots/Finale/Index.md。历史画面取自已通过的前版或更早版本，视角和动作时刻有差异 |

### 性能和已知限制

- 每 1–2.25 秒一段的 WALK_POS 计数估算 Tutorial、Main、Lvl2 和 Tower 帧率中位数分别为 46.6、43.0、44.7 和 43.6。Main 最慢一段约 9.9。显卡负载和录屏会影响结果。相较上一份采样有波动，没有进行同等条件下的 GPU 对照测量。
- LibraryFull 无 Error 或失败断言。扣除重复转录后仍有 1,167 条 StaticMesh、20 条 Material、5 条 CrowdFollowing 和 2 条 CharacterMovement 警告。包括不兼容的 Nanite 材质、M_Default 与 M_ClearCoat 的 bUsedWithNanite 标记及长帧移动子步耗尽。未全局修改引擎材质或同学的地图。
- 部分完成。近景手指不能逐指握拳，个别视角能看到前臂衣袖边缘。外部镜头未加世界步枪。Wira 失败时暂停会影响完整倒地展示。没有逐帧复核全部动作衔接，也未证明无穿模。
- 尚待人工。全部自动化采用 -NoHMD、-nosound 和 -RenderOffscreen。没有测试扬声器、Selected Viewport / PIE、真人键鼠手感或头显。当前 Windows 版为 Development。公开分发前仍需核验步枪及其他第三方素材使用权。

### 手工复核方法

1. 打开完整 Windows 目录下的 Wira.exe，进入 START。按 0 切换徒手，交替按 Left Mouse Button 和 Right Mouse Button，再按 F。检查近景护甲、护手和出拳音量。
2. 在 Level 2 离开电击预警圈后再接近敌人。按 R 开关 Scanner 检查中间加号与扫描标线，确认 HUD 在暗处可读。
3. Level 3 达到 3/3 Codex、1/1 逮捕后走到 Deployment Terminal 按 E，选择 FINAL ENCOUNTER。走到金色武器台按 E，破盾时按 1，切回 Bullpup 按 2。试听破盾、倒地和结局。验证 MAIN MENU 后再测试 QUIT。
4. 需要检查骨骼时用 Wira.uproject 打开 Content Drawer → Wira → Campaign → Combat → Takes，筛选 A_Lib_ 与 M_A_Lib_。在 Play 下拉菜单分别用 Selected Viewport、New Editor Window (PIE) 检查第一人称动作及 Pause 返回。
