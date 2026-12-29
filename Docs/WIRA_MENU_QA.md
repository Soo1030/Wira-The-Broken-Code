# WIRA 主菜单迁移与验收

> 2026-12-28 · 扩展现有世界空间菜单，真实 OpenXR 按键派发仍待设备验证。 详见 [迁移与验证](WIRA_VR_MIGRATION_REPORT.md)。

## 2026-12-27 · PC 战斗手感与实测

本页保留专项验收历史。当前版本与战斗相关回归见新记录。

[本轮变更、实测与手动复测](WIRA_GAME_FEEL_QA.md)

## 2026-12-27 · PC 战斗表现

原有内容保留下方，当前战斗和打包验证详见本轮报告。 [本轮文件、实测及限制](WIRA_COMBAT_VISUAL_QA.md)

## 2026-12-26 · 动作与特效

本页保留原有专题记录。动画库已到位，后续修改与回归结果见本轮报告。 [本轮文件、实测与限制](WIRA_LIBRARY_QA.md)

## 2026-12-23 · 最终战

保留 START 和 CONTROLS。新增独立 GAME COMPLETE 页面及 MAIN MENU、QUIT。实体鼠标、音量和结局 QUIT 仍需人工确认。 [实施、文件与验收记录](WIRA_FINALE_QA.md)

## 2026-12-22 · Core Tower 与 HUD v4.2

TowerMenu 在 1920×1080 通过 CONTROLS、BACK、START 进入 Tutorial。TowerFull 验证通关回到菜单。未测试头显或 QUIT。 [集成与测试报告](WIRA_TOWER_QA.md)

## 2026-12-22 · PC 战斗、敌人和 Control Rig

沿用现有主菜单。更新游戏内操作说明。当前版本没有真实头显复测，旧版模拟 VR 结果不能替代。 详见 [战斗验收](WIRA_COMBAT_QA.md)。

日期 2026-12-21。工程 E:/Wira_Clean_Project/Wira.uproject，Unreal Engine 5.7.4，Win64 Development。

## 来源与实际迁移

- 原始资料为 E:/WiraVR.zip 和 E:/WiraVR/WiraVR。ZIP 和解压目录中的 L_MainMenu.umap、WBP_MainMenu.uasset 及 menu_cover.jpg 的 SHA-256 均一致。
- 来源 WiraVR.uproject 的 EngineAssociation 为 5.6。实际 UE 5.7.4 资源扫描在 MenuDeps.log 报告原 L_MainMenu、BP_VRMainMenu、WBP_MainMenu 等包无法加载。FortniteMain 自定义版本为 268，本机支持 225，另有 UE5-Main 等版本差异。因此原 Blueprint 和二进制地图无法直接迁移到本机。
- 从来源 SourceArt/Backgrounds/menu_cover.jpg 导入真实封面，2000 × 1125。原始 JPEG 另存 SourceArt/MainMenu/menu_cover.jpg，SHA-256 与原件相同。导入纹理为 /Game/Wira/Campaign/UI/T_MenuCover。
- 通过受支持的 Unreal Editor AssetImportTask、EditorActorSubsystem 和 LevelEditorSubsystem 创建、保存 `/Game/Maps/L_MainMenu`。其场景包含隐藏的可碰撞 Floor 与 MenuPlayerStart。封面和按钮由当前 Wira C++ UMG 构建。复用当前项目已有的 menu_panel_bg、btn_menu_normal、btn_menu_hover、btn_menu_pressed 与音效。
- Config/DefaultEngine.ini 的 GameDefaultMap、EditorStartupMap 均指向 /Game/Maps/L_MainMenu。Config/DefaultGame.ini 增加该图的 MapsToCook。原有 TutorialMap、Main、Lvl2 和全部外部包哈希与前一次资料包记录一致。没有变更谜题、城市资产或蓝图。

## 功能和架构

| 功能 | PC | VR |
|---|---|---|
| START | 鼠标左键操作 UWiraMenuButton，进入 TutorialMap | 右控制器瞄准，通过 WidgetInteractionComponent 触发相同按钮，进入 TutorialMap 并保持 VR Pawn |
| CONTROLS | 打开 PC 操作说明，显示移动、战斗、调查、谜题和暂停快捷键 | 打开 VR 操作说明，保留原有转向设置和已解锁关卡入口 |
| BACK | 返回主菜单 | 返回主菜单 |
| QUIT | AWiraPlayerController::QuitGame 正常退出 | 相同逻辑 |

UWiraGamePanel::BuildMainTitle 与 BuildMenuControls 同时服务桌面和世界空间菜单。前端地图在 AWiraGameMode::InitializeMission 中只显示菜单，START 才加载真实 Tutorial。PC 全屏使用 1280 × 720 的设计坐标并等比缩放。VR 标题在 130 cm 距离显示约 2.05 m 宽的 1920 × 1080 World Space WidgetComponent，用已有 M_AssistGlass 校正曝光，并在首次显示时刷新纹理及布局。跟踪到右手时显示无碰撞的瞄准线。旧 VR HUD 在离开标题菜单时恢复原来的面板尺寸和材质。

AWiraGameMode::InitGame 支持 VR Preview 的 stereo 状态、-vr、-WiraVR，以及 WiraVR=1 URL 选项。TravelOptions 将 VR 选择传递至 START、RETRY、已解锁关卡和正常下一关过程。PC 原有流程继续使用普通 Pawn。

## 实际测试

| 测试 | 结果 |
|---|---|
| Unreal 资源扫描 | MenuDeps.log 证实来源包自定义版本不兼容 |
| 资源与地图创建 | MenuImportB.log 的 MENU_COVER_READY 和 MenuMap.log 的 MENU_MAP_READY |
| WiraEditor Win64 Development | MenuBuildE.log，成功。使用 Tools/Build.ps1 和 -WaitMutex |
| 720p Editor -game | MenuPC.log 点击 CONTROLS、BACK、START 成功。MenuVRFinalE.log 使用真实世界组件碰撞、模拟射线和指针事件，三按钮通过，并保持 VR Pawn |
| 新 Win64 Development 包 | MenuUAT.log 为 BUILD SUCCESSFUL、ExitCode=0，Cook 0 error(s)、73 warning(s) |
| 1080p 实际 Windows 包 PC | MenuPCPack.log 的 MENU_PASS，默认启动 L_MainMenu，鼠标点击 CONTROLS、BACK、START，抵达真实 Tutorial |
| 1080p 实际 Windows 包 VR 模式 | MenuVRPack.log 的 MENU_PASS，默认启动 L_MainMenu，模拟控制器射线点击 CONTROLS、BACK、START，抵达真实 Tutorial 并保持 AWiraVRCharacter |
| PC QUIT | MenuPCQuit.log，实际 WIRA_MENU_QUIT screen=2、鼠标 QUIT、Engine exit requested 与 Log file closed |
| VR QUIT | MenuVRQuit.log，实际 WIRA_MENU_QUIT screen=2、world widget 点击、Engine exit requested 与 Log file closed |
| PC 完整主线回归 | MenuFullRoute.log，720p 从 L_MainMenu 点击 START，Tutorial、Main、Lvl2、结算、MAIN MENU。7 次解题含教学练习，3 次逮捕、7 次拾取、3 次存档验证，Test Completed Success，进程 ExitCode=0。Tools/check_infrastructure.py 与 Tools/check_holo.py 均通过，7 次同帧双键保护。 |

MenuBuildA 首次出现 UVerticalBox 未包含完整声明，已补 include 后构建通过。MenuImport.log 的 nullrhi 命令行导入因 Slate Application 未初始化崩溃，改用离屏实际 Editor 导入后成功。VR 首次呈现中发现过亮、阅读尺寸不足及框线缺失，调整菜单专用渲染材质、世界尺寸、分辨率与首次重绘后实拍复核。开发过程中没有强制结束 Editor 或绕过构建锁。

Windows 包在相同工程根目录 Saved/Wira_PC_20261221_Menu/Windows。双击 Start_Wira_PC.bat 使用 -nohmd，双击 Start_Wira_VR.bat 使用 -vr -WiraVR。常规 Wira.exe 默认加载新主菜单。启动时应保留整个 Windows 文件夹。

### 实拍

- PC 主菜单 Saved/WalkQA/MenuPCPack/Saved/Screenshots/Windows/MainMenu_PC00000.png
- PC 操作说明 Saved/WalkQA/MenuPCPack/Saved/Screenshots/Windows/MainMenuControls_PC00000.png
- VR 模式主菜单 Saved/WalkQA/MenuVRPack/Saved/Screenshots/Windows/MainMenu_VR00000.png
- VR 模式操作说明 Saved/WalkQA/MenuVRPack/Saved/Screenshots/Windows/MainMenuControls_VR00000.png

VR 截图来自无头显的桌面离屏视图。实际 Quest 或其他 OpenXR 头显的跟踪、双眼画面、物理扳机及舒适性仍未实测。当前 VR 触发绑定沿用 OculusTouch_Right_Trigger_Click。自动化没有验证整个 VR 战役。

## 文件

- 新增 Content/Maps/L_MainMenu.umap、Content/Wira/Campaign/UI/T_MenuCover.uasset、SourceArt/MainMenu/menu_cover.jpg。
- 修改 Source/Wira/UI/WiraCampaignPanel.cpp、WiraGamePanel.h/.cpp、WiraPlayerController.cpp，Characters/WiraVRCharacter.h/.cpp，Game/WiraGameMode.h/.cpp、WiraCampaign.cpp，Tests/WiraRouteAutomation.cpp。
- 修改 Config/DefaultEngine.ini、DefaultGame.ini。新增打包目录内两种启动方式。
- 首次变更前备份 WiraPatchBackups/Menu_20261221_123611，包含原 Source、Config 和 Docs。

## 实际头显验收步骤

1. 连接头显和右控制器，确认使用 OpenXR Runtime。
2. 在 Unreal Editor 打开 Content Drawer > Maps > L_MainMenu。PC 使用 Play，VR 使用 Play 下拉菜单 > VR Preview。也可直接运行独立包的对应启动批处理。
3. 右控制器瞄准 CONTROLS，观察定位线与高亮，按 Right Trigger，确认打开 VR CONTROLS。操作 BACK，再选 START，检查 Tutorial 仍使用 VR Pawn。重新启动时选 QUIT。
4. 以上实机验收完成后再确认 VR 正式交付。当前未调整 Tutorial 或两城的 VR 谜题机制。
