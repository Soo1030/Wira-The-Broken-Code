# Wira 问题清单

## 2026-12-28 · 共享 PC 与 OpenXR

已处理菜单命中缺少 bBlockingHit、VR 扫描标签不完整、手铐后 UI 采样过早、首版模拟工业区倒地后接近超时以及腕部读数缺少底色。XRBuildO 中 GetAttachChildren 返回 TObjectPtr 导致 C3535，已用 USceneComponent* 修正，XRBuildP 成功。

训练中距离目标约 83 cm 时曾出现枪口射线打到地面的情况，建议用摇杆退开后重新瞄准。仍需在真实设备检查手腕朝向、射线可视性、房间边缘和追踪中断。Cook 有 Main 中的 FText 警告。Windows 日志存在 RecastNavMesh 初始化、glTF 材质 Nanite 兼容及切图长帧警告。未为处置这些警告更改共享地图及材质。Main 中 Aid.Receipt、Aid.Fault 共三个位置有保守的净空提示，手动改位置前请现场复核。

Android 平台组件、SDK、NDK、JDK 及 ADB 不齐。没有连接头显或可用的 Windows OpenXR Runtime。详见 [部署与设备限制](WIRA_VR_PERFORMANCE_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

修复长帧采样、空旷踢击位移、Scanner 标签与逮捕后提示残留，以及一次伤害跨两阶段时的重复进阶音。两个历史存档在内存中读取成功。仍有 Nanite 透明材质、地图初始化时的 RecastNavMesh 警告、训练专用动作缺失、敌人手指和部分远灯亮度待查。 第二版出现过一次声卡重连超时，原设置重跑通过。

优先在 Windows 包手测远处灯光淡出、近战手指与车把、耳机方位和远近衰减。随后用 Unreal Insights 分离 Main 的 PSO、阴影和截图读回开销。PC 尚未稳定 60 FPS，未做头显实测。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

高开销实时录帧下踢击曾测到 0 cm。固定时间步及正常速率均为 80 cm。保留极低帧率回归项。上铐截图同时显示 1/1 和 E 逮捕提示，持续时间待测。VisualFullD 的 CaseSuspect300000.png 中 HOSTILE 与 3.7 m 距离读数局部重叠。敌方手型、握把、车把与脚踏接触仍需人工检查。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

首次 CombatLab 的 Scavenger 测试出现距离和时序竞争。首次 Boss 普通拳没有命中，接触截图呈参考姿势。修正后两套回归通过。仍需真人确认近景手型、枪托、音效与设备表现。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

连续同步写 PNG 的 FinalLabA 出现投掷伤害与后撤两项失败。正常截图频率的 FinalLabB 通过。性能敏感性仍待复核。Main 有 73 条 FText Cook 警告。第一人称手指、左手支持位置、Wira 失败时的倒地播放和远端摄影视角持枪仍不完整。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

F5 同时触发 ShaderComplexity，已在项目配置中移除冲突并实测重试画面。仍需处理 Lvl2 长帧、Main 的 73 条 Cook 文本警告和 Nanite 材质兼容性。未覆盖同名素材。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

修复踢后误触电击抗性、冲刺车头停车过近、Boss HUD 显示逮捕及 Collection Stage 4 无法领取步枪。局部蒙皮、贴墙攻击、路障、音量、真实 VR 设备和未交付地图仍须复核。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

原始 WiraVR 二进制地图与 Widget Blueprint 的 custom version 高于当前 UE 5.7.4，直接迁移失败。已用原图、当前兼容 UI 资产和受支持的 Editor 工具创建新菜单。修复旧 CONTROLS 无实际页面、VR 首次按钮框线丢失、VR START 地图切换不保留 Pawn 模式的风险。原 Main 光照与性能风险仍待处理。真实 VR 设备尚未验收。

## 2026-12-21 · 全息谜题与第一人称交互

已修复按键命中区与新屏幕不对应的风险、未读记录提前显示数字、Firewall 连线遮住 ON/OFF、压力限位仍提示可调以及同帧重复操作。隔离测试入口改为步行接近。详见 WIRA_HOLO_QA.md。Main 仍有静态光照警告。720p 单题对照的 P95 从 14.207 升至 46.567 ms，1080p 包中 Lvl2 三房的 P95 为 42.525–49.994 ms。尚需定位长帧。Cook 摘要的 73 条 LogText 警告、运行中的 Nanite 材质回退及 RecastNavMesh 警告均已记录。

## 2026-12-17 · 现场调查、维修入口与物理恢复

已修正未调查可进入、核实与修复混在一起、城市设备重复提示 E、Air 管道挡住表圈，以及教学练习无 Reward 导致的自动化空指针。入口未展开时禁止直入，在平台上核实须先离开。遗留的 Nanite 透明材质、换图 CrowdManager 警告、枪模在电缆全景中的部分遮挡及手测范围见 WIRA_INFRA_QA.md。

## 2026-12-17 · 控制室与现场设备

独立测试使用 g++ -std=c++17，10 个程序通过。前版 Windows 包在切入 Main 时发现序列化错误。首轮新 Editor 的运行测试暴露了屏幕曝光和 Air Monitor 与导航拐点冲突。这些运行及处理经过见 WIRA_CHAMBER_QA.md。重建匹配的 Editor 和 Cook 后跨图通过，设备移到 (-1435,1495,90)，原路线已走通。修复墙面暗屏、减少档位残影并去掉调查时重复启用提示。旧的 Chamber720 与 Chamber720B 只用于排错，当前为 Chamber720C 和 Chamber1080。现有 Main/Lvl2 的透明装饰和 Interchange 默认材质仍有 Nanite 警告，部分对象可能退回默认材质。未批量重存队友资源。无第三关实图，后三种谜题仅做规则级验证。未进行真人盲测、真实鼠标捕获、多分辨率全屏、VR、主观听感、全部视角与长时间压力测试。

## 2026-12-17 交付复核　Cyber Detective Mode 2.0

已修复暂停清空扫描进度、调查时重复 R 提示、解除视野后保留退出提示、截图早于 UMG 识别和导出脚本的 NavigationSystemV1 CDO Ensure。首次失败见 Detective720.log 和 DetectiveObserve.log，复测见 Detective720B.log、Detective1080.log、DetectiveObserveB.log。

仍有 73 条 Cook LogText 警告，以及运行中的旧环境 Nanite 半透明材质、glTF 默认材质与 RecastNavMesh 初始化警告。窗口、涂鸦、瓶子和贴花可能回退，应在目标显示器复查。先完成 Crane 时，入口处 33% 的光照变化较小，宜追加远端观察。保留原有结算归档，未新增局内 checkpoint。没有对共享素材或地图批量重存。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

已修复主菜单鼠标捕获状态跨图遗留、Tutorial 远端路面无简单碰撞、原边界截断有效道路和意外跌落直接失败。静态地面采样、PIE 和两条自动路线见新记录。仍需真人核对真实鼠标、窗口焦点和非常规移动角度。Cook 的 LogText 警告、运行期 Nanite 材质告警不在本轮改动范围。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

## 2026-12-15　调查、环境和 Mat Rempit

已修复训练自动化误判、Crane 交战时误触入房、工业应急灯过暗和角色材质槽未保存。仍有 Main Cook 的 73 个 LogText 警告、部分导入材质与 Nanite 不兼容警告、切图期间 CrowdManager 短暂找不到 Recast 的警告。三图 PIE 活跃时均读到 Recast，不能据此排除所有路线问题。需要实机听测、暗部辨识和动作品质复查。

范围、实测数据和复查步骤见 [WIRA_CITY_QA.md](WIRA_CITY_QA.md)。以下是较早版本记录。

---

## 2026-12-15　单人任务与 Deployment Terminal

已解决旧 Cook 下 BP_WiraExitScreen 布局不一致引发的加载崩溃、控制台斜面下沿瞄准无交互、满目标自动结算及移交前自动转场。复现日志 DProbe1、DProbe2，修复后 Deploy1080 从 START 到返回菜单通过。

旧 Editor 仍打开时不会加载这版游戏逻辑。保留关卡级存档，无房间 checkpoint。第三关未交付。留意旧 Nanite 透明材质警告、工业区暗部、低帧率 Timing、提示距离与实际绕行的差别。

详见 [WIRA_DEPLOYMENT.md](WIRA_DEPLOYMENT.md)。以下保留旧版本记录，冲突时以本节为准。

---

## 当前问题　2026-12-15

- 已修复 Tutorial 模板地板依赖、开局货车遮挡、道路与木板支撑、所测建筑穿透、Main 收集单件即可通关、结算提前打断步行、Lvl2 缺三个实际解谜入口和分离奖励。
- 已解决 Editor 占用和地图未保存问题。新 Editor DLL 已编译，TutorialMap 重载确认移除了 Floor_0 且原 PlayerStart_0 位置正确。无需再次执行一次性地图迁移脚本。
- P2 重新 Cook 返回 0 个错误、73 条 LogText 警告。部分 Main 面板文字用 FString 初始化 FText，可能影响本地化。避免为消除警告批量改写队友资产。
- P1 仍需真人验证贴墙、车顶边沿、反向行走、先拿奖励再逮捕、失败重试和低帧率时的 Timing。第三关暂缺地图。
- P2 既有 Nanite 透明材质警告仍在，例如 SpotLight 和 Boiler_Decals。未改队友材质。

以下为历史记录。

---

## 当前问题　2026-12-14 晚

- P0 已处理　旧包 PC_20261214_1812 在 Main 触发 PSOPrecacheMaterial.cpp:574。停用 Windows PSO 预缓存后重新 Stage，PackagedFixed.log 的路线通过。首次显示材质仍可能有短暂停顿。留意 Cook 的 73 条 FText 警告和早期 UCrowdManager 警告。

- 本次已处理旧出生点离开地板、教学空白、传送门无任务、Main 缺少嫌疑人、Lvl2 模板 GameMode 无 Wira 任务、HUD 刷新和音频父类不全。运行时生效，静态地图保持原样。
- P1　需要真人步行确认道路和手工补齐的碰撞边界、AI 压力和视线、近距离逮捕、鼠标按钮和跨地图输入。16 次有效导航路径不能排除每个场景边缘问题。
- P1　其余六种谜题是可运行测试面板。没有新增正式房间。第三关和 Boss 由队友处理，禁止提前跳转。
- P2　第一人称手部为临时表现，部分专用动画未接，字体为默认字体，传送门音效复用素材。场景 Nanite 与透明材质不兼容的警告仍在。
- 历史导入的无声模式 Decoder Factory Ensure 没有在 AudioMixer 全流程复现。复查 54 个 SoundWave 对应音量分组和时长均通过。

---

## 历史审计快照（早于教学和两关改动，以下旧任务及操作已失效）

## 2026-12-14 当前阻塞

| 优先级 | 问题 | 证据和下一步 |
|---|---|---|
| P0 | Main 出口可以旅行，但 Lvl2 不能继续 Wira 任务 | WiraMapAudit.log 中 /Game/FirstPerson/Lvl2 没有 WiraMissionSetup、入口或出口。WiraPanels720.log 实际生成 BP_FirstPersonGameMode_C 和 BP_FirstPersonCharacter_C。需保留现有场景并配置第二关。 |
| P0 | 缺少独立第三关和最终通关路径 | AssetRegistry 只有三张 World，含 TutorialMap。唯一的 WiraMissionSetup 在 Main，final_mission=False。不可把进入 Lvl2 视作 Victory。 |
| P1 | 教程还没有引导任务 | TutorialMap 有 PlayerStart，无 WiraMissionSetup。已有菜单和自由练习兜底，尚无逐步教学。 |
| P1 | Circuit 正中心落点受阻风险 | 自动化在中心定位失败，改在 Y+115 的地面成功触发。需要真人步行确认道路宽度和可达性，没有移动任何地图 Actor。 |
| P2 | 半透明材质与 Nanite 不兼容 | WiraPanels720.log 中有 graffiti / dumpster_closed 等警告。检查实例和材质归属后再调整。 |

## 本轮已处理

- 重启后 Build.bat 锁文件仍在，但没有活动持锁。保留锁文件和 -WaitMutex，Tools/Build.ps1 已成功编译和链接。
- 修正只读审计的 Python 属性名、地图加载校验和未保存地图保护。实际读回 Main 的三个房间、奖励和下一关。
- 无任务 TutorialMap 过去没有进主线的明确入口。现在可从 Start Level 1 进入 Main，练习不再要求不存在的三个收集物。
- 三级 MORE 提示保留当前具体动作。采用新建的 M_WiraRoomText 做曝光补偿，改善封闭房间标签发黑。首次加载时部分文字曾短暂显示为黑块，随后在 720p 和 1080p 重跑均显示正常。见 Saved/Screenshots/WindowsEditor/WiraHint300005.png。
- NullRHI 下未等到菜单显示。包含 UMG 的测试须用 RenderOffscreen，并检查 Test Completed 的 Result，单看进程退出码会误判。

## 仍需验证

- 单人步行、场景碰撞、NavMesh、World Partition 全部区域、存档跨进程恢复、失败菜单与终局返回。
- 蓝图编译和已加载 Actor 的引用检查不能覆盖所有材质、动画、音频与软引用。Windows Cook 尚未执行。

## 早期修复记录

| 优先级 | 问题 | 证据 | 修正 |
|---|---|---|---|
| P0 | 启动与打包配置指向不存在的 `/Game/Wira/Maps/Map_Level01` 和旧 Main 包路径。 | 磁盘只有 `Content/Maps/Main.umap`、`Content/Maps/TutorialMap.umap`、`Content/FirstPerson/Lvl2.umap`；12/11 日志报告找不到旧 `Map_Level01.umap`。 | 已修正 `DefaultEngine.ini`、`DefaultGame.ini`，三图加载通过，待打包验证。 |
| P0 | 教程地图配置函数把 Continue 目标设为不存在的 `/Game/Wira/Maps/Main.Main`。 | `WiraMissionSetup.cpp` 原始 `ConfigureCleanMission(true)` 路径。 | 已改为 `/Game/Maps/Main.Main`；当前 TutorialMap 没有任务实例。 |
| P1 | 关卡菜单默认解锁了不存在的旧 Tutorial 路径，且存档可能保留旧路径。 | `WiraProgressSubsystem.cpp` 原路径；菜单以存档地图包列表构建按钮。 | 已指向真实 `TutorialMap`，菜单列表现在过滤不存在的包。 |
| P1 | 活动 `WiraRoomHUD` 没有 Update 07 提示；补丁只在 `Wira_Hints_07` 目录。 | 实际 HUD 只有 Title/Status，Gateway 未绑 H。 | 已把系统合入当前源码；UE 编译通过，PIE 待测。 |
| P1 | 原提示实现不含 60 秒 tier，也没明确 gate 暂停和转场。 | Update 07 `Clock` 只有 15/35 秒；HUD 计时未检查游戏暂停/房间 phase。 | 当前实现增加 60 秒、pause/phase/solved/memory gate；需 PIE 验证。 |
| P1 | 早期合并版本的 Crane BFS 方向不满足建议动作推进。 | 独立九谜题测试第一次执行失败于 Crane score 断言。 | 重新实现从当前格到目标格的 BFS；两套独立测试现在通过。 |
