# Wira ｜ 调查与环境联动验收

> 2026-12-28 · 同一配置管理 PC 和 VR 点位。地面入口与远端谜题房仍分开。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

既有环境修复与城市交互保留。第三关案件完成后在同一 World 切换到最终战。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

Level 2 的 NEXT LEVEL 实测进入 Core Tower。旧地图与外部包签名未变。Lvl2 入口观察镜头有明显长帧。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

Main 与 Lvl2 各保留一名嫌犯，主线均需 E 逮捕与 3 枚 Codex。专项测试确认摩托命中 40、躲避 0，高压连续三次各 30。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

## 2026-12-21 · PC 与 VR 主菜单

MenuFullRoute 从新主菜单进入两个城市并通过全部任务、两次城市终端及返回菜单。城市地图文件哈希未变化。

## 2026-12-21 · 全息谜题与第一人称交互

Holo720 先逮捕，Holo1080 先收集。两个城市各验证两种解题顺序，均在 1 人和 3 件完成后解锁终端。移动、相机、调查、房间、回城、拾取与结算通过。静态光照和性能风险见 WIRA_HOLO_QA.md。

## 2026-12-17 · 现场调查、维修入口与物理恢复

本轮通过 1080p 打包路线的先收集后逮捕和 720p -game 路线的先逮捕后收集。每关 3 个独立入口，未核实保持隐藏。实际组灯数 Main 为 1 / 2 / 2，Lvl2 为 4 / 3 / 3。电力按已修复组数计算，修复只发生在解题后。位置和画面见 WIRA_INFRA_QA.md。

## 2026-12-17 · 控制室与现场设备

WiraEditor Win64 Development 编译与链接成功。RunUAT 完整 Cook、Pak、Archive 通过，0 错误，73 条 LogText 警告。独立 -game 720p 与重新 Cook 的 Windows Development 1080p 均从 START 走到 Lvl2 结算并返回主菜单。记录在 Saved/Logs/ChamberReleaseEditor.log、ChamberFinalUAT.log、Chamber720C.log、Chamber1080.log。 720p 顺序 Crane、Timing、Pressure，工业区实测灯数 0/3/6/10，重试恢复 0。1080p 反向顺序灯数 0/4/7/10。两者均到达 100%。当前设备位置、旧导航冲突与截图见 WIRA_CHAMBER_QA.md。

## 2026-12-16 晚间　Cyber Detective Mode 2.0

Detective720B 的 Main 按 Records → Code Lock → Circuit 恢复 0/5、2/5、3/5、5/5 盏指定灯。Lvl2 按 Crane → Timing → Pressure 恢复 0/10、3/10、6/10、10/10 盏指定灯。日志 CITY_POWER 标记 valid=1。每种状态都有固定机位的普通和调查截图。灯数仅统计指定地图灯，不包含 3 盏工作灯和面板信号灯。先完成远端 Crane 时入口机位的 33% 差异较小。

本轮依据见 [实施与验收](WIRA_DETECTIVE_QA.md)。下方为历史版本，旧的单次扫描说明及发布路径已被本轮取代。

---

## 2026-12-16　Tutorial 街道与桌面鼠标

下文是上一版城市测试。Tutorial 的旧起点坐标和通道宽度已过时，当前按远端人行道和路口路线验证。

范围、实测数据和复查步骤见 [WIRA_STREET_QA.md](WIRA_STREET_QA.md)。以下是较早版本记录。

---

2026-12-15 · UE 5.7.4 · Windows PC · TutorialMap / Main / Lvl2

## 范围与兼容性

- 先完成上一版剩余工作。DeployEditorBuild、DeployBP15、DeployRules15、DeployFreshUAT、DeployFreshPIE、DeployFresh720 均已运行。旧版完整 Cook 为 0 错误、73 警告，旧包保留在 Saved/Wira_PC_20261215_DeploymentFresh。它没有本次调查和环境功能。
- 本轮保留原任务管理、HUD、收集验证、六个可玩房间、H 分级提示、嫌疑人的战斗和逮捕、蓝门、两台实体终端、已有存档与结算。没有编辑地图、Blueprint、Widget Blueprint、旧材质或 Level 3 / Final。没有安装新插件。源文件、配置与工具备份见 WiraPatchBackups/City_20261215_174140。
- 训练按动作、现场调查、技术验证、训练遭遇、逮捕、训练奖励、蓝门推进。两关分别只有 Mat Rempit 和 Cable Thief。两关调查均可跳过，可先逮捕或先收集。任一关三题全部恢复、三件奖励和一人逮捕齐全才开放实体终端。结算只由交互触发，继续探索保留当局状态。
- WiraScan 默认 R。只扫描视线内、前方、距离不超过 1150 cm 的登记设备。E 复用原有准星和近距离阻挡检查。复阅不增加收集数。没有新 Tick。普通目标指示为平面距离及方向，并非绕障路径。
- 每个系统按所属地图、PuzzleKind、双向 Gateway 绑定及 IsSolved 校验。TSet 防重复，返回才解锁奖励。各关只在初始化、恢复、逮捕及有缺灯时的有限重试更新灯组。30 秒提醒仅在游戏计时中触发，解谜、失败、转场和达标时抑制。存档仍只负责关卡完成和解锁，未实现局内 checkpoint，不存在可测试的局内读档。

## 地图实测

单位为米，坐标为世界 XYZ 厘米。环境范围来自 Editor 已加载静态场景网格，排除天空球。地面跨度来自既有 PIE 1 m 网格中从出生点可达的样本中心。它是估算，不代表全部可玩面积。完整 AABB、房间高度、碰撞和旧导航测量限制详见导出包 Maps。未穷举未加载的 World Partition 单元。

| 地图 | 环境跨度 XYZ | 连通地面跨度 XYZ | 实测玩家出生 | 嫌疑人出生 | 蓝门或交接瞄准点 |
|---|---|---|---|---|---|
| TutorialMap | 138.14 × 66.84 × 40.36 | 55 × 16 × 1.07 | 3970,1260,157.22 | 160,230,157.22 | −1430,805,208 |
| Main | 147.96 × 175 × 100.79 | 14 × 51 × 1.10 | 40,2250,115.15 | 110,40,115.15 | 54.985,−1816.485,226.264 |
| Lvl2 | 80 × 160 × 40.60 | 25 × 59 × 2.08 | −1160,980,90.15 | −45,3200,90.15 | −1895.264,4414.264,171.806 |

三个关卡的现场设备为 WiraFieldNode，按下表出现顺序从 _0 编号。谜题与奖励在 PIE 中分别为 WiraPuzzleGateway 和 WiraEvidencePickup，按关卡从 _0 编号，打包后 Actor 名可能带动态后缀。

| 位置和用途 | 设备坐标 | 入口 | 奖励 |
|---|---|---|---|
| 训练木板旁 Patrol log | 1480,355,157 | 无 | 逮捕后领取 −615,565,141 |
| 训练前街 Uplink | 940,356,157 | 无 | 与上述共用一件 |
| 援助收据 / Code Lock | 140,1580,115 | 350,2080,25 | 350,1840,70 |
| 断电路段 / Circuit | −155,1130,115 | −470,1860,25 | −300,2100,50 |
| 调度记录 / Records | −120,610,115 | 880,830,25.18 | 440,670,60 |
| 空气监测 / Pressure | −1040,1690,90 | −560,1320,0 | −785,1490,65 |
| 西侧电缆 / Timing | −1305,2600,90 | −1510,2160,0 | −1530,2410,65 |
| 货场记录 / Crane | 155,3860,90 | −300,3050,0 | −825,3070,65 |

Main 的 BP_WiraExitScreen 连接 /Game/MyAssets/wallshutter/StaticMeshes/Cube_004。Lvl2 的 AWiraExitTerminal 连接 /Game/assets/endingTerminalSlums/StaticMeshes/Cube_004。货箱区和街道上的调查点用于提示对应谜题。训练木板登顶仍为可选，未将远景楼房、未证实的门或高层通道改成必经点。

## 灯光与设备

本地 PIE 的 Outliner 标签如下。运行时以既有灯具位置匹配，实际 Actor 名见 CITY_LAMP。每题只恢复自己的组。现场显示屏和本地无阴影信号灯同步切换。Main 逮捕加上 SECURED，供电独立于逮捕。Lvl2 另有三盏无阴影工作灯照亮入口、西侧和吊机通道，不改全局曝光或太阳光。

| 解谜事件 | 对应系统 | 原灯组标签 |
|---|---|---|
| Code Lock | 援助台账 | SpotLight9 |
| Circuit | 街道照明 | SpotLight6、SpotLight5 |
| Records | 调度档案 | RectLight、SpotLight11 |
| Pressure | 监测泵 | RectLight5、RectLight9、RectLight10、SpotLight3 |
| Timing | 同步电网 | RectLight7、RectLight8、SpotLight2 |
| Crane | 货运记录 | RectLight11、SpotLight5、RectLight6 |

## Mat Rempit

- D:/Downloads/MatRempitFix.blend 经 Blender 5.3.1 只读检查，前后 SHA-256 均为 ED511E4F394FDCE29248307C77D321C41D324D056A3A643919224ADD329B3972。Ch20 父级与 Armature modifier 指向 Armature.001。Mixamo 单根 Hips，65 骨，52 个非空权重组，25,240 个顶点无漏权重。另一套隐藏 Armature 未导出。原有两段 Action 保留。头、脊柱、双上臂、双腿、双手分别验证变形。
- Saved/CityQA/MatRempit/ 下有 MatRempit_Work.blend、SK_MatRempit.fbx、三段动画 FBX 和贴图。仅在导出副本上烘焙轴向修正。原比例 0.01 和 X 轴 90°，静态高度约 178.6 cm。首次动画导入头部落在错误轴向，修正后用 UE AnimPoseExtensions 抽样。
- /Game/Wira/Campaign/Characters/MatRempit/ 中新增 SK_MatRempit、SK_MatRempit_Skeleton、M_Rempit、T_Rempit_Base、Normal、Rough、Spec 及 A_Rempit_Idle、Walk、Jog，共 10 件。沿用敌人胶囊，无新增物理资产。角色不使用不兼容的 ABP_Unarmed，离线重定向自 MM_Idle、MF_Unarmed_Walk_Fwd、MF_Unarmed_Jog_Fwd。按移动速度切换，倒地沿用原有冻结姿势。无新攻击、受击或逮捕动画。
- Saved/CityQA/limb_ranges.json 记录双手双足等 30 fps 采样范围。Jog 中左右手局部 X 分别在 5.55 至 34.89 和 −34.04 至 −3.93 cm，均随时间移动。根骨前后没有持续位移。自动采样不能证明每帧脚掌完全贴地。

## 修改范围

- Source/Wira/Game 下新增 WiraField.cpp，修改 WiraGameMode.h / .cpp 和 WiraCampaign.cpp。
- Interaction 下新增 WiraFieldNode.h / .cpp，修改 WiraPuzzleStation.cpp、WiraPuzzleGateway.cpp。仅在玩家停稳、当前操作反馈结束后允许城区平台开始 1 秒计时。
- AI/WiraEnemyCharacter.h / .cpp、Characters/WiraCharacter.h / .cpp、UI/WiraCampaignPanel.cpp、Tests/WiraRouteAutomation.cpp。Config/DefaultInput.ini 新增 WiraScan。无新输入插件。
- Content/Wira/Campaign/Characters/MatRempit 下为新增 UE 资产。导入脚本、工作副本、骨骼测量和 PIE 检查保存在 Saved/CityQA，独立于 Content。未改 .uproject。
- Wira_Context_Tools 更新调查点、图片、测试证据、导出清单和 Notes。Docs/WIRA_*.md 记录本次结果与课程设计补充。

## 已定位和修复

1. 首版自动化对 CanDeploy 的含义理解错误。它只确认下关包存在。现检查 AwaitingDeployment 及提前调用 TravelToNextLevel 被拒绝。早期失败日志 CityEditor720。
2. 首次走工业区时，玩家在 Crane 上交战误触入房，CityEditorB 超时。现检测玩家停稳及反馈，避免交战时开始充能。工业区初遇距离上限改为 6.7 m，街区为 4.8 m，首次交火或三题完成后仍用既有察觉规则。未改伤害、攻速、胶囊或原谜题。
3. 初版停电太暗，增加三盏局部工作灯并标定信号灯。调整 Cable cut 朝向以面向连通的西侧通道，前方 96 cm 的候选站位距最近连通采样点约 1 cm。改善高亮文字对比，移除训练阶段空白复选框。
4. 角色初次导入时 Commandlet 没有可用的 Slate 环境。换用离屏 Editor 后发现 UE 骨骼轴向错误、材质槽未持久化。修正导出轴向、Skeletal Mesh 用途和槽写回，并检查运行时材质。CityPIEA 的 Python 回调曾重入，已加入生成器运行保护。最终 CityPIE 新进程从磁盘读到 M_Rempit 及四张纹理。
5. 确认 TutorialMap、Main 和 Lvl2 地图连同外部包共 565 个文件与前次导出哈希一致。环境变化均在运行时发生。现有连通样本分别为 730、342、808 个，沿用此前相同几何的导航层测量。

## 测试证据

| 测试层级 | 范围与结果 |
|---|---|
| 静态检查 | 读取当前 Source、Config、地图与资产注册表。当前三个 World、3 个 Skeletal Mesh、2 个 Skeleton、23 个 AnimSequence、2 个 AnimBlueprint、54 个 SoundWave。未逐节点审查所有 Blueprint |
| 独立 C++ | g++ 执行当前 Tests 和旧版验证用例共九组，全部通过。包含 9 套规则、Hint、收集与房间。没有用旧安装包覆盖源码 |
| UE 编译 | Tools/Build.ps1，WiraEditor Win64 Development，最终 25 项成功，48.86 秒。RunUAT BuildCookRun 从源码构建并完整 Cook、Stage、Pak、Archive，ExitCode 0，0 错误、73 条 LogText 警告。详见 CityEditorBuild、CityUAT15 |
| Editor PIE | CityPIE 通过。新进程重读材质和动画，三图正常出生，各有 1 个 RecastNavMesh 和 1 名敌人，两关分别 3 个入口与 1 台终端。提前转场请求均被拒绝。PIE 只做启动和抽查 |
| Editor -game | CityYard 1280×720 从实际 Lvl2 开始，三题与交接后返回菜单，Result={Success}。早期全程测试失败见上文，修复后全程见 Windows 包 |
| Windows 1920×1080 | City1080 通过。START → P 暂停与恢复 → 车顶木板往返和墙面阻挡 → 两台训练设备 → 训练逮捕与奖励 → 蓝门 → Main → Lvl2 → MAIN MENU。共 6 次解题，各按 H 三次，7 次拾取，3 次逮捕。包含两台选做调查、锁定终端、继续探索与再次结算、第三关按钮禁用。隔离存档的完成和解锁列表三次写入回读一致 |
| Windows 1280×720 | CityReverse 通过。先等待玩家 HP 归零，点击 RETRY，随后先制服、收齐三件再逮捕。确认 30 秒交接提醒。Lvl2 首轮先解三题，100% 时按 F5，日志记录 10/10 → 0/10，逮捕及收集为零。再次完成三题、收集、逮捕、交接与返回菜单。隔离存档三次往返一致。截图 BeforeF5.jpg 与 AfterF5.jpg 在 Screenshots/Level2 |
| Blueprint 与 UE 规则 | CityBP15 的项目清单共 13 个 Blueprint 编译成功，0 错误、0 警告、0 加载失败。CityRules15 的 Wira.Rules.MissionAndCombat 通过 |

Windows 包路径为 Saved/Wira_PC_20261215_City/Windows/Wira.exe，整个 Windows 文件夹为 1,782,736,427 字节。日志均在 Saved/Logs，加 .log 后缀。路线由 Wira.Play.MainRoute 使用模拟键鼠、UI 点击、导航辅助及已知解法，未使用 TeleportTo 或直接改写 Pawn 位置。原有房间过场保留。固定 QA 摄像机只切换观察视角。测试存档使用独立目录和新建 QA Slot。

## 同一镜头下的环境对照

| 进度 | Main，照明数量 | Lvl2，照明数量与 HUD |
|---|---|---|
| 0 | 0/5 | 0/10，Blackout 0% |
| 1 | Records 后 2/5 | Crane 后 3/10，Emergency 33% |
| 2 | Code Lock 后 3/5 | Timing 后 6/10，Partial 67% |
| 3 | Circuit 后 5/5 | Pressure 后 10/10，Full 100% |

City1080 记录解题时的 CITY_POWER 和领取后的 CITY_VIEW，均通过指示灯、灯组与 HUD 一致性检查。路线在领取后再次提交同一 Station，拒绝重复登记。这里只验证上述解题顺序，不代表所有排列已测。

原图在 Saved/WalkQA/City1080/Saved/Screenshots/Windows/。导出为 Screenshots/Level1/WalkState1_0.jpg 至 WalkState1_3.jpg 和 Screenshots/Level2/WalkState2_0.jpg 至 WalkState2_3.jpg。第一关镜头 XYZ 为 (25,2310,330)，Pitch −15°，Yaw −90°。第二关为 (−1150,820,490)，Pitch −12°，Yaw 74°。33% 首先亮起远处货场，近景仍是红光，67% 右侧设备上线，100% 入口及货箱明显变亮。WalkRider 为游戏内服装和姿态参考。

## 现场设备视线

CitySight 在真实 PIE 世界对既有连通导航采样点做两次 Visibility Line Trace，分别从采样面以上 146 和 125 cm 射向设备中心。八台均有至少三个通过双高度检查的邻近样本。按设备序号，训练为 5、4，Main 为 5、4、4，Lvl2 为 4、3、4。站位见 Test_Evidence.json 中 CITY_SIGHT。该检查测遮挡，不代表玩家已经逐点走到或交互。

## 仍待人工验证

- 自动化已走通训练两台与两关首台设备。剩余四台还需真人逐台接近并交互。扫描高亮只针对登记的现场设备。普通方向指示不做完整绕障规划。
- 已知警告包括 Main 的文本本地化、InterchangeAssets 的 M_Default 与 M_ClearCoat 缺少 Nanite 用途，以及若干半透明材质无法按 Nanite 渲染。切图或关闭 PIE 时有 CrowdManager 未找到 Recast 的短暂警告。活跃世界能读到 Recast，各路线能走通。未重存同学的地图和材质。
- 没有逐个路口、视角、低帧率 Timing、全排列、长时间稳定性或 GPU 成本认证。程序已接声音，尚未人工监听。场景没有新增可穿越的门、可操作机械动画或复杂 CCTV 功能。没有改写原 GDD 的故事，没有开始 VR 或后续关卡。

## 建议现场复核

1. 在 Windows 文件夹打开 Wira.exe，点 START。用新玩家走完训练，确认第一次能认出 R 和 E 的区别，观察木板会否被误认为必经路线。
2. 两关分别从各设备背后和隔墙方向按 R，再绕至正面。确认隔墙无法登记，正面扫描后 E 可读、复读不会增加 Codex，记录声音及字幕可读性。
3. 在 Lvl2 先走 Pressure，换一个解谜顺序，确认近景先亮。验证 Timing 和 Crane 完成后各自屏幕上线。完成时选择 Continue Exploring，重走暗角和吊机旁坡道，确认可回到交接屏幕。
4. 美术复核时，打开 Wira.uproject，在 Content Drawer → Content → Wira → Campaign → Characters → MatRempit 双击 SK_MatRempit。在 Skeletal Mesh Editor 的 Asset Details → Materials 核对 Element 0 为 M_Rempit。打开 A_Rempit_Idle、A_Rempit_Walk、A_Rempit_Jog，用 Animation Sequence Editor 慢放核对双臂、脚底、头盔和转向。无须手工重新导入。
5. 目标电脑用 Console 输入 stat unit 观察帧时间，再输入 stat gpu 对照停电和全亮。关闭统计后试听扫描、解题、奖励及交接。以真人体验确认目标时长。
