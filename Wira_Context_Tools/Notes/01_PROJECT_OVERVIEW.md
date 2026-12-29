# 01 ｜ 项目概况

《Wira: The Broken Code》是 UTeM Workshop II 的 PC 第一人称调查动作游戏。故事设定为 Neo-Nusantara，核心主题是 Rukun Negara 中的 Kedaulatan Undang-Undang。设计方向是用调查、约束嫌疑人、核实记录和移交证据体现程序正义。该叙述是设计背景，不能当作关卡里已实现的剧情。

- 本地项目 E:/Wira_Clean_Project/Wira.uproject，EngineAssociation 5.7，安装版本 5.7.4，Win64 Development。Config/DefaultGame.ini 的 ProjectVersion 为 {{version}}。没有本地 .git 历史可用于回溯。
- 目录中 Source/Wira 为 Runtime 模块，Config 管理输入和打包，Content 保存三图与资源，Tools、Tests、Docs 分别是开发工具、测试和项目记录。Wira_* 旧安装包、WiraPatchBackups、Saved、Intermediate 和 DDC 不作为源代码合并。
- PC 战役从 /Game/Maps/TutorialMap 开始。EditorStartupMap 是 /Game/Maps/Main。工业区是 /Game/FirstPerson/Lvl2，包含外部 Actor 和 World Partition 依赖。三图列入 MapsToCook。不要用编辑器启动地图推断玩家起始关。
- 资产数量见 Source/Asset_Inventory.json。原工程保有 OpenXR、XRBase、EnhancedInput、PythonScriptPlugin 和 EditorScriptingUtilities。PC 输入主要由 DefaultInput.ini 和 C++ 直接绑定。VR 没有在本轮验证。
- 目前主线在 Level 2 结束。可复用角色、收集、谜题和 UI 已足以设计新任务。优先调整线索含义、触发次序和动线，不新增强制收集数量。
