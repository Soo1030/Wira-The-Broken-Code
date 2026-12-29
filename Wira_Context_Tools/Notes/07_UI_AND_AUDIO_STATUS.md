# 07 ｜ UI、音频与动画

## 房间与调查

保留主 HUD 布局与原声音库。全息主屏、线索屏与 H 墙共用 M_AssistGlass。控件用明亮边框标出焦点，按压时显示短脉冲和操作结果。新墙面是本地 UWidgetComponent，使用 Slate 绘制，非视频和全屏菜单。Scanner.CueVolume 和 Room.CueVolume 分别控制相关音效。自动化可核对事件和加载，不能证明扬声器音量或听感。

## 界面

WiraCampaignPanel.cpp 使用 UWiraGamePanel 拼装主菜单、暂停、目标、HP、准星、交互、CODEX 计数、逮捕和结算。代码中 WBP_* 名称并不代表存在同名 .uasset。主菜单提供 START、CONTROLS、QUIT。P 暂停，RESTART 或 F5 重来，失败页有 RETRY。未确认完整的画质、键位重绑、音量设置界面。

UWiraRoomHUD 分开显示目标、机制、距离方向、反馈、提示和操作行。AWiraPlayerController 负责切换菜单和输入。两关均显示逮捕、收集和终端状态。达标后可继续行走，用 E 进入结果页，NEXT LEVEL 仅在有合法下一关时可用。主线截图见 Screenshots 对应目录。未针对所有 DPI、4:3、超宽屏或色觉差异做验收。

## 音频

Asset Registry 记录 54 个 SoundWave 和 4 个 SoundClass。WiraMedia.h 在 /Game/Wira/Campaign/Audio/ 按名加载。检查到菜单、街区和工业区 BGM，街区及工业区环境声，UI 悬停、点击、暂停、导航，脚步、命中、受伤，逮捕、收集和任务结算等调用。蓝门复用 hum 素材并设置距离衰减。资源存在、调用存在和实际听到是三件不同的事。本轮离屏采集静音。未确认所有混音和谜题按键音。若提示易漏看，建议先检查奖励解锁与拾取声音是否能区分。

## 动画

Main 的 Mat Rempit 用独立 Skeleton，现有 Idle、Walk、Jog 离线重定向到该骨架。只在速度区间切换时播放对应序列，沿用既有倒地状态。教学和工业区沿用 Manny 和 ABP_Unarmed。角色资产清单见 Source/Asset_Inventory.json。

AWiraHUD 将有视线的 ScanPoint 投影到屏幕，显示聚焦框、核实进度、故障及维修目标。其他信号只画小标记，UWiraGamePanel 保留设备与电力进度。R 切换调查，准星聚焦触发自动分析。设备的检查要求、反馈内容和关联标识来自 FWiraCaseFile。谜题房间沿用 RoomHUD，增加 LMB / E 上下文提示。

## 调查模式

UWiraDetectiveComponent 管理 UPostProcessComponent 的蓝青色调与渐变。M_WiraInvestigation 位于 /Game/Wira/Campaign/。FirstStencil 默认 221，四种状态依次对应证据、技术、嫌疑人与已核实。已有自定义深度用途的组件会被排除。bUseOutlines 控制轮廓，FilterStrength 控制全屏效果。任务灯组仍由 AWiraGameMode::ApplyBanks 维护。

默认采样间隔 0.07 秒，视觉渐变 0.28 秒。常规目标检测范围 1150 cm，各设备可在 File 配置距离和注视时长。声效复用 sfx_ui_navigate、sfx_ui_hover、sfx_ui_click 与 File.ScanSound，音量参数为 CueVolume。实际可辨识程度需要在目标 PC 听测。
