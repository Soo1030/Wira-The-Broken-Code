# XR 画质、性能与部署条件

2026-12-28 · UE 5.7.4。设备型号、实际刷新率、双眼 GPU 时间、温度、功耗与长时掉帧均未测。72 Hz 每帧约 13.89 ms，90 Hz 每帧约 11.11 ms。此处仅用作预算。

## 已配置的路径

|项目|当前处理|下一轮设备检查|
|---|---|---|
|Windows PC|沿用 Config/DefaultEngine.ini，动态 GI、反射方法、Virtual Shadow Maps、Ray Tracing、Motion Blur、Bloom 原来就关闭。保留 Windows 用户设置|用原关卡路线复测 Main 的 CPU、GPU 峰值|
|Windows PCVR|Launch_Wira_VR.cmd 追加 -vr -WiraVR。会话内关闭运动模糊、景深、SSR、体积雾、动态阴影、AO、Bloom 和镜头特效。共享 Windows shader，未全局启用 Instanced Stereo|先核对 OpenXR Runtime 和真实双眼渲染，再验证实际像素密度、帧时间和 GPU 余量|
|Android|Config/Android/AndroidEngine.ini 请求 arm64、Vulkan、Mobile Forward、LDR、2x MSAA、Mobile Multi-View。关闭 Nanite、SSR、景深与体积雾，限制阴影级联与分辨率。AndroidGame.ini 请求启动 VR|编译 mobile shaders，检查实际设备是否采用 multiview，验证眼适应、淡入淡出、灯光和移动端材质|
|HUD|VR 跳过 PC Canvas 和屏幕扫描滤镜。手腕文字约 11 Hz 更新，房间 WidgetComponent 使用 0.05 s 重绘间隔。移动与追踪仍按帧更新|双眼检查字体边缘、射线、菜单面板、提示动画与遮挡。关注透明叠加和 Render Target 成本|
|场景与修复|保留原灯光组和现场恢复逻辑，工业区与高塔的任务工作灯不投影。保留原动画、角色、世界空间预警与 Paragon Cascade 特效|主街透明窗户、粒子 overdraw、密集动态灯、LOD、蒙皮与材质指令是重点。部分导入网格已有 Nanite 与透明材质警告。需复核 Android 的 fallback mesh、移动灯数及 shader permutation|
|资源|不重新压缩共享 PC 纹理。Android 打包目标为 ASTC。左右手各 4 骨骼、7 个 Morph Target|用 stat streaming、stat RHI、stat unit、stat gpu 及设备工具监控纹理池、Draw Calls、内存、Morph 和峰值帧时。禁止根据 PC 单目帧率推算头显帧率|

固定建筑可以后续单独试验烘焙。可切换的灯光和谜题恢复保留动态响应。没有依据模拟帧率直接删减光源、流程或特效。

## 环境检查与修复顺序

1. 当前安装的 Engine/Config/BaseEngine.ini 要求 Android arm64 Development 的 Engine/Binaries/Android/UnrealGame.target。该文件缺失。Win64 下存在 Android Editor 模块。Saved/Logs/XRAndroidCheck.log 中 Turnkey 找不到可验证的平台或设备，即使 AutomationTool 进程返回 0 也不能算验证通过。
2. 未找到可用的 adb、sdkmanager、Android SDK/NDK 或匹配的 JAVA_HOME。已发现的 Java 8 与 Android Studio JBR 11 不符合本版要求。未检测到已连接的 Quest 或 Windows ActiveRuntime。没有自动安装软件、切换系统 Runtime、接受许可证或写入设备。
3. Epic Games Launcher > Unreal Engine > Library > UE 5.7.4 旁下拉菜单 > Options > Target Platforms，勾选 Android 后 Apply。确认上述 target 文件已安装。
4. 按 [Epic UE 5.7 Android Requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/android-development-requirements-for-unreal-engine?application_version=5.7) 准备 Android Studio Koala 2024.1.2 Patch 1、Android SDK Platform 35、Build-Tools 35.0.1、Platform-Tools、Command-line Tools、NDK r27c（27.2.12479018）、OpenJDK 21.0.3。本机 Android_SDK.json 同时列出 android-34 和 CMake 3.22.1，保留对应附加组件。由使用者阅读并接受所需许可。
5. Editor > Edit > Project Settings > Platforms > Android SDK 核对 SDK、NDK 和 JDK 路径。关闭 Editor 后，在项目根目录 PowerShell 执行下面的验证命令。需要看到 Android 平台明确显示有效。若仍无平台，请先复核 Launcher 安装项。

```powershell
& 'D:/EpicGames/UE_5.7/Engine/Build/BatchFiles/RunUAT.bat' Turnkey -command=VerifySdk -platform=Android -project=E:/Wira_Clean_Project/Wira.uproject -unattended -nop4
```

6. 按 [Meta OpenXR Mobile](https://developers.meta.com/vr/documentation/native/android/mobile-intro/) 复核实际头显、系统、输入 profile 和开发者模式。连接 USB 后在头显内授权 USB debugging。用 adb devices -l 确认正确设备显示 device。PCVR 另需在对应 Link 软件中将兼容的 OpenXR Runtime 设为当前 Runtime，先进入 Link，再运行 Windows 启动脚本。
7. 在 PC 构建已结束且 SDK 验证通过后，才执行 Android Development 打包。下方是待执行命令。当前没有 APK。

```powershell
& 'D:/EpicGames/UE_5.7/Engine/Build/BatchFiles/RunUAT.bat' BuildCookRun -project=E:/Wira_Clean_Project/Wira.uproject -installed -platform=Android -cookflavor=ASTC -clientconfig=Development -build -cook -stage -pak -package -archive -archivedirectory=E:/Wira_Clean_Project/Saved/Wira_VR_Standalone -nop4 -unattended -utf8output
```

8. 核对 AndroidManifest、arm64、OpenXR loader、控制器和实际包名。若有外置 OBB 或额外数据，保留整套归档。先查看生成的 Install_*.bat 中是否有卸载或清理旧存档的行为，有存档时先备份再决定是否执行。单 APK 且设备已授权时，可在产物目录用 adb -s 设备序号 install -r .\实际文件名.apk。若存在 OBB，请按生成脚本中的包名和目标目录同步。不要仅拷贝 APK。
9. 断开 Link，在头显应用库的 Unknown Sources 中启动。验证 OpenXR 会话、两只控制器、立体画面、左右手、场景交互、存档、温度和持续帧时间。通过后才可将状态更新为 Standalone 已安装并实测。

## 归档复核 · 2026-12-28

Windows Development，PC 日志 XRPC5，模拟日志 XRVR7。下表单位为估算的帧每秒，按 1.0 至 2.25 秒的相邻 WALK_POS 记录，使用帧编号增量除以经过时间，处理 1000 帧回绕。按区间报告中位数与最低区间均值。包含切图、自动截图及着色器准备开销，采样窗口外的停顿不进入下表。

|关卡|PC 区间数|PC 中位 / 最低|模拟区间数|模拟中位 / 最低|
|---|---:|---:|---:|---:|
|TutorialMap|57|59.96 / 37.61|84|59.95 / 37.04|
|Main|103|59.10 / 33.03|128|59.37 / 30.26|
|Lvl2|105|59.96 / 43.34|143|59.99 / 45.03|
|Lvl_FirstPerson 与 Boss|117|58.55 / 44.28|131|59.96 / 44.28|

1280 × 720，离屏，单目，t.MaxFPS 60，sg.ShadowQuality 0，-NoVSync，-NoHMD，-nosound。未使用正式 PCVR 启动器的整组画质覆盖。结果不能代表 PC 默认最高画质、立体渲染、GPU 时间、连续最低帧或任何 Quest 刷新率。仍需在 Main 重点记录 Unreal Insights、PSO 与贴图流送峰值。设备测试时关闭自动截图，另采样真实帧时间与温度。
