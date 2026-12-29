# Wira • The Broken Code ｜ 关卡设计资料包

**全息控制台**　[按谜题查看实拍及线索板](Screenshots/Boards.md) · [操作、测试与已知限制](WIRA_HOLO_QA.md)。房内瞄准后用 LMB 或 E，H 查看右墙，Q 返回。Lab 是独立验证。Before_ 只记录原版外观，所在基准流程后来失败，不能用作通关证明。

**实拍对照**　[维修前后](Screenshots/Repairs.md) · [按设备查看扫描与入口动画](Screenshots/Sequences.md)。时间取自 UE 日志或原始截图文件，两种来源分别注明。

**现场调查版本**　先读 WIRA_INFRA_QA.md，再读 WIRA_CHAMBER_QA.md 和 LEVEL3_ENVIRONMENT_AND_PUZZLE_INTEGRATION.md。BayFault、BayFixed、BayWide 为临时比较相机，BayPanel、BayHint、BayMotion、BaySuccess、BayRestored 为游戏内玩家视角。末尾的房号 0–5 对应下方清单中的枚举，Hint 的第二个数字 0 表示待机，1–3 表示 H 档位。两帧间隔来自实际运行，未合成动画。Source/Chamber_Meshes.json 记录原创模型尺寸与三角面，不含网格本体。

导出于 {{time}}，本地版本 {{version}}。这份资料用于分析现有 PC 战役。不要把 Source 覆盖到工程中。

**调查系统**　从 WIRA_DETECTIVE_QA.md 和 05 开始。06 列出输入、状态与事件，07 说明视觉和声音。各关 Maps/*/Investigation.json 中的 file 来自 FWiraCaseFile，含核验条件、调查内容和关联标识。Gateway、Station 与 Codex ID 反映 PIE 运行时引用。D1 等是图内编号，跨会话使用 EvidenceID。Editor、PIE 和游戏会话的临时 Actor 名称可能不同。

**关卡设计**　对照 09 的空间分析和关卡目录的 Annotated_Map.png、Top_View.jpg、NavMesh_View.jpg、Gameplay_Actors.csv。03 与 04 列出规则。新任务参照 LEVEL3_DETECTIVE_MODE_INTEGRATION.md。用地图路径、Actor 名称、坐标、触发条件和验收标准写任务，避免依据图片猜测入口。

## 建议提供给下一次 ChatGPT 的任务

> 以 09 和 Maps 为依据，优先为 Main、Lvl2 各提出两个不重写机制的任务编排方案。每个方案给出进场动机、调查线索、逮捕与证据的联系、返回路线、失败恢复和可测试的验收条件。不要把 U1、U2 当成已有任务。列出路线距离、依赖、需要现场验证的碰撞点。优先复用现有六个房间和三件收集门槛。

## 证据分层

| 标签 | 含义 |
|---|---|
| Editor | 独立 UE 进程读取落盘地图。未保存修改、未加载的分区和 Play 时生成内容不在此层 |
| PIE | 临时会话启动后取得的运行时快照。敌人会移动，动态名称可能随会话变化 |
| C++ / {{run}} | 成功路线中的出生事件、终端位置和部分玩家轨迹。测试事件摘要见 Test_Evidence.json |
| 推断 | AABB、类别、AI 路径及距离分析。不能代替玩家穿行或视线测试 |
| 建议 | 新任务构想。本次没有实施 |

## 文件和单位

- 每关 Map_Bounds.json 给出包含天空的原始总范围、环境范围、任务房和玩家样本。XYZ 以 cm 计，100 UU = 1 m。世界 +Z 向上。图上 +X 向上、+Y 向右，不预设地理北。旋转为 Pitch、Yaw、Roll 度。包围盒是世界轴对齐范围，可能包含文字或组件。
- Gameplay_Actors.csv 和同名 JSON 记录任务角色、锚点、引用链、触发器及碰撞。未观测字段为空。敌人出生事件和采样快照指同一批嫌疑人，不能相加。E1 等是嫌疑人，键盘 E 是交互。D 为调查设备。WalkState1 和 WalkState2 是各关固定 QA 镜头，尾数是解谜数量。P 为入口，C 为奖励，X 为出口，S 为实际起点，S0 为未选用的原始起点。
- Environment_Layout.json 分离场景静态网格并汇总小装饰。框不等于碰撞体。Navigation_Samples.json 的街道查询间距为 100 cm，按 Z=75、查询半径 (18,18,170) cm 投影，接受 XY 偏差各不超过 20 cm 的点，向它请求起点到目标的完整路径。未命中不等于玩家不可达。每个命中网格粗算 1 m²。
- Top_View、Bird_Eye_View、Side_View、Route_* 通过 UE SceneCapture2D 采集。俯视与侧视关闭了光照和雾，拍摄参数见 View_Reference.json。Screenshots 下的游戏截图保留照明和 HUD，来源日志与原始文件名见 Screenshots/Index.json。WalkState2_0 至 WalkState2_3 是工业区正常视图，CasePower2_0 至 CasePower2_3 是对应状态的调查视图，编号为已解决的系统数。
- Annotated_Map.png 与 NavMesh_View.jpg 为坐标重绘，不是引擎截图。网格位置可用比例尺复核，密集标签用引线错开。橙色仅表示从该起点没有查到完整路径。白点是已记录玩家位置。跨越房间的移动不插值。
- Test_Evidence.json 是筛选后的本地证据。Source 下为代码与脱敏配置快照、类表及资产索引。10 说明版本差异与重导方法。
