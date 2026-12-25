# Shuttleforge 1.0 统一送审材料（草案成册）

状态：**RECEIVED_HOLD_GPT / DRAFT_COMPILED_PENDING_OWNER_COMPLETION**
成册：2026-12-18（主聊裁决：接受 GPT B256 裁决，终止重复证据扫描工作流，
B257 不派；引擎线转新方向，本册为方向 1 的已有部分成册）
送审条件：**等所有者与 Gemini 全部发完后统一送 GPT 审**；所有者说发完即送，
未发完前本册只登记待补，不单独问 GPT（所有者 2026-12-17 指示）。

来源文件（原文为准，本册为汇总索引，不改写原文口径）：

- `docs/design/V1_FEATURE_WISHLIST.md`（§1–§8，RECEIVED_HOLD_GPT）
- `docs/design/SCENE_PRESELECT.md`（预选登记 + §5 Gemini 公路场景 + §6 钻石沙滩）
- `docs/design/VEHICLE_SYSTEM_PROPOSAL.md`（PROPOSED，测试 V1–V10）

## 0. 已单独通知 GPT 的例外事项（不在本册重复送审）

以下两项已按所有者指示先行通知 GPT 并取得回复，本册仅登记备查：

1. **改名**：引擎由 WEFTFORGE 改名为 **Shuttleforge**（2026-12-17 所有者定，
原名已被 Rust 体素引擎占用；Shuttleforge 未查到引擎/软件重名）。
GPT 已于 2026-12-17 16:28 确认。历史报告保留 WEFTFORGE 原名不改写；
仓库/目录改名尚未执行。
2. **Morrow 分支**：所有者计划以 Morrow 为大脑、基于本引擎做极高品质游戏的
分支系列，Morrow 需被精确教授全部工作；所有者同时声明 Morrow 可能不继续、
此事可能不发生。GPT 2026-12-17 16:37 回复：独立未定潜在分支，
不预写路线图、不派任务。本册不为 Morrow 分支预设任何 1.0 范围。

## 1. 送审基线（现状口径，送审时须复核更新）

- 里程碑 6/10，M0–M6 PASS/CLOSED；M7 Core Framework PASS/CLOSED，
Template Delivery Gate OPEN，carrier DELIVERED 0/4，
四切片 DELIVERED 4/4、七模板单元 DELIVERED 7/7（单元级），
模板整体 VERIFIED 0/7 / DELIVERED 0/7，READY NONE。
- M8 天空海洋合并主线 ACCEPTED（非正式 PASS），C1–C4 冻结 1.0.0、
LUT-BR-1.0.0 冻结、C5 整体 OPEN/BLOCKED、C6 Linux VERIFIED / Windows 未覆盖。
- M9 Photo Mode 最小闭环 ACCEPTED；M10+ Sequencer 软件口径阶段验收。
- 正式资产 0/4、音频交付 0（仓库音频 0，miniaudio D6 未准入）；
无资产库（仅 DamagedHelmet 样例），程序化/手搓口径。
- 真实 GPU **NOT_VERIFIED**：Ubuntu 无 /dev/dri（llvmpipe 软件渲染）、
VMsever SVGA 3D 仅 VIRTUAL_GPU_SMOKE（GPT PARTIAL，2026-12-17）、
windows-test-host 无 GPU、所有者主机 Iris Xe 路线已被所有者否决。
- OV-11 治理契约 REGISTERED_OPEN / NOT_FROZEN / NOT_EFFECTIVE，闭合 1/4；
GPT B256 裁决终止重复证据扫描，B257 暂不批准——本册送审不重启该工作流，
不请求 EC3/EC5 核销或 OV-11 冻结。
- 零预算硬约束：钱包约 ¥20，无信用卡（国内银联储蓄卡，Visa 无法交易）；
不提付费云 GPU。所有 1.0 事项须在零预算/免费额度/本地资源内排期。

## 2. 1.0 功能愿望清单（全部章节，原文 §1–§8）

所有者口径（2026-12-17 16:35）：「1.0 本来工期就爆炸了，还差那点吗？」——
全量纳入、不预先裁剪；必做/延期与实施顺序请 GPT 在统一送审时裁决排序，
不由执行方自行删项。

### §1 光影与画质渲染管线

- 局部实时反射：SSR / 平面反射（Planar Reflection）——湿润地面、水洼精确倒影
- 现代后处理套件：ACES/Filmic 色调映射、Bloom、SSAO/GTAO、自动曝光、DOF
- 级联阴影贴图 CSM + 软阴影过滤 PCF/PCSS（500m 场景）
- 体积云 + 体积雾 + God Rays（丁达尔光束）
- 实时全局光照 GI + 硬件光线追踪

现状注记：M8 大气散射已有，距离雾为现行雾效；无实时 GI/光追/体积雾，
真 GPU 帧率未验证——以上均为 1.0 待建项，不得按已实现口径送审。

### §2 自然生态与程序化内容生成（PCG）

- 植被风场着色器 + 次表面散射 SSS
- 程序化样条线（Spline）道路生成、地形雕刻工具、悬链线电缆生成、
程序化 PBR 纹理混合

现状注记：程序化地形可做；植被实例化基础风场着色器未完成，近景植被为短板。

### §3 3D 物理与动态导航

- 完整 3D 刚体 + 复杂网格碰撞（Mesh Collider）、布料模拟、3D 载具动力学
- 动态导航网格 Dynamic NavMesh 烘焙

### §4 AI 操纵接口与硬件底层工程化

- 零拷贝共享内存帧管道（Shared Memory Frame Pipe）——外部视觉 AI 低延迟图像流
- 场景语义图 Scene Graph / Semantic API——物体名称/坐标/距离/可交互状态结构化查询
- 真 GPU 驱动验证、着色器缓存 Pipeline Cache、超分 FSR/DLSS
- 通用外部模型格式完整导入：glTF 2.0 / FBX（骨骼动画、多材质、灯光预设）

### §5 Agent Runtime Bridge（感知-动作闭环接口）

主引擎运行时暴露极简本地 IPC / MCP 桥接层，三个基础原语：

- Observation（观察）：当前相机视角缩略图帧 + 场景内带标签实体的世界坐标与
距离列表（纯 ECS 组件查询，无需光追）
- Action（动作）：高层语义指令（如 `WalkTo(target)`、`LookAt(pos)`、
`SetClockTime(18:30)`），驱动 full3d 角色状态机与多时钟系统
- Determinism Hook（确定性钩子）：复用 ESC 暂停契约冻结物理/计时/逻辑，
AI 思考时世界静止，思考完毕步进指定帧数

### §6 骨骼权重归一化债务与脚部 IK

- 优先清偿 `WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001`（OPEN，角色出镜前完成）：
glTF 导入或 GPU 蒙皮着色器前置预处理强制归一化顶点权重
- 脚部 IK：暂未开发，登记为缺失项
- 规避：脚部 IK 就绪前场景采用平直路面（海滩为 Gemini 示例、忽略；
所有者注「他现在有点人格分裂」）

### §7 audio-lab (separate, not included) 配乐（梦核公路场景）

- Song Brief 制度 + FluidSynth 128 音色，60–80 BPM、大混响电钢琴 +
温暖合成器铺底 Ambient / Vaporwave
- miniaudio 后端接入 Sequencer-Capture 渲染的 1080p 夕阳电线杆公路视频
- 目标：M8 天空海洋 + 硬表面公路视觉 + 怀旧延迟混响听觉，无实时光追梦核氛围

### §7.1 钻石沙滩场景单独配乐（所有者追加）

- 与公路场景不同曲、不复用；标准高于公路配乐
（冰冷通透质感贴合黑沙冰块，编曲/混音/混响更高规格）
- 同经 audio-lab (separate, not included)（Song Brief + FluidSynth）制作、miniaudio 接入成片
- 音乐交付须所有者试听点头（保留项），Muse 自听检查不替代所有者耳朵

### §8 渲染工程化与调试闭环

- §8.1 PSO Cache：VkPipelineCache 磁盘序列化 + 后台多线程异步管线编译，
防真 GPU 切换 Shader Stutter
- §8.2 Frame Graph：轻量级渲染图自动推导显存生命周期与同步屏障，
后处理/CSM/SSR/体积雾以 Pass 插拔
- §8.3 热重载闭环：文件哈希/IPC 通知零停机热重载（Shader、PBR 贴图、
glTF 网格、音频流、配置表），保留确定性状态台账
- §8.4 确定性回放调试器：输入录制 + 多时钟 + 确定性存档的时间轴回放，
拖回任意帧查看画面/状态机/寻路
- §8.5 Model Forge 自动碰撞体：凸包分解（V-HACD 类）入库自动附带
低面数物理碰撞体（现有 18 条拓扑/LOD 规则之后）

## 3. 载具系统（VEHICLE_SYSTEM_PROPOSAL，PROPOSED）

- 分层：VehicleCore（身份/状态/存档/上下车/输入路由，介质无关）
+ LandVehicle（沿用 racing 动力学）+ WaterVehicle（浮力采样/波浪响应）
+ AirVehicle（街机升力/推力/姿态）
- 基础：racing 切片 DELIVERED（B151，steps=240 speed=27.579）、
M7 ECS/状态机/版本化存档、持久化契约；缺口为水上/飞行、通用上下车、
载具相机契约、多载具存档身份
- 相机三模式（第三人称/座舱/自由拍照接 M9）+ 碰撞收缩；
轨迹录制为 Sequencer 样条（M10+ 运镜）
- 存档进版本化格式（magic+version+CRC32，未知版本显式拒绝）
- 测试 V1–V10（回归基线/地形贴合/浮力/飞行闭环/上下车/相机/存档/
三介质确定性分别登记/流式双路径/软件口径性能）
- 边界：正式 API 变更、介质优先级、飞行深度待 GPT 裁决；
载具完成不自动升级 carrier/模板 DELIVERED；真 GPU/手柄/真实水面 NOT_VERIFIED

## 4. 双场景（最高标准，引擎交付门之后）

共同口径：**最高标准**（所有者 2026-12-17 16:19）——阴影/反射/Bloom/
大气雾效等画面要素拉满，不保守降格；与工期冲突时保画面要素完整、
压缩非视觉项，差距如实登记、不静默降格。真 GPU 实时性能 NOT_VERIFIED，
软件渲染出图为验收口径。制作顺序：引擎先做完（M7 交付门）→ 场景 →
短片 5–15 分钟（5 分钟可接受、15 分钟上限）。

已取消（不送审、不排期）：滨海城市全市/纽约城市模拟、滨海新区、滨海广场；
黑沙滩（Reynisfjara）与夏威夷 Punaluʻu 已否。预选备选（Wharariki Beach、
羚羊峡谷、乌尤尼、青池、白沙、棉花堡、茶卡）登记在 SCENE_PRESELECT §2，
非本批双场景，是否纳入请 GPT/所有者另行裁决。

### 4.1 场景一：500m 盐碱滩公路（Gemini 方案，APPROVED_DIRECTION / NOT_STARTED）

- 500m × 500m 湿润盐碱滩/浅水基底 + 对角线笔直湿润柏油公路
- 每 25m 水泥电线杆 + 悬链线垂坠电线；极简金属玻璃公交站 +
强自发光自动贩卖机（唯一自发光视觉锚点）；路基稀疏枯草剪影
- 太阳高度角约 5°，Rayleigh/Mie 粉紫+暖橘日落，距离雾柔化地平线
- 工期 5 天；Day 1 地形/公路白盒/日落大气/首张渲染测试图
- 配乐：§7（60–80 BPM 电钢琴 + Warm Pad，大混响）

### 4.2 场景二：冰岛钻石沙滩（APPROVED_DIRECTION / NOT_STARTED）

- 黑沙滩 + 散落冰块群，夕阳/黄昏，海浪边缘与湿沙反射，约 1 周量级
- 冰块真实感（所有者强调「一定要是冰，搞真一点」）：半透明 + SSS 近似
（内部蓝青、薄处更透）、折射率近似 1.31 + 边缘全反射、
湿润镜面高光与闪烁点、气泡/裂纹、不规则碎冰几何半埋黑沙/浅水
- 不得做成不透明白石头/塑料块；真折射/SSS 依赖 §1 管线落地，
此前近似实现、差距登记
- 配乐：§7.1 单独一曲、更高标准

## 5. 真实 GPU 验证路线（AMD 路线）

- 所有者 2026-12-17 16:35 定：真实 GPU 测试走 **Ubuntu 版 +
魔搭 ModelScope AMD GPU 额度**（「AMD 的雷霆超级显存 GPU，可以用那个来测」）；
AMD 额度 100h 在册。主机 Iris Xe 路线已否决，VM SVGA 冒烟不替代真 GPU。
- 魔搭 AMD 实例的 Vulkan/图形能力尚未实测——实例能否跑
Vulkan、驱动/ICD 形态、显存与性能口径均未核实，送审与排期不得预设可用；
须先做实例图形能力探针，再定 09 门（真 GPU/驱动质量+性能）验收方案。
- AMD 额度与 Morrow 等项目共用同一魔搭账户额度的协调口径
（不抢占、排期窗口），经主聊/所有者定，不自行占用。
- 09/10 门口径不变：09 真 GPU 不可软件替代、不可豁免；
10 正式资产/音频 + Win32 可见同样不可豁免。AMD 路线只解决 09 的
硬件入口，不自动关闭任何门禁。

## 6. 请 GPT 裁决的问题（统一送审时提出）

1. 1.0 全量清单（§1–§8 + 载具 + 双场景双配乐）的实施顺序与里程碑切分：
所有者全量纳入不裁剪，顺序/并行/依赖（尤其 §1 管线 → 场景冰块 SSS/折射、
§8.1/8.2 → 真 GPU 切换、§6 权重归一化 → 角色出镜）请 GPT 排。
2. 载具系统 PROPOSED 是否批准立项、介质优先级与正式 API 边界。
3. 双场景开工门槛：是否必须等 M7 交付门全关，还是允许与载体/模板
实际工作并行（Day 1 白盒先行）？
4. AMD GPU 路线探针方案与 09 门验收口径（实例能力未验证前提下）。
5. 零预算资产口径：无资产库、程序化/手搓为限，10 门正式资产/音频
在零预算下的可达标准与验收方式。
6. Agent Runtime Bridge（§5）与 Lab 家族 MCP/Skill/Direct 通道的关系：
引擎内桥与外部 Lab 通道的边界与先后。
7. 备选预选场景（Wharariki 等）是否纳入 1.0 或留作后续。

## 7. 待补清单（所有者/Gemini 未发完部分，送审前补齐）

- 所有者与 Gemini 后续 1.0 愿望条目（本册成册后新到条目逐条追加登记，
标注来源与日期，不并入已登记章节冒充原文）
- 所有者明确「发完」信号——收到后本册转正式送审版并更新 §1 基线数字
- 仓库/目录改名（WEFTFORGE → Shuttleforge）执行排期与兼容口径
- AMD 实例 Vulkan/图形能力探针结果（§5）
- AMD 额度跨项目协调口径（§5）
- 备选场景取舍（§4/§6.7）
- 短片 5 分钟版改编登记（现登记为 15 分钟《最后一束回声》路线，
5 分钟可接受口径未落成改编方案）
- 1.0 验收标准细化（画面/性能/交付各自判据，软件口径与真 GPU 口径分开）

## 8. 不变口径（送审不改变）

- 真实 GPU NOT_VERIFIED，直到 AMD 路线（或其它经批准真硬件）实测通过；
软件渲染/SVGA 冒烟永不报真 GPU 通过。
- carrier 0/4、template 0/7、READY NONE、资产 0/4、音频 0，
直到各自门禁证据齐备；切片/单元 DELIVERED 不向上传播。
- OV-11 REGISTERED_OPEN / NOT_FROZEN / NOT_EFFECTIVE；
重复证据扫描工作流已终止，不因本册重启。
- 零删除、历史报告不改写、阈值不放宽抹红、冻结资产（LUT-BR-1.0.0 等）
不改同版本。
- 所有者保留：花钱/公开发布/凭据/删文件>20/许可证可见性/试听裁决。
