# Wira 战斗特效映射

> 2026-12-28 · 保留原世界预警和特效，移动端透明材质和双眼可见性仍待检查。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

没有新迁移的特效。原 VisualD 的九种粒子中本轮观察到八种，未启用旧 P_Crunch_Primary_Impact。创建事件不能代替逐帧画面检查。旧表中的“本次新增”对应历史 VisualD。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

2026-12-27 · staging 为 E:/Unreal Game Project/WiraAnimationLibrary。经 AssetTools 迁移 5 个 Cascade ParticleSystem，依赖闭包 72 个包，复用旧包 32 个，新包 40 个。完整新增路径与类型见 Saved/Visual/migrated.json。未迁移角色、地图或音乐。

## 粒子筛选与使用

日志列仅代表观察到 WIRA_FX 创建事件，不能证明每个子发射器都显示。原预览采用临时 Simulate 世界，部分粒子在捕获时刻不可见。

| 粒子包 | 操作 | 实际用途 | 出现于 |
|---|---|---|---|
| /Game/ParagonCrunch/FX/Particles/Abilities/Primary/FX/P_Crunch_Primary_Impact | 历史资源 | 旧橙色火花退出拳击路径 | 未观察到 |
| /Game/ParagonRiktor/FX/Particles/Abilities/ShockingPunch/FX/P_Chains_ShockPunch_Impact_Burst | 历史资源 | Cable 放电冲击 | VisAvoidB, VisualDuelCTwo, VisualFullC, VisualFullD |
| /Game/ParagonSteel/FX/Particles/Steel/Abilities/Bash/FX/P_ShieldBashImpact | 历史资源 | VIP 掌击与范围释放 | VisBossHD, VisualFullC, VisualFullD |
| /Game/ParagonKwang/FX/Particles/Abilities/LightStrike/FX/P_LightStrikeImpact | 历史资源 | VIP 破盾、过载和终结 | VisBossHD, VisualFullC, VisualFullD |
| /Game/ParagonRiktor/FX/Particles/Abilities/ShockingPunch/FX/P_Chains_ShockPunch_Activation | 本次新增 | Cable 蓄电 | VisAvoidB, VisualDuelCTwo, VisualFullC, VisualFullD |
| /Game/ParagonKwang/FX/Particles/Abilities/Sword/FX/P_Kwang_Sword_Bolts | 本次新增 | Stun Gun 命中 | VisPlayerHD, VisBossHD, VisualFullC, VisualFullD |
| /Game/ParagonFengMao/FX/Particles/Abilities/Ultimate/FX/P_FengMao_Ultimate_JumpDust | 本次新增 | 摩托起步和制动尘雾 | VisualDuelCMain, VisualFullC, VisualFullD |
| /Game/ParagonFengMao/FX/Particles/Abilities/Dash/FX/P_FengMao_Dash_Trail_Mesh | 预览候选 | 宽幅拖尾遮挡，未迁移 | 未观察到 |
| /Game/ParagonShinbi/FX/Particles/Abilities/Primary/FX/P_Mudang_Primary_Impact | 本次新增 | Scavenger 装置干扰 | VisPlayerHD, VisAvoidB, VisualFullC, VisualFullD |
| /Game/ParagonShinbi/FX/Particles/Abilities/AttackWolves/FX/P_Mudang_AttackWolves_Impact | 预览候选 | 未采用 | 未观察到 |
| /Game/ParagonSteel/FX/Particles/Steel/P_Steel_EmoteFX_ShieldSparks | 本次新增 | VIP 护盾、蓄力与故障火花 | VisBossHD, VisualFullC, VisualFullD |
| /Game/ParagonRiktor/FX/Particles/Abilities/Primary/FX/P_Chains_Melee_Impact | 预览候选 | 暖色圆环，未采用 | 未观察到 |

## 本地材质与反馈

第一版 VisualA 在 Main 和 Lvl2 夜景曝光下，预警偏暗。VisualB 仅在 Perimeter、Lane 与 Pylon 内以 EyeAdaptation 做有上限的补偿，调整垂直箭头的 UV 方向。原关卡曝光、危险区域、数值和预警时间未改。两组版本分别打包并保留。

/Game/Wira/Campaign/Combat/ 下新建 7 个 additive unlit 材质。M_Vis_Perimeter 分段环、刻度和收缩脉冲。M_Vis_Lane 方向箭头和边带。M_Vis_Pylon 周边立体短标记。M_Vis_Bloom 蓄力和枪口。M_Vis_Ion 电弧与弹道。M_Vis_Stream 尾迹与蓝白短火花。M_Vis_Barrier 轮廓护盾。材质生成脚本为 Tools/Visual/materials.py。

1. 保留 S_Arc、S_Surge、S_Rev、S_Skid 等音效触发以及原 HUD。声音实际听感未验收。
2. 风险区随 Windup 增强。装置半径 185 cm、电场 188 cm、VIP 范围爆发 260 cm，Palm 长 255 cm、半宽 85 cm。冲刺按玩家胶囊半径加 32 cm 显示直线范围，前轮延伸 78 cm。平面投影不能表示全部扫掠端部、遮挡与地形高差。
3. 发射按原窗口触发。Scavenger 持盘阶段不提前报告 HasDevice。释放后沿原轨迹飞行，保留通路检查。瞬发粒子自动销毁并有硬时限，武器接触 0.38 秒、其他 0.85 秒。一次近战或步枪命中 3–6 个短火花，生命周期不超过 0.094 秒。-WiraLowFX 缩减装饰，保留预警。

移除攻击显示中 M_Field 实色覆盖、橙色警戒值、实体 WarningStrip 和 VoltageRim、立体电弧与枪口球。保留组件名、旧包、可配置 WarningSurface 和物理装置主体。没有使用强制镜头旋转。未将 Cascade 转成 Niagara。
