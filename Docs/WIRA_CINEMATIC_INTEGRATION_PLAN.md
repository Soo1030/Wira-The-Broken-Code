# 七段剧情的接入计划

2026-12-28 · 设计记录。当前版本没有新增 MP4、MediaPlayer 或阻塞剧情的等待逻辑。

|事件|未来在共享任务层观察的节点|处理重入|
|---|---|---|
|Opening|L_MainMenu 首次准备完成|返回菜单时允许跳过|
|Tutorial Briefing|StartFromMenu 确认开始后|Retry 不重复|
|Level 1 Intro|TrainingPortal 验证通过，Main 加载完毕|按本轮章节记录|
|Level 1 to Level 2|Main 结果页确认 NEXT LEVEL|Continue Exploring 不触发|
|Level 2 to Level 3|Lvl2 结果页确认 NEXT LEVEL|同上|
|Final Encounter|CanStartFinale 通过并接受部署|重试 Boss 不重复|
|Ending|CampaignWon 首次成立|返回结果页，保留 MAIN MENU|

等文件交付后，在同一任务事件上选择 PC 或 VR 显示层。PC 用全屏 UMG，VR 用稳定的世界空间电影屏，保留 HMD 跟踪、空间参照和舒适视距。提供字幕、音量和清晰的 Skip 控件。播放时只暂停游戏输入，释放抓取、射击和菜单指针，防止按住 Skip 导致下一帧误射。

在 GameInstance 中按本轮和事件去重。自然结束、跳过、打开失败、解码失败、超时均进入同一幂等收尾函数。未交付文件直接继续原路径。换图前解除回调，完成后按原菜单或游戏上下文恢复输入和音量。沿用当前任务检查与保存格式。测试断档、重试、切换地图和返回菜单，再在目标 Quest 验证双眼画面与解码预算。
