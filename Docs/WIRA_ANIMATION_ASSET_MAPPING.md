# Wira 动作与骨骼映射

> 2026-12-28 · VR 使用 Wira 左右手分体 Skeletal Mesh。PC 的 SK_Visor 与原敌人动画保留。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

沿用 VisualD 的 41 套 AnimSequence 和 Montage，未增加动画包或指骨。合并运行记录有 74 个不同动作名，包含 38 条 A_Vis。下方原路径与旧抽样保留。

| 曾缺记录的动作 | 本轮判定 |
|---|---|
| A_Vis_MatRempit_Walk | 原生 A_Rempit_Idle / Walk / Jog 优先，保留备用。 |
| A_Vis_Visor_KickL | F 使用 KickR。左侧无默认按键。 |
| A_Vis_Visor_StunAim | 已触发。见 FeelPlayer 的 FIN_CLIP。 |
| A_Vis_Visor_Walk | 第一人称走 Guard 或持枪移动，保留备用。 |

Training 使用兼容的 SK_Hero Guard、Walk、Hurt、Shock。缺少嫌疑人倒地与受缚动作时，Downed、Knockdown、Arrested 和未覆盖的 Wind 仍走原 FK，日志仍有 WIRA_POSE_FALLBACK SK_Hero。部分敌人为 22 骨，无法达到 52 骨 SK_Visor 的独立指节效果。未重做逮捕动画。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

2026-12-27 · UE 5.7.4。表内给出 Unreal 长包名。对象引用为包名后接点和同名资产。日志列仅代表运行时选择过该序列。

## 骨骼与播放

- SK_Visor 从未弯曲的 SK_Hero FBX 派生，沿用 M_Hero、UV 和盔甲。新建 SK_Visor_Skeleton，52 骨。原 SK_Guard、SK_Hero、SK_Cable、SK_Rover、SK_VIP 及骑手均保留。身体 22 骨的角色没有新增逐指控制，Mat Rempit 保留原 65 骨。
- 源骨架取 pelvis、clavicle、upperarm、lowerarm、hand、thigh、calf、foot 和 ball。目标以 Hips 为根，按 bind pose 重建左右 Shoulder → Arm → ForeArm → Hand 与 UpLeg → Leg → Foot → ToeBase。由目标轴、肘平面与两段长度解姿态。没有新增 IK Rig、IK Retargeter 或 Animation Blueprint 资产。
- UWiraPoseInstance 在 game thread 选取骨架匹配的 Montage，worker 按原战斗时钟采样 AnimSequence。先检查自定义覆盖和原生移动，再查找 Vis、Lib、Fin。无兼容序列时回退至原求解，首次记录 WIRA_POSE_FALLBACK。Training 的回退为原有路径。
- 第一人称 Guard、Left、Right 源自 Crunch，锁骨限制在镜头同侧，前臂分担轴向旋转。每手 Thumb、Index、Middle、Ring、Pinky 三节。七个基础姿势见 Saved/Visual/poses.json 和 Wira_Hands.blend 时间轴。实际烘焙在 perform.py 里再叠加收拳、拇指和扳机指修正。Cuff 沿用原 22 骨旋转，新增指节保持 bind，没有重做逮捕动作。
- SM_FinBullpup 使用 Grip、Support 和 Muzzle。Stun Gun 使用 FPGun 枢轴偏移。IK 只作用于第一人称持枪，保持手腕方向。移动仍用原 guard 或持枪姿态和相机移动，Visor Walk 是备用。Hero 第三人称由 Walk 变速。没有新增独立 Run。
- Suzuki 车架以轮轴和座面为参照，座面在后方约 20 cm 处高约 80.6 cm。目标骨架坐标以 cm 表示，髋高 89.5、手腕 (±28,36,99)、足 (±21,−19,36)。烘焙双段 IK 有可达性限制。Windup、Rush、Brake 驱动骑姿。保留切换时隐藏和重新出现的做法，没有制作完整跨腿上下车动作。
- Mat Rempit 原生移动位于 /Game/Wira/Campaign/Characters/MatRempit/ 下的 A_Rempit_Idle、A_Rempit_Walk、A_Rempit_Jog，移动优先这些片段。Khaimera Idle 是 additive，Rover Rest 使用 Throw 预备帧往返采样。

## 各状态默认资产

物理命中时序独立于下表。出拳目标接触时间为归一化 0.4，踢击 0.43，设备 0.43 秒离手。该表包含备用片段。

| 角色 / 状态 | 来源 | AnimSequence | Montage | 出现于 |
|---|---|---|---|---|
| Cable / Brace | Wira 原有离线关键帧 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Cable_Brace | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Cable_Brace | 未出现 |
| Cable / Charge | /Game/ParagonRiktor/Characters/Heroes/Riktor/Animations/Ability_ShockingPunch_v3 · 0–30 帧 · 峰值 10 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Cable_Charge | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Cable_Charge | VisAvoidB, VisualDuelCTwo, VisualFullC, VisualFullD |
| Cable / Cuffed | 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Cable_Cuffed | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Cable_Cuffed | VisualFullC, VisualFullD |
| Cable / Hurt | D:/Downloads/Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Cable_Hurt | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Cable_Hurt | VisualFullC, VisualFullD |
| Cable / Impact | D:/Downloads/Hit Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Cable_Impact | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Cable_Impact | 未出现 |
| Cable / Kneel | 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Cable_Kneel | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Cable_Kneel | VisualFullC, VisualFullD |
| Cable / Left | /Game/ParagonRiktor/Characters/Heroes/Riktor/Animations/Ability_ShockingPunch_v3 · 0–30 帧 · 峰值 11 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Cable_Left | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Cable_Left | VisualFullC, VisualFullD |
| Cable / Rest | /Game/ParagonRiktor/Characters/Heroes/Riktor/Animations/Idle_Combat · 0–151 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Cable_Rest | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Cable_Rest | VisAvoidB, VisualDuelCTwo, VisualFullC, VisualFullD |
| Cable / Right | /Game/ParagonRiktor/Characters/Heroes/Riktor/Animations/Ability_Hook_Cast · 0–44 帧 · 峰值 18 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Cable_Right | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Cable_Right | VisualDuelCTwo |
| Cable / Shock | D:/Downloads/Being Electrocuted.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Cable_Shock | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Cable_Shock | VisualFullC, VisualFullD |
| Cable / Walk | /Game/ParagonRiktor/Characters/Heroes/Riktor/Animations/Jog_Fwd · 0–46 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Cable_Walk | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Cable_Walk | VisualDuelCTwo, VisualFullC, VisualFullD |
| Guard / Aim | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Aim | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Aim | 未出现 |
| Guard / Cuff | 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Cuff | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Cuff | 未出现 |
| Guard / Fall | D:/Downloads/Dying.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Fall | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Fall | 未出现 |
| Guard / Fire | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Fire | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Fire | 未出现 |
| Guard / Guard | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Idle_Combat | /Game/Wira/Campaign/Combat/Takes/A_Lib_Guard_Guard | /Game/Wira/Campaign/Combat/Takes/M_A_Lib_Guard_Guard | 未出现 |
| Guard / Hurt | D:/Downloads/Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Hurt | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Hurt | 未出现 |
| Guard / KickL | D:/Downloads/Kicking.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_KickL | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_KickL | 未出现 |
| Guard / KickR | D:/Downloads/Kicking.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_KickR | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_KickR | 未出现 |
| Guard / Left | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Ability_Combo_01 | /Game/Wira/Campaign/Combat/Takes/A_Lib_Guard_Left | /Game/Wira/Campaign/Combat/Takes/M_A_Lib_Guard_Left | 未出现 |
| Guard / Ready | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Ready | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Ready | 未出现 |
| Guard / Rifle | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Rifle | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Rifle | 未出现 |
| Guard / Right | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Ability_Combo_02 | /Game/Wira/Campaign/Combat/Takes/A_Lib_Guard_Right | /Game/Wira/Campaign/Combat/Takes/M_A_Lib_Guard_Right | 未出现 |
| Guard / Shock | D:/Downloads/Being Electrocuted.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Shock | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Shock | 未出现 |
| Guard / Stun | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Stun | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Stun | 未出现 |
| Guard / Walk | D:/Downloads/Standard Walk.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Walk | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Guard_Walk | 未出现 |
| Hero / Aim | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Aim | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Aim | VisualFullC, VisualFullD |
| Hero / Cuff | 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Cuff | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Cuff | VisPlayerHD, VisualFullC, VisualFullD |
| Hero / Fall | D:/Downloads/Dying.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Fall | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Fall | VisualFullC, VisualFullD |
| Hero / Fire | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Fire | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Fire | VisPlayerHD, VisBossHD, VisualFullC, VisualFullD |
| Hero / Guard | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Idle_Combat | /Game/Wira/Campaign/Combat/Takes/A_Lib_Hero_Guard | /Game/Wira/Campaign/Combat/Takes/M_A_Lib_Hero_Guard | VisPlayerHD, VisAvoidB |
| Hero / Hurt | D:/Downloads/Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Hurt | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Hurt | VisPlayerHD, VisBossHD, VisAvoidB, VisualDuelCMain, VisualFullC, VisualFullD |
| Hero / KickL | D:/Downloads/Kicking.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_KickL | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_KickL | 未出现 |
| Hero / KickR | D:/Downloads/Kicking.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_KickR | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_KickR | VisPlayerHD |
| Hero / Left | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Ability_Combo_01 | /Game/Wira/Campaign/Combat/Takes/A_Lib_Hero_Left | /Game/Wira/Campaign/Combat/Takes/M_A_Lib_Hero_Left | VisPlayerHD |
| Hero / Ready | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Ready | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Ready | VisPlayerHD, VisBossHD, VisAvoidB, VisualFullC, VisualFullD |
| Hero / Rifle | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Rifle | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Rifle | VisBossHD, VisualFullC, VisualFullD |
| Hero / Right | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Ability_Combo_02 | /Game/Wira/Campaign/Combat/Takes/A_Lib_Hero_Right | /Game/Wira/Campaign/Combat/Takes/M_A_Lib_Hero_Right | VisPlayerHD |
| Hero / Shock | D:/Downloads/Being Electrocuted.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Shock | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Shock | VisAvoidB, VisualDuelCTwo, VisualFullC |
| Hero / Stun | D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Stun | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Stun | VisPlayerHD, VisBossHD, VisAvoidB, VisualDuelCMain, VisualDuelCTwo, VisualFullC, VisualFullD |
| Hero / Walk | D:/Downloads/Standard Walk.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Hero_Walk | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Hero_Walk | VisPlayerHD, VisAvoidB, VisualDuelCMain, VisualDuelCTwo, VisualFullC, VisualFullD |
| MatRempit / Brace | Wira 原有离线关键帧 | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Brace | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_MatRempit_Brace | VisualDuelCMain, VisualFullC, VisualFullD |
| MatRempit / Brake | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Brake · 项目骑姿 + Suzuki 约束 | /Game/Wira/Campaign/Combat/Takes/A_Vis_MatRempit_Brake | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_MatRempit_Brake | VisualDuelCMain, VisualFullC, VisualFullD |
| MatRempit / Cuffed | 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Cuffed | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_MatRempit_Cuffed | VisualFullC, VisualFullD |
| MatRempit / Hurt | D:/Downloads/Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Hurt | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_MatRempit_Hurt | VisualFullC, VisualFullD |
| MatRempit / Impact | D:/Downloads/Hit Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Impact | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_MatRempit_Impact | 未出现 |
| MatRempit / Kneel | 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Kneel | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_MatRempit_Kneel | VisualFullC, VisualFullD |
| MatRempit / Left | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Ability_DashingCross · 0–33 帧 · 峰值 14 | /Game/Wira/Campaign/Combat/Takes/A_Vis_MatRempit_Left | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_MatRempit_Left | VisualDuelCMain, VisualFullC, VisualFullD |
| MatRempit / Rest | Wira 原有离线关键帧 | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Rest | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_MatRempit_Rest | VisualDuelCMain, VisualFullC, VisualFullD |
| MatRempit / Ride | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Ride · 项目骑姿 + Suzuki 约束 | /Game/Wira/Campaign/Combat/Takes/A_Vis_MatRempit_Ride | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_MatRempit_Ride | VisualDuelCMain, VisualFullC, VisualFullD |
| MatRempit / Right | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Ability_Combo_04 · 0–23 帧 · 峰值 7 | /Game/Wira/Campaign/Combat/Takes/A_Vis_MatRempit_Right | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_MatRempit_Right | VisualDuelCMain, VisualFullC, VisualFullD |
| MatRempit / Rush | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Rush · 项目骑姿 + Suzuki 约束 | /Game/Wira/Campaign/Combat/Takes/A_Vis_MatRempit_Rush | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_MatRempit_Rush | VisualDuelCMain, VisualFullC, VisualFullD |
| MatRempit / Shock | D:/Downloads/Being Electrocuted.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_MatRempit_Shock | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_MatRempit_Shock | VisualFullC, VisualFullD |
| MatRempit / Walk | /Game/ParagonFengMao/Characters/Heroes/FengMao/Animations/Jog_Fwd · 0–26 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_MatRempit_Walk | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_MatRempit_Walk | 未出现 |
| Rover / Brace | Wira 原有离线关键帧 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Rover_Brace | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Rover_Brace | 未出现 |
| Rover / Cuffed | 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Rover_Cuffed | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Rover_Cuffed | VisPlayerHD, VisualFullC, VisualFullD |
| Rover / Hide | Wira 原有离线关键帧 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Rover_Hide | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Rover_Hide | VisualFullC, VisualFullD |
| Rover / Hurt | D:/Downloads/Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Rover_Hurt | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Rover_Hurt | VisualFullC, VisualFullD |
| Rover / Impact | D:/Downloads/Hit Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Rover_Impact | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Rover_Impact | VisPlayerHD |
| Rover / Kneel | 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Fin_Rover_Kneel | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Rover_Kneel | VisPlayerHD, VisualFullC, VisualFullD |
| Rover / Left | /Game/ParagonShinbi/Characters/Heroes/Shinbi/Animations/Ability_AttackWolves_Cast_L · 0–26 帧 · 峰值 6 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Rover_Left | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Rover_Left | VisPlayerHD, VisAvoidB, VisualFullC, VisualFullD |
| Rover / Rest | /Game/ParagonKhaimera/Characters/Heroes/Khaimera/Animations/E_Ability_Throw · 0–4 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Rover_Rest | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Rover_Rest | VisPlayerHD, VisAvoidB, VisualFullC, VisualFullD |
| Rover / Retreat | /Game/ParagonShinbi/Characters/Heroes/Shinbi/Animations/Jog_Bwd · 0–19 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Rover_Retreat | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Rover_Retreat | VisPlayerHD, VisualFullC, VisualFullD |
| Rover / Right | /Game/ParagonKhaimera/Characters/Heroes/Khaimera/Animations/E_Ability_Throw · 0–26 帧 · 峰值 12 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Rover_Right | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Rover_Right | VisAvoidB, VisualFullC, VisualFullD |
| Rover / Shock | D:/Downloads/Being Electrocuted.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_Rover_Shock | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_Rover_Shock | VisPlayerHD, VisualFullC, VisualFullD |
| Rover / Throw | /Game/ParagonKhaimera/Characters/Heroes/Khaimera/Animations/E_Ability_Throw · 0–32 帧 · 峰值 12 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Rover_Throw | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Rover_Throw | VisPlayerHD, VisAvoidB, VisualFullC, VisualFullD |
| Rover / Walk | /Game/ParagonKhaimera/Characters/Heroes/Khaimera/Animations/Jog_Fwd · 0–60 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Rover_Walk | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Rover_Walk | VisPlayerHD, VisualFullC, VisualFullD |
| VIP / Brace | /Game/ParagonSteel/Characters/Heroes/Steel/Animations/Steel_Ability_ShieldBlock_Deploy · 0–6 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_VIP_Brace | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_VIP_Brace | VisBossHD, VisualFullC, VisualFullD |
| VIP / Charge | /Game/ParagonRiktor/Characters/Heroes/Riktor/Animations/Ability_Hook_Cast · 0–46 帧 · 峰值 14 | /Game/Wira/Campaign/Combat/Takes/A_Vis_VIP_Charge | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_VIP_Charge | VisBossHD |
| VIP / Fall | D:/Downloads/Dying.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_VIP_Fall | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_VIP_Fall | VisBossHD, VisualFullC, VisualFullD |
| VIP / Hurt | D:/Downloads/Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_VIP_Hurt | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_VIP_Hurt | VisualFullC, VisualFullD |
| VIP / Impact | D:/Downloads/Hit Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_VIP_Impact | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_VIP_Impact | 未出现 |
| VIP / Left | /Game/ParagonSteel/Characters/Heroes/Steel/Animations/Steel_Attack_GuardBreak_A · 0–30 帧 · 峰值 5 | /Game/Wira/Campaign/Combat/Takes/A_Vis_VIP_Left | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_VIP_Left | VisBossHD, VisualFullC, VisualFullD |
| VIP / Palm | /Game/ParagonSteel/Characters/Heroes/Steel/Animations/Steel_Attack_Melee_A · 0–25 帧 · 峰值 5 | /Game/Wira/Campaign/Combat/Takes/A_Vis_VIP_Palm | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_VIP_Palm | VisBossHD, VisualFullC, VisualFullD |
| VIP / Rest | /Game/ParagonSteel/Characters/Heroes/Steel/Animations/Steel_Idle_Combat · 0–149 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_VIP_Rest | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_VIP_Rest | VisBossHD, VisualFullC, VisualFullD |
| VIP / Right | /Game/ParagonSteel/Characters/Heroes/Steel/Animations/Steel_Attack_Melee_C · 0–26 帧 · 峰值 8 | /Game/Wira/Campaign/Combat/Takes/A_Vis_VIP_Right | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_VIP_Right | VisBossHD, VisualFullC, VisualFullD |
| VIP / Shock | D:/Downloads/Being Electrocuted.fbx | /Game/Wira/Campaign/Combat/Takes/A_Fin_VIP_Shock | /Game/Wira/Campaign/Combat/Takes/M_A_Fin_VIP_Shock | VisBossHD, VisualFullC, VisualFullD |
| VIP / Walk | /Game/ParagonSteel/Characters/Heroes/Steel/Animations/Steel_Jog_Fwd · 0–24 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_VIP_Walk | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_VIP_Walk | VisualFullC, VisualFullD |
| Visor / Aim | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Aim · D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Aim | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Aim | VisualFullC, VisualFullD |
| Visor / Cuff | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Cuff · 原有 Wira 逮捕动作 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Cuff | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Cuff | VisPlayerHD, VisualFullC, VisualFullD |
| Visor / Fall | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Fall · D:/Downloads/Dying.fbx | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Fall | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Fall | VisualFullC, VisualFullD |
| Visor / Fire | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Fire · D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Fire | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Fire | VisBossHD, VisualFullC, VisualFullD |
| Visor / Guard | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Idle_Combat · 0–275 帧 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Guard | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Guard | VisPlayerHD, VisAvoidB |
| Visor / Hurt | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Hurt · D:/Downloads/Reaction.fbx | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Hurt | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Hurt | VisPlayerHD, VisBossHD, VisAvoidB, VisualDuelCMain, VisualFullC, VisualFullD |
| Visor / KickL | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_KickL · D:/Downloads/Kicking.fbx | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_KickL | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_KickL | 未出现 |
| Visor / KickR | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_KickR · D:/Downloads/Kicking.fbx | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_KickR | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_KickR | VisPlayerHD |
| Visor / Left | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Ability_Combo_01 · 0–21 帧 · 峰值 7 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Left | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Left | VisPlayerHD |
| Visor / Ready | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Ready · D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Ready | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Ready | VisPlayerHD, VisBossHD, VisAvoidB, VisualFullC, VisualFullD |
| Visor / Rifle | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Rifle · D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Rifle | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Rifle | VisBossHD, VisualFullC, VisualFullD |
| Visor / Right | /Game/ParagonCrunch/Characters/Heroes/Crunch/Animations/Ability_Combo_02 · 0–20 帧 · 峰值 6 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Right | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Right | VisPlayerHD |
| Visor / Shock | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Shock · D:/Downloads/Being Electrocuted.fbx | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Shock | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Shock | VisAvoidB, VisualDuelCTwo, VisualFullC |
| Visor / Stun | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Stun · D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Stun | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Stun | VisPlayerHD, VisBossHD, VisAvoidB, VisualDuelCMain, VisualDuelCTwo, VisualFullC, VisualFullD |
| Visor / StunAim | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Aim · D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_StunAim | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_StunAim | 未出现 |
| Visor / StunFire | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Fire · D:/Downloads/Idle Aiming.fbx + 项目枪械手位 | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_StunFire | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_StunFire | VisPlayerHD, VisBossHD, VisualFullC, VisualFullD |
| Visor / Walk | /Game/Wira/Campaign/Combat/Takes/A_Fin_Guard_Walk · D:/Downloads/Standard Walk.fbx | /Game/Wira/Campaign/Combat/Takes/A_Vis_Visor_Walk | /Game/Wira/Campaign/Combat/Takes/M_A_Vis_Visor_Walk | 未出现 |

Saved/Visual/mapping.json 包含源片段区间、帧数、最大相邻帧角差和 40% 时刻的腕部位置。单点不能证明全程无穿插。
