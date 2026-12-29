# WIRA Clean：独立项目操作说明

> **当前项目说明（2026-12-14）：** 此文件保留了最初建项目时的导入与地图布置说明，其中部分旧地图路径及脚本步骤已过时。当前工作项目就是本目录的 `Wira.uproject`，Engine association 为 UE 5.7；实际地图是 `Content/Maps/Main`、`Content/Maps/TutorialMap` 和 `Content/FirstPerson/Lvl2`。不要为日常启动而重跑旧内容复制或地图生成步骤；请先阅读 `Docs/WIRA_PROJECT_STATUS.md` 和 `Docs/WIRA_NEXT_TASKS.md`。

这是独立的 UE 5.7 C++ 项目，入口为本文件旁边的 **Wira.uproject**，不是安装到旧项目的补丁。

地图固定如下：

| 游戏用途 | 现有地图资产 | 画面 |
|---|---|---|
| Tutorial | /Game/Maps/TutorialMap | 教程地图 |
| Level 1 | /Game/Maps/Main | 第一关地图 |

**ZIP 不含你电脑上的城市模型、贴图或 .umap。** 先运行复制工具，将旧项目 Content 原样复制进来，才能看到上述场景。这里没有用简模场景冒充原城市。

## 1. 创建独立工作目录

1. 关闭 UE。
2. 解压整个 ZIP，例如 `E:\Wira_Clean_Project`。不要解压到旧项目里面，也不要覆盖旧 Source。
3. 双击 `01_Copy_Old_Content.bat`。
4. 输入旧项目文件夹，例如 `E:\Workshop 2\WIRA_UE5_7\WIRA_UNREAL_5_7_PROJECT`。
5. 等待 Content copy complete。复制工具只读取旧项目，只向新项目空的 Content 写入，保留所有资产相对路径。

复制的是 Content，不复制旧 Source、Config、Binaries、Intermediate、Saved。旧测试资源文件夹会作为资产档案保留，避免破坏未知依赖；新存档、菜单和打包地图列表只使用上面两张地图。不要在新项目运行旧 v3/v4 地图生成工具。

如果显示“Expected city map not found”，不要乱搬 .umap；提供实际的 Content 路径再调整。复制失败时旧项目不会被删除，目标可能留有部分文件；使用全新解压目录重试，不覆盖已编辑的 Content。

## 2. 编译新项目

1. 双击 `02_Build.bat`。如果问 UE 路径，填写例如 `D:\EpicGames\UE_5.7`，即包含 Engine 文件夹的那层。
2. 等待 BUILD SUCCEEDED。需要之前能编译 Wira 的 Visual Studio C++ 工具链。
3. 双击这个新文件夹里的 **Wira.uproject**。

也可右键新 Wira.uproject → Generate Visual Studio project files → 打开新 Wira.sln → Development Editor / Win64 → Build Wira。

如果有错误，发第一条编译错误。不要把 Binaries 从旧项目复制过来。

## 3. 在白天街道设置 Tutorial

先打开 **Content/Maps/TutorialMap**。如果需要检查任务配置，在 World Outliner 选中现有 `WiraMissionSetup`；不要重复运行会替换关卡 Actor 的旧布置脚本。

1. 保持停止 Play。
2. 在 Outliner 保留一个 **PlayerStart**，放到街道起点，胶囊底部略高于路面，朝向蓝色门。
3. 用顶部 Add/Place Actors 搜索 **Target Point**，放一个到蓝色门入口中央的路面上，命名 `WIRA_RouteEnd`。
4. 在 Outliner 按住 Ctrl 同时选中 **PlayerStart 和这个 TargetPoint**，只能选这两个。
5. File → Execute Python Script → 选择本项目 `Tools/03_Setup_Tutorial.py`。
6. 工具设置默认第一人称角色、一个 200 HP 被动训练目标、一个 Codex 和门口触发器。它不会生成地板、建筑、路障或灯光，也不会改变已有建筑位置。
7. 检查被选中的新 Actor 是否在道路上；黄色提示说明某个位置没有检测到地面碰撞，需要手动移动。
8. 保存地图。运行 `Tools/05_Validate_Current_Map.py` 检查配置，然后 Play。

动作和 v3 的练习方式一致：WASD、鼠标转向、Z/X 左右拳、C/V 左右踢、左键 Stun Gun、E 收集/逮捕、P 暂停、F5 重试。允许挥空练习，不强制锁定攻击顺序。移动教学需要实际移动约 1.5 米。

练习动作后把目标打到 0 HP，靠近手铐位置按 E 逮捕，再收集 Codex。所有目标完成后菜单可以 Continue，或先 Explore 再走入蓝色门。目标未完成时门不能过关。

门的模型如果本来会阻挡玩家，调整门口那一部分碰撞，让人物可以进入触发区域。不要关闭整条道路的碰撞。

## 4. 在 Main 设置第一关

1. 打开 **Content/Wira/Maps/Main**，停止 Play。
2. 保留一个 PlayerStart 放在夜景地图可行走的入口。
3. 放一个 TargetPoint 到本关路线终点的道路上。
4. Ctrl 选中这两个，再执行 `Tools/04_Setup_Level1.py`。
5. 工具放置 3 名嫌疑人、3 个不同 ID 的 Codex；移到你想要的街角、店门口等可到达位置。
6. 在 Place Actors 搜索 **Nav Mesh Bounds Volume**，放入并缩放包住可行走街道，执行 Build Paths。鼠标在视口内按 P，确认道路有绿色导航覆盖。敌人使用导航，缺少 NavMesh 时可能无法追逐。
7. 保存，运行 `05_Validate_Current_Map.py`，然后 Play 测试。

这是按起点—终点布置的直线路线模板，不会从截图理解复杂巷道或生成建筑内部。路面、墙壁、障碍物的碰撞来自迁入的地图，需要实测。Codex 不要放在没有入口的建筑壳里面。

所有嫌疑人必须打倒后逮捕，三份 Codex 必须全部收集。本构建的第一关完成后显示完成信息；第二、三关地图未提供，所以不伪造下一关跳转。

配置工具仅能在带有 WIRA_CLEAN_PROJECT.txt 标记的新项目执行。首次配置会替换新项目当前地图里的旧 Wira 任务/敌人/拾取物/传送门/已放置玩家，保留城市几何、灯光、边界、路障和材质。操作可在保存前用 Undo 撤销。已有 Clean Actor 时会停止，避免重复刷一套；后续直接编辑现有 Actor。

## 5. 你要保留的方块动作

- 使用你上传的已修过编译错误的 v3 系列战斗逻辑和 Blueprint 事件。
- 第一人称继续显示方块手、枪、出拳、踢击及后坐反馈，不依赖新导入的人物动画。
- 保留旧 Combat 事件接口，未套用 v4 的攻击教学锁定。
- 原角色/动画资产通过 Content 复制保留，但默认角色使用原生方块第一人称。它不是正式人物手臂动画。
- 菜单有明确宽度、按钮高度和滚动区域，旧测试地图不会从存档混进关卡列表。
- 本工具不生成头顶的大字牌，所有 Python 朝向参数使用 roll/pitch/yaw 命名形式，避免先前的倒置文字问题。

## 6. 交件前检查

- Tutorial：移动、转向、左右拳、左右踢、射击都有响应；命中会扣敌人 HP，挥空不扣血。
- 敌人 0 HP 后停留倒地；E 逮捕只计数一次。
- Codex 收集只计数一次；教学为 1，Main 为 3。
- 教学目标不完整不能换关，完成后可以到 Main。
- Main 敌人能沿导航追人，不穿墙；玩家不能穿过障碍物或掉出道路。
- 死亡后 F5 重试重置本关目标；没有关内回血。
- P 菜单按钮能点，窗口大小下不会出现一字一行或列表溢出。
- Main 完成后提示本构建结束，不跳往不存在的地图。

## 7. 性能、VR 与范围

新配置关闭 Lumen、硬件光追和虚拟阴影，游戏默认低画质、720p 窗口、60 FPS 上限。编辑器画质仍可受本机设置影响；4 GB 显存下不能保证大型城市一定不崩溃。Nanite 模型与透明材质不兼容的资源需要单独处理；没有批量更改原材质。

需要 VR 时，在每张地图分别执行 `06_Current_Map_VR.py` 并保存。恢复 PC 用 `07_Current_Map_PC.py`。保留 OpenXR 和原 VR 输入；Android SDK/NDK、Quest 打包、设备性能和舒适度仍须实测，本包不是已验证的 Quest APK。

**验证边界：** 此环境没有 UE 5.7、MSVC 或 Windows PowerShell。已通过 4328 项生产规则检查、地图脚本模拟检查和包结构检查；未完成 Unreal 编译、实际地图运行或头显测试。请以你机器上的 Build 和 Play 结果为准。
