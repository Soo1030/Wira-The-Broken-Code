# WIRA 战斗手感与 PC 验收

> 2026-12-28 · 保留 PC 表现。VR 采用手持武器视觉反馈，避免将 PC 后坐力施加到头显。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

2026-12-27 · E:/Wira_Clean_Project/Wira.uproject · UE 5.7.4

[本机离线回放](../Saved/Feel/Review.html) · [性能](WIRA_PERFORMANCE_REPORT.md) · [声音](WIRA_COMBAT_AUDIO_MAPPING.md) · [动作](WIRA_ANIMATION_ASSET_MAPPING.md) · [特效](WIRA_VFX_ASSET_MAPPING.md)

当前交付为 Saved/Wira_PC_FinalCombatPolish_02/Windows/Wira.exe。保留整个 Windows 文件夹。UE 5.7.4 的 WiraEditor 和 Win64 Development 包构建通过。第二版 FeelGlowB 通过严格全程检查，覆盖九类谜题、四次逮捕、十份不同拾取、终局失败重试、一次胜利和返回主菜单。VisualD 与第一候选包均保留。

本次在原项目调整战斗局部光、空间音效、命中反馈、受击方向、敌人特殊招式、长帧判断和 Scanner。保留现有地图、任务、谜题、按键、武器权限、逮捕、存档格式和战斗数值。

## 实施范围与数值

- **资源保护**。修改前的副本在 WiraPatchBackups/20261227_134642_Feel/，哈希见 Saved/Feel/baseline.json。音频检查器再次改动前另存于 WiraPatchBackups/20261227_234119_FeelAudit/。E:/FabLibrary 与 E:/Unreal Game Project/WiraAnimationLibrary 均存在。使用原项目本地资源，无新迁移的动画、Montage、粒子、声音、地图、Blueprint 或插件。映射表保留原始资源的完整路径。Tools/Visual/verify.py 校验 309 个历史包、5 张地图和 1,965 帧动作。Tools/Feel/check.py 对照先前资源、配置、VisualD 与战斗默认值。
- **平衡**。玩家左右拳、踢击各 10，踢击空旷上限 80 cm，Stun Gun 15，终局 Bullpup 20。Mat Rempit、Cable Thief、Scavenger、Boss VIP 的 HP 分别为 200、200、250、500。普通攻击 10、10、10、15，特殊攻击 40、30、50、50。三类普通嫌疑人仍需逮捕。只允许实弹终结 VIP。以上是 C++ 默认值和抽样运行结果，没有逐一审计所有 Blueprint 覆写。
- **照明**。视线与距离符合条件时启用 193 cm 无投影局部灯，蓄力时向手部过渡，命中后约 0.18 s 衰减。第一人称使用 76 cm 补光。第一候选包偏暗，第二版将角色和手部 InverseExposureBlend 设为 0.94 与 0.84。保留全局曝光和三种供电状态。可用 -WiraNoCombatLights 对照。
- **动作与接触**。只给实际命中保留原 40 ms 局部停顿，不改变全局时间。保留原攻击接触时刻和恢复，收紧起手表现。出拳挥空没有命中声和火花。后坐只作用于武器相对变换。电击枪蓝色短回弹，步枪暖色枪口并有更强回弹、机械和金属命中层。保留瞄准和握持 IK。
- **方向**。把攻击者到目标的水平向量转到骨架空间，在 Hurt、Impact、Shock 的 Spine 叠加短时偏转，普通约 7.2°、重击约 12.6°。骑乘、护盾、阶段转换和逮捕等受保护姿态不套用。不增加硬直。
- **长帧**。原先 AI 可能在骨骼更新前读取拳头而错过接触窗。当前只对攻击范围内候选在同帧骨骼计算后复核，保留时间窗、距离、遮挡和 Delivered 单次门。FeelGlowB 记录过 72.6 cm 大于 64 cm 的拒绝判定。击退按原 395 cm/s 分成不超过 24 cm 的扫掠步，仍受 80 cm 总量和阻挡限制。电击开始帧不再倒扣施加前的帧时。
- **Mat Rempit**。复用 Suzuki、Ride、Rush、Brake 与座位。加入发光车灯、消隐和重现时的尘雾、跟随引擎与制动淡出。没有更换车把和脚踏 IK 或增加驾驶模式。
- **Cable Thief**。双手之间短弧、蓄力局部照明、释放余光和过载声。三层规则和窗口保持。
- **Scavenger**。原 Disc 增加钢壳、深色凹槽、核心和分段接点。保持手部起点、抛物线、185 cm 半径和撤离逻辑。落地停止旋转，播放一次落地声并在脉冲后消隐。
- **VIP**。右前臂发光点、掌击、护盾冲击环、破盾和末阶段限频故障火花，倒地增加机械声。保留原阶段事件和同图终局。一次跨两阶段仅发到达阶段声音。
- **HUD**。Scanner 避让 1280 × 720 基准下从 (738,346) 开始的 92 × 24 距离框。成功逮捕后清除原目标焦点、暂存提示及扫描标记并刷新 HUD。保留其他 UI。

## 编译与运行证据

- Saved/Logs/FeelBuildLit.log 记录 WiraEditor Win64 Development 成功，163.73 s。FeelUATLit.log 记录 BuildCookRun 370.62 s，ExitCode 0，Cook 0 error、73 warning，含 FText 转换警告。完整 Windows 目录 49 个文件、2,033,888,146 字节。
- 独立 MSVC 回归见 FeelIndependent.log。4,328 条规则检查、收集与出口、九题提示与 Crane 路线、900 个密码与 2,700 条纠错通过。FeelRules 为 Unreal 规则测试。下面隔离测试在 UnrealEditor-Cmd -game 中完成，先于最终曝光调整。所有日志名对应 Saved/Logs/<名称>.log。

| 运行 | 观察和断言 |
|---|---|
| FeelPlayer · 24 条 | 左右拳和踢击各 10、挥空不扣血、电击 15、抗性、装置只扣一次 50、撤离、倒地未计数、按 E 一次后提示与跟踪清空。Deploy1080 与 VisualFullD 存档副本通过 LoadGameFromMemory，完成数 3 / 4，Core 为 0 / 1。未覆写存档，未穷举全部版本。 |
| FeelLow / FeelHigh · 各 22 条 | 分别限帧 12 且 -WiraLowFX，限帧 120 且 -WiraNoRecoil -WiraNoImpactHold。步骤段约 12.15 / 112.51 FPS，踢击均为 80.00 cm，伤害与眩晕断言通过。开关不同，不代表每种碰撞与帧率。 |
| FeelAvoid · 11 条 | 离开装置半径、闪避电击无层数、接地、冷却、释放保护和八秒衰减。 |
| FeelCheckVIP · 22 条 | 拾枪、实弹 20、普通 15、掌击 50、70% 护盾、Scanner 弱点、电击破盾、30% 进阶、禁止非致命终结与逮捕、重试及末段 50。旧 FeelVIP 在录像结束后跨阶段极端测试曾重复播放，复查采用修正后 FeelCheckVIP。 |
| VisualDuelGlowMain / Two · 第二版 | 冲刺命中扣 40，第二轮侧移扣 0。Ride、Rush、Brake 有记录。Cable 三次放电各扣 30，累计 1、2、3 层，控制时间 0.85、0.85、2.85 秒。 |

## 完整路线

第一版 FeelCampaign 的 MainRoute 成功，但原严格日志检查因三个无效 CSV 分类警告带 Error 字样而失败。移除无效参数，未放宽路线检查。第二版首次 FeelGlow 在 Tower 逮捕后出现音频硬件超时，XAudio2 重新连接 Realtek 耗时 58.74 s，超过 29 s 的 Focus 限时。保留失败日志。没有证据表明可以彻底排除设备切换时再次停顿。

同配置重跑 FeelGlowB 通过 Wira.Play.MainRoute 和 Tools/Finale/check_route.py。START → Tutorial → Main → Lvl2 → Lvl_FirstPerson → 同图 Boss → GAME COMPLETE → MAIN MENU。0–8 每个谜题均覆盖，教学和重试合计 11 次解题。训练 1 次逮捕和 1 份 Codex。三关各 1 次逮捕、3 个不同 ID 的 Codex。重试重复的一份未计为新 ID。两次 NEXT LEVEL、最后一关 CONTINUE EXPLORING 后再次交互选择 FINAL ENCOUNTER。Boss 两次准备与取枪，RETRY 后保留 3/3 和 1/1。VIP 结算、胜利事件各一次。WIRA_SAVE verified 五次。

Tower 第一次与重开时的六个目标点共十二次完整路径。只在自动化中为导航初始化保留有限等待。三次干扰落点距离 368.6、230.8、230.4 cm，均在 185 cm 外，触发前后 HP 一致。使用 -WiraSaveProbe、-WiraBayQA、-WiraPadProbe、-WiraOcclusionProbe、-WiraRetryTest、-WiraTowerRetry、-WiraDodgeDevice、-WiraDodgePalm。脚本使用自动输入、内部状态和测试观察视角，不能视为人工通关。

## 实机画面与录音



实机抽查见 Saved/Feel/Review.html。Comparison.jpg 左侧 VisualD、右侧第二版。同画质下，Main 红色骑手、车身和排气管更清楚，Lvl2 断电时可以分辨上身、双臂、脚下亮区和电击枪。保留暗巷，部分手部和 Tower 背景仍较暗。Budget.jpg 在低特效仍有车道方向箭头、骑手和警告条。

Scanner.jpg 取自 VisualFullD 和第二版 FeelGlow 超时前的有效截图。旧 HOSTILE 与 3.7 m 重叠，第二版已经分开。Tower 倒地未上铐时应显示 E，Main 逮捕计数变成 1/1 后提示消失。Current.jpg 选自 FeelGlowB 全程的 492 张截图，包含训练、摩托、装置警告和闪避、护盾、破盾、倒地和结局。动作相位和观察方向不完全相同。

PlayerShots.jpg、VIPShots.jpg 和前两段录像是隔离场景，部分采用侧视观察。可以辨认拳套、踢击、电击枪、干扰装置核心与圆环、步枪和倒地。近景敌方手指仍偏僵，部分动作被 HUD 或身体遮挡。未做逐帧握把、指尖、脚踏接触或四方向人工验收。

| 片段 | 原始帧 | 录音秒 / 墙钟秒 | 峰值 | RMS 左 / 右 | 超幅样本 |
|---|---:|---:|---:|---:|---:|
| FeelPlayer | 124 | 12.267 / 14.727 | 0.494 | 0.0297 / 0.0299 | 0 |
| FeelVIP | 122 | 12.437 / 15.702 | 0.448 | 0.0352 / 0.0402 | 0 |
| FeelShotMain | 157 | 15.979 / 16.116 | 0.286 | 0.0372 / 0.0293 | 0 |
| FeelShotTwo | 281 | 23.125 / 23.208 | 0.212 | 0.0257 / 0.0257 | 0 |

Saved/Feel/Clips 保存同名 MP4、WAV 和 JSON。使用开发版 Review 参数、Unreal Master Submix 双声道 48 kHz、Blender VSE 编码。没有另外配音。前两段来自当次开发中的 UnrealEditor-Cmd CombatLab，先于最终局部曝光补偿，按录音长度调整画面时标。后两段来自最终包 Main 与 Lvl2，896 × 504，ShadowQuality 0，使用同次设备时钟。抓帧会阻塞渲染，24 FPS 文件容器不代表游戏帧率。存在同步误差，尤其前两段。

回听原始录音片段能听到近身打击、枪声和机械声。Main 听到角色语音、引擎加速和冲击制动声。Lvl2 末次放电前有升调，随后为较重的放电声。未发现采样超幅。回听为数字混音节选，不能代替现场耳机定位测试。未确认全关卡的遮挡和衰减曲线。没有用静音启动或只加载资源作为声音通过依据。

初版自动检查把同毫秒所有 S_Surge 都当作重复。FeelGlowB 第 851 帧同时有阶段提示（0.60 / 1.00）和独立机械故障层（0.17 / 1.52）。WiraEnemyCharacter.cpp 的 AdvanceBossPhases 与 WiraSignatures.cpp 的 LastFault 分别控制，后一层有 2.8 s 限频。现按连续 UE 帧分组，只有两种参数严格配对且伴随 VIP_Brace 和 ShieldSparks 才允许同帧复用。仍会拦截旧 FeelVIP 第 519 帧的两次相同阶段声。日志覆盖播放请求，无法排除所有主观听感的叠音。

沿用 VisualD 的 41 套 AnimSequence 和 Montage，未增加动画包或指骨。合并运行记录有 74 个不同动作名，包含 38 条 A_Vis。下方原路径与旧抽样保留。

| 曾缺记录的动作 | 本轮判定 |
|---|---|
| A_Vis_MatRempit_Walk | 原生 A_Rempit_Idle / Walk / Jog 优先，保留备用。 |
| A_Vis_Visor_KickL | F 使用 KickR。左侧无默认按键。 |
| A_Vis_Visor_StunAim | 已触发。见 FeelPlayer 的 FIN_CLIP。 |
| A_Vis_Visor_Walk | 第一人称走 Guard 或持枪移动，保留备用。 |

Training 使用兼容的 SK_Hero Guard、Walk、Hurt、Shock。缺少嫌疑人倒地与受缚动作时，Downed、Knockdown、Arrested 和未覆盖的 Wind 仍走原 FK，日志仍有 WIRA_POSE_FALLBACK SK_Hero。部分敌人为 22 骨，无法达到 52 骨 SK_Visor 的独立指节效果。未重做逮捕动画。

四项独立 C++ 规则测试、Tests/test_clean_tools.py、UE Wira.Rules.MissionAndCombat 均通过。CombatLab 分别验证玩家 24 条、低帧 22 条、高帧 22 条、闪避 11 条、Boss 22 条断言，包含重复覆盖。Windows 包另测两场 Duel 与完整路线。未人工实玩 PIE、测试实体耳机或 VR。

修复长帧采样、空旷踢击位移、Scanner 标签与逮捕后提示残留，以及一次伤害跨两阶段时的重复进阶音。两个历史存档在内存中读取成功。仍有 Nanite 透明材质、地图初始化时的 RecastNavMesh 警告、训练专用动作缺失、敌人手指和部分远灯亮度待查。

优先在 Windows 包手测远处灯光淡出、近战手指与车把、耳机方位和远近衰减。随后用 Unreal Insights 分离 Main 的 PSO、阴影和截图读回开销。PC 尚未稳定 60 FPS，未做头显实测。

## VR 迁移前清单

- 保留 -WiraNoRecoil、-WiraNoImpactHold 两个开关。VR 角色跳过 PC 近战节奏处理。此次没有新增强制头部旋转、平移、摄像机抖动或全屏闪白。
- 下一阶段验证双眼空间警示、手柄射线、双手握持、触觉、声源遮挡、近裁面、头显帧预算和舒适度。本次没有迁移 VR。

## 文件变更

- Source/Wira/AI/WiraEnemyCharacter.cpp
- Source/Wira/AI/WiraEnemyCharacter.h
- Source/Wira/AI/WiraSignatures.cpp
- Source/Wira/Characters/WiraCharacter.cpp
- Source/Wira/Characters/WiraCharacter.h
- Source/Wira/Combat/WiraCombatComponent.cpp
- Source/Wira/Combat/WiraCombatComponent.h
- Source/Wira/Combat/WiraEffects.h
- Source/Wira/Combat/WiraPoseInstance.cpp
- Source/Wira/Game/WiraCampaign.cpp
- Source/Wira/Game/WiraField.cpp
- Source/Wira/Game/WiraMedia.h
- Source/Wira/Interaction/WiraDetectiveComponent.cpp
- Source/Wira/Interaction/WiraDetectiveComponent.h
- Source/Wira/Tests/WiraCombatAutomation.cpp
- Source/Wira/Tests/WiraFeelReview.h · 新增
- Source/Wira/Tests/WiraRouteAutomation.cpp
- Source/Wira/UI/WiraHUD.cpp
- Wira_Context_Tools/finale_snapshot.py
- Tools/Feel/ 下新增 audit_audio.py、audit_lights.py、check.py、clip.py、measure.py、report.py、review.py
- Saved/Feel/ 下的 verify_context.py、performance_notes.py、qa_notes.py 是本地验收和导出辅助文件。
- Docs/WIRA_GAME_FEEL_QA.md、WIRA_COMBAT_AUDIO_MAPPING.md、WIRA_PERFORMANCE_REPORT.md 为新报告。其他 Docs/WIRA_*.md 在原正文前补充本轮结果或索引。

## 手动复测

1. 保留完整 Windows 目录，运行 Wira.exe。先以默认设置开始。首次加载后再走一遍街道，区分首次加载和持续卡顿。
2. 从 START 完成训练、调查、解谜、逮捕。Main 关闭 Scanner 观察 Mat Rempit 行车方向、车灯和刹车声，再用 A 或 D 躲避。按 R 复查距离框与 HOSTILE。逮捕后确认 E 提示消失。
3. 在 Lvl2 断电时面向 Cable Thief，观察蓄力并离开圆圈，检查普通放电、过载和通电后的差异。确认没有持续的摩托声。
4. 在 Tower 检查落地装置并退到 185 cm 外。完成三题、3/3 Codex 和一次逮捕后，从 Deployment Terminal 进入 FINAL ENCOUNTER。故意战败一次，选择 RETRY。
5. 获取 Bullpup，观察右臂和危险区。按 R 检查护盾，用 1 切换电击枪破盾，再用 2 切回步枪。确认 GAME COMPLETE 仅出现一次，MAIN MENU 可返回。用耳机在正面、侧面和背面核对远近声源。
6. Unreal Editor 的 Play 下拉菜单里另测 Selected Viewport、New Editor Window 和 Standalone Game。开发版 UnrealEditor-Cmd -game 不等于手动 PIE。
