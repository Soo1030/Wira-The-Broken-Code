# Wira 战斗音频与验证

> 2026-12-28 · 本轮路线使用 -nosound，未重新验证听感、空间定位或头显音频输出。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

2026-12-27 · PC · UE 5.7.4

## 素材与路由

Unreal Asset Registry 在 /Game 识别到 60 个 SoundWave、4 个 SoundClass。未发现该项目路径下的 SoundCue、MetaSoundSource 或独立 SoundAttenuation。资产清单与属性见 Saved/Feel/audio.json。没有迁入额外声音或音乐。原 BGM 和环境音切换保留。仅在开发测试同时传入 -WiraRouteTest -WiraReviewAudio 时停止启动场景音乐，便于核对效果。

沿用 WiraMedia 与 WiraFX。Mono 危险提示使用 UE 内置空间化。近场半径 200 cm，向外衰减距离 1,400 cm。摩托车引擎和蓄力跟随角色，装置落点与脉冲固定在实际 EndPoint。播放点使用一次性 AudioComponent，转入刹车、打断或离开蓄力时淡出。弱引用缓存避免反复加载，切图时不持有旧 World。左右拳接触层使用不同的 Mono 片段，命中前的挥动独立触发。武器原音源中 fire 和 zap 是 Stereo，未当作双耳定位实测。

| 实际事件 | 资源键 | 触发与限制 |
|---|---|---|
| 左右挥拳、腿部起动 | sfx_combat_swing_miss_01 / 02 | 输入通过冷却门才播放，踢击音高更低 |
| 接触 | sfx_combat_punch_02 / 03、sfx_combat_kick_02 | Sweep 成功后才播放，尊重配置的 MeleeSound |
| 玩家受伤 | sfx_wira_hit_reaction、S_Punch | 实际扣血后才触发。后者用于物理攻击，电击和装置释放不再重复叠 S_Surge |
| 嫌疑人及 Boss | vo_rempit、vo_beggar、vo_scavenger、vo_boss 的 _spawn / _hit | Cable 使用项目已有 beggar 组。连续命中时默认语音仅在一轮开始触发，收尾交给倒地声 |
| 电击枪 | sfx_stungun_equip、sfx_stungun_fire、sfx_stungun_zap | 开火和接触分离。空枪不播目标电击 |
| Bullpup | S_Blast、S_Punch | 枪机声和弹着点分开。护盾拦截交给护盾层 |
| Mat Rempit | S_Surge、S_Rev、S_Skid、S_Punch | 移相、挂载、冲刺加速、刹车、命中。Rev 非循环 |
| Cable Thief | S_Arc、S_Surge、低音 S_Arc | 蓄能音高和强度随原倒计时变化。普通放电更短，过载只在第三层触发 |
| Scavenger | S_Surge、sfx_combat_swing_miss_02、S_Punch、S_Arc | 预备、脱手、落地、激活和干扰，落地与脉冲各一次 |
| Boss VIP | S_Arc、S_Blast、S_Surge、S_Punch | 掌击、护盾闭合、拦截、破盾、故障与倒地。机械层通过原有短音效变调获得 |
| 倒地及逮捕 | sfx_enemy_knockdown、sfx_handcuff_click | 沿用既有倒地与成功逮捕事件 |

## 资源路径

两个库均使用 Unreal 的 Package.Object 路径。下表中的路径可在 Content Browser 搜索。扫描结果不等于已播放。每次测试实际调用见 Saved/Feel/review.json 内的 sounds。2D 音效不记入该计数。

| SoundWave | 声道 | 秒 | 循环 |
|---|---:|---:|---|
| /Game/Wira/Campaign/Audio/sfx_combat_kick_01.sfx_combat_kick_01 | 2 | 0.800 | False |
| /Game/Wira/Campaign/Audio/sfx_combat_kick_02.sfx_combat_kick_02 | 1 | 0.653 | False |
| /Game/Wira/Campaign/Audio/sfx_combat_punch_01.sfx_combat_punch_01 | 2 | 0.203 | False |
| /Game/Wira/Campaign/Audio/sfx_combat_punch_02.sfx_combat_punch_02 | 1 | 0.182 | False |
| /Game/Wira/Campaign/Audio/sfx_combat_punch_03.sfx_combat_punch_03 | 1 | 0.211 | False |
| /Game/Wira/Campaign/Audio/sfx_combat_swing_miss_01.sfx_combat_swing_miss_01 | 1 | 0.346 | False |
| /Game/Wira/Campaign/Audio/sfx_combat_swing_miss_02.sfx_combat_swing_miss_02 | 1 | 0.316 | False |
| /Game/Wira/Campaign/Audio/sfx_enemy_knockdown.sfx_enemy_knockdown | 1 | 0.650 | False |
| /Game/Wira/Campaign/Audio/sfx_handcuff_click.sfx_handcuff_click | 2 | 1.520 | False |
| /Game/Wira/Campaign/Audio/sfx_stungun_equip.sfx_stungun_equip | 1 | 1.100 | False |
| /Game/Wira/Campaign/Audio/sfx_stungun_fire.sfx_stungun_fire | 2 | 1.000 | False |
| /Game/Wira/Campaign/Audio/sfx_stungun_hum.sfx_stungun_hum | 1 | 4.000 | True |
| /Game/Wira/Campaign/Audio/sfx_stungun_zap.sfx_stungun_zap | 2 | 1.000 | False |
| /Game/Wira/Campaign/Audio/sfx_wira_hit_reaction.sfx_wira_hit_reaction | 1 | 0.985 | False |
| /Game/Wira/Campaign/Audio/vo_beggar_arrested.vo_beggar_arrested | 1 | 2.553 | False |
| /Game/Wira/Campaign/Audio/vo_beggar_hit.vo_beggar_hit | 1 | 0.853 | False |
| /Game/Wira/Campaign/Audio/vo_beggar_spawn.vo_beggar_spawn | 1 | 2.096 | False |
| /Game/Wira/Campaign/Audio/vo_boss_arrested.vo_boss_arrested | 1 | 1.787 | False |
| /Game/Wira/Campaign/Audio/vo_boss_hit.vo_boss_hit | 1 | 1.326 | False |
| /Game/Wira/Campaign/Audio/vo_boss_spawn.vo_boss_spawn | 1 | 1.280 | False |
| /Game/Wira/Campaign/Audio/vo_rempit_arrested.vo_rempit_arrested | 1 | 1.782 | False |
| /Game/Wira/Campaign/Audio/vo_rempit_hit.vo_rempit_hit | 1 | 1.093 | False |
| /Game/Wira/Campaign/Audio/vo_rempit_spawn.vo_rempit_spawn | 1 | 2.455 | False |
| /Game/Wira/Campaign/Audio/vo_scavenger_arrested.vo_scavenger_arrested | 1 | 2.280 | False |
| /Game/Wira/Campaign/Audio/vo_scavenger_hit.vo_scavenger_hit | 1 | 0.840 | False |
| /Game/Wira/Campaign/Audio/vo_scavenger_spawn.vo_scavenger_spawn | 1 | 0.746 | False |
| /Game/Wira/Campaign/Combat/S_Arc.S_Arc | 1 | 1.800 | False |
| /Game/Wira/Campaign/Combat/S_Blast.S_Blast | 1 | 0.290 | False |
| /Game/Wira/Campaign/Combat/S_Punch.S_Punch | 1 | 0.210 | False |
| /Game/Wira/Campaign/Combat/S_Rev.S_Rev | 1 | 1.500 | False |
| /Game/Wira/Campaign/Combat/S_Skid.S_Skid | 1 | 0.580 | False |
| /Game/Wira/Campaign/Combat/S_Surge.S_Surge | 1 | 0.540 | False |

## 监听与限制

见 [战斗验收](WIRA_GAME_FEEL_QA.md)。首轮 FeelPlay 录到全零信号，已排除。后续运行使用进程内 UnfocusedVolumeMultiplier=1.0，未修改 DefaultEngine.ini。回听以 Unreal Master Submix 数字录音为准，未进行耳机、扬声器、遮挡、逐距离衰减曲线或头显定位测试。

## 本次录音与重复触发复查

| 片段 | 原始帧 | 录音秒 / 墙钟秒 | 峰值 | RMS 左 / 右 | 超幅样本 |
|---|---:|---:|---:|---:|---:|
| FeelPlayer | 124 | 12.267 / 14.727 | 0.494 | 0.0297 / 0.0299 | 0 |
| FeelVIP | 122 | 12.437 / 15.702 | 0.448 | 0.0352 / 0.0402 | 0 |
| FeelShotMain | 157 | 15.979 / 16.116 | 0.286 | 0.0372 / 0.0293 | 0 |
| FeelShotTwo | 281 | 23.125 / 23.208 | 0.212 | 0.0257 / 0.0257 | 0 |

Saved/Feel/Clips 保存同名 MP4、WAV 和 JSON。使用开发版 Review 参数、Unreal Master Submix 双声道 48 kHz、Blender VSE 编码。没有另外配音。前两段来自当次开发中的 UnrealEditor-Cmd CombatLab，先于最终局部曝光补偿，按录音长度调整画面时标。后两段来自最终包 Main 与 Lvl2，896 × 504，ShadowQuality 0，使用同次设备时钟。抓帧会阻塞渲染，24 FPS 文件容器不代表游戏帧率。存在同步误差，尤其前两段。

回听原始录音片段能听到近身打击、枪声和机械声。Main 听到角色语音、引擎加速和冲击制动声。Lvl2 末次放电前有升调，随后为较重的放电声。未发现采样超幅。回听为数字混音节选，不能代替现场耳机定位测试。未确认全关卡的遮挡和衰减曲线。没有用静音启动或只加载资源作为声音通过依据。

初版自动检查把同毫秒所有 S_Surge 都当作重复。FeelGlowB 第 851 帧同时有阶段提示（0.60 / 1.00）和独立机械故障层（0.17 / 1.52）。WiraEnemyCharacter.cpp 的 AdvanceBossPhases 与 WiraSignatures.cpp 的 LastFault 分别控制，后一层有 2.8 s 限频。现按连续 UE 帧分组，只有两种参数严格配对且伴随 VIP_Brace 和 ShieldSparks 才允许同帧复用。仍会拦截旧 FeelVIP 第 519 帧的两次相同阶段声。日志覆盖播放请求，无法排除所有主观听感的叠音。
