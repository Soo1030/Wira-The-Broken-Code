# Level 3 调查接入指南

适用 UE 5.7.4 的 Wira 项目。地图交付前没有新增 Level 3 包、坐标、入口或正式故事。以下是地图到手后的配置步骤。

## 放置和配置

1. 先在接收的地图副本检查 World Settings → GameMode Override、World Partition 和 PlayerStart。使用 AWiraGameMode、AWiraCharacter、AWiraPlayerController 和 AWiraHUD 的现有组合。用 Outliner 搜索 WiraMissionSetup，确认任务只有一个权威来源。
2. 打开 Place Actors → All Classes，搜索 WiraFieldNode。将 Actor 放在可站立、有视线的位置，屏幕正面是本地 +X。让玩家能在约 1.5 m 内对准屏幕。无需复制旧关的灯组或放置额外 Codex。
3. 在 Details → Investigation → File 填 Evidence ID，使用唯一且持久的内部名。以后调文案、移位或翻译时保持 ID。Case ID 使用简短案名，Objective ID 使用屏幕上能读清的设备简称。Title、Short Description、Analysis、Report、Completion 分别写目标名、第一观察、分析结果、核验结论和解决后的实际变化。文字使用简短英文。
4. Category 选 Evidence 或 Technology。Focus Seconds 默认 0.85，Range Cm 默认 1150。勾选 Inspect 代表需走近按 E 阅读或验证，故障类取消勾选后会自动核验。Required 描述简报，单独勾选不会增加过关条件。Highlight 控制未对准时的标记。Scan Sound 是 /Game/Wira/Campaign/Audio 下的资源名，例如 sfx_ui_navigate。
5. 在同一 Actor 的 Gateway 选择关内真实 AWiraPuzzleGateway。用 Details 检查其 Station、Room、ReturnPoint、PaletteMaterial 和 Station 的 SessionGateway、Reward。显示名由 RoomTitle 提供。每个实际奖励须有唯一 Codex ID。若只做可选记录，Gateway 可以留空。尚未确认关联时不要指向其他地图的 Actor。
6. Environment Group 填真实设备组标识，Suspect ID 可填案件确认的嫌疑人名。核验该记录或解决关联问题后才显示案件联系。当前按每关一名嫌疑人设计。需要实际物理恢复的设备，由关卡接入现有 RegisterSolution / ApplyBanks，或在该关的完成事件调用已有 Refresh。组名本身不会自动定位灯光。现有两个关的固定灯组不能直接套用于新地图。
7. 运行时节点在 BeginPlay 注册。AWiraCharacter 的 UWiraDetectiveComponent 自动根据视线筛选，原有 HUD 会读取记录及 Gateway 状态。项目描边材质为 /Game/Wira/Campaign/M_WiraInvestigation，默认使用 221 至 224 四个 Stencil。已使用 Custom Depth 的组件保持原样。Filter Strength 为 0 时可独立禁用全屏效果。未来控制器可以调用 Toggle 和 SetScanSource，传入本地指向组件，不需要重新实现分析计时。

## 任务接线与保存

新记录走现有组件即可。正式关卡还须在交付后确认地图软引用、GameMode 的 Stage、任务条件、灯组、传送目标、通关存档及 MapsToCook。当前 Lvl2 的下一关保持关闭。不要提前启用 Next Level。

WiraCleanProgress_01 在原有 RecordCompletion 时机按地图归档已分析、核验、解决的记录、Codex 和逮捕信息。CompletedCase 可读取历史。重开任务从初始现场开始。没有局内 checkpoint 入口，因此未保存部分聚焦或临时描边。World Partition 地图应让任务必需的记录和对应 Gateway 在任务期间保持加载，并检查跨单元返回和存档。

## 验收

2026-12-16 已用 Tools/test_detective_configuration.py 在单独的 Main PIE 进程临时配置 QA.Optional。0.65 秒聚焦、关联 Gateway、自动核验、FilterStrength 为 0、暂停和任务计数通过。见 Saved/Logs/DetectiveConfig.log 中的 LENS_CONFIG_PASS。脚本仅供独立、无未保存内容的测试进程使用，退出不保存地图。正式新地图仍须逐项验证。

- 从正常出生点走到证据。确认 R、移开重置、遮挡、重复扫描、E 检查、暂停、Q 返回和失败 Retry。
- 先调查和直接解题分别测试，核对名称和方向。检查解题只改变关联组，回到入口才能手动领取对应奖励。
- 检查疑犯可见性、逮捕、交接、Continue Exploring 与再次交接。核查归档的稳定 ID 和重开清空的局内状态。
- 检查 720p / 1080p、目标机 Cook 和 Windows 包。VR 仍需真实头显与手柄验证。
