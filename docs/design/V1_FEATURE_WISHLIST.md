# WEFTFORGE 1.0 版功能清单（Gemini 建议 / 所有者转达）

状态：RECEIVED_HOLD_GPT
登记：2026-12-17
所有者指示：先接收登记，等所有者与 Gemini 全部发完后统一送 GPT 审，不单独问 GPT。

## 1. 光影与画质渲染管线

- 局部实时反射：SSR / 平面反射（Planar Reflection）——湿润地面、水洼精确倒影
- 现代后处理套件：ACES/Filmic 色调映射、Bloom、SSAO/GTAO、自动曝光、DOF
- 级联阴影贴图 CSM + 软阴影过滤 PCF/PCSS（500m 场景）
- 体积云 + 体积雾 + God Rays（丁达尔光束）
- 实时全局光照 GI + 硬件光线追踪

## 2. 自然生态与程序化内容生成（PCG）

- 植被风场着色器 + 次表面散射 SSS
- 程序化样条线（Spline）道路生成、地形雕刻工具、悬链线电缆生成、程序化 PBR 纹理混合

## 3. 3D 物理与动态导航

- 完整 3D 刚体 + 复杂网格碰撞（Mesh Collider）、布料模拟、3D 载具动力学
- 动态导航网格 Dynamic NavMesh 烘焙

## 4. AI 操纵接口与硬件底层工程化

- 零拷贝共享内存帧管道（Shared Memory Frame Pipe）——外部视觉 AI 低延迟图像流
- 场景语义图 Scene Graph / Semantic API——物体名称/坐标/距离/可交互状态结构化查询
- 真 GPU 驱动验证、着色器缓存 Pipeline Cache、超分 FSR/DLSS
- 通用外部模型格式完整导入：glTF 2.0 / FBX（骨骼动画、多材质、灯光预设）

## 5. Agent Runtime Bridge（感知-动作闭环接口）

状态：RECEIVED_HOLD_GPT
登记：2026-12-17（Gemini 建议 / 所有者转达，等全部发完统一送 GPT 审）

现状与卡点：规划 Lab 已有 MCP / Skill / Direct 三通道规范，但主引擎运行时尚缺暴露给外部大模型操纵的低延迟观察与控制端点。建议在核心运行时尽早暴露极简本地 IPC / MCP 桥接层，含三个基础原语：

- Observation（观察）：导出当前相机视角缩略图帧 + 场景内带标签实体的世界坐标与距离列表（无需光追，纯 ECS 组件查询）
- Action（动作）：接收高层语义指令（如 `WalkTo(target)`、`LookAt(pos)`、`SetClockTime(18:30)`），直接驱动已交付的 full3d 角色状态机与多时钟系统
- Determinism Hook（确定性钩子）：复用 ESC 暂停契约（冻结物理/计时/逻辑），AI 思考下一步动作时世界完全静止，思考完毕再步进指定帧数；对慢速软件渲染下的 AI 调试尤其关键

## 6. 骨骼权重归一化债务与脚部 IK

状态：RECEIVED_HOLD_GPT
登记：2026-12-17（Gemini 建议 / 所有者转达，等全部发完统一送 GPT 审）

现状与卡点：皮肤系统「权重归一化债务 OPEN」（`WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001`），动画系统缺 IK（反向动力学）。AI 操纵的 3D 角色在坡道或起伏路面行走时，无权重归一化与脚部 IK 易出现网格撕裂或踩空/陷地。

- 优先清偿骨骼权重归一化债务：在 glTF 导入或 GPU 蒙皮着色器前置预处理中强制归一化顶点权重（角色出镜前完成）
- 脚部 IK：暂未开发，登记为缺失项
- 规避方案：脚部 IK 未就绪期间，场景采用平直路面规避地形起伏穿帮

## 7. audio-lab (separate, not included) 配乐（梦核场景）

状态：RECEIVED_HOLD_GPT
登记：2026-12-17（Gemini 建议 / 所有者转达，等全部发完统一送 GPT 审）

5 天场景任务执行期间，同时启动已建好的 audio-lab (separate, not included) 为成片配乐：

- 利用 Song Brief 制度与 FluidSynth 128 音色，生成 60–80 BPM、大混响（Reverb）的电钢琴（Electric Piano）+ 温暖合成器铺底（Warm Pad）微醺环境音乐（Ambient / Vaporwave）
- 导出后经 miniaudio 后端接入 Sequencer-Capture 渲染的 1080p 夕阳电线杆公路视频
- 目标：视觉阈值空间（M8 天空海洋 + 硬表面公路）+ 听觉怀旧延迟混响（audio-lab (separate, not included)），无实时光追下梦核氛围感拉满

### 7.1 钻石沙滩场景单独配乐（所有者追加，2026-12-17）

状态：RECEIVED_HOLD_GPT
登记：2026-12-17（所有者指令，与 §7 同批统一送 GPT 审）

- 冰岛钻石沙滩场景（见 SCENE_PRESELECT.md §6）单独配乐，与公路场景配乐不同，不复用同一曲
- 标准高于公路场景配乐：冰冷通透质感贴合黑沙冰块画面，编曲/混音/混响按更高规格打磨
- 同样经 audio-lab (separate, not included)（Song Brief + FluidSynth）制作、miniaudio 接入 Sequencer-Capture 成片

## 8. 渲染工程化与调试闭环（Gemini 建议 / 所有者转达，2026-12-17）

状态：RECEIVED_HOLD_GPT
登记：2026-12-17（等所有者与 Gemini 全部发完统一送 GPT 审）

### 8.1 真 GPU 切换时异步管线编译与着色器预热（PSO Cache）

- 隐患：llvmpipe 软件渲染下不明显；切真 GPU 后 Vulkan 首次遇到新材质变体/渲染状态组合时实时编译 VkPipeline，画面瞬间卡死数百毫秒（Shader Stutter）
- 建议：提前将 VkPipelineCache 磁盘序列化 + 后台多线程异步编译队列（Async Pipeline Compilation）纳入渲染管线规范，真 GPU 就绪即可享丝滑首帧

### 8.2 多线程任务图（Render Graph / Frame Graph）与资源屏障自动化

- 隐患：ICD 隔离门禁与唯一 vkCreateDevice 调用点工程纪律好；但真 GPU 上加后处理（Bloom/ACES）、CSM、SSR、体积雾后，手动管理 VkImageMemoryBarrier 与同步信号量易竞态死锁/画面闪烁
- 建议：若渲染循环仍为硬编码 Pass 顺序，尽早抽象轻量级 Frame Graph，自动推导显存生命周期与同步屏障，图形特性像积木一样插拔

### 8.3 RUNTIME7 与多模板/多 Lab 并发热重载（Hot-Reload）闭环

- 隐患：7 设计模板 + 十余规划 Lab（Workshop 启动 + IPC），外部 Lab 改一处 PBR 参数/音频混音/着色器若需重启引擎重载 500m Chunk，调试成本指数级上升
- 建议：资源管理器建立基于文件哈希或 IPC 通知的零停机热重载通道（Shader、PBR 贴图、glTF 网格、音频流、配置表运行时原地替换），保留确定性状态台账记录

### 8.4 AI 操纵确定性回放调试器（Deterministic Replay & Time-Travel）

- 隐患：确定性基础硬（384 帧 14/14 零差异、SIGKILL 恢复、双次运行零差异），但外部 AI 复杂 3D 操纵时（如第 1500 帧卡角落/诡异动作）仅看最终日志难定位
- 建议：输入录制 + 多时钟系统 + 确定性存档打通为轻量时间轴回放器——记录每帧 AI 动作指令（Input Stream），进度条拖回任意帧查看当时画面、状态机节点与寻路路径

### 8.5 Model Forge 自动退化与代理碰撞体生成（Auto-Collider & Impostor）

- 隐患：Model Forge 已有 18 条拓扑/LOD 规则，但外部 AI 批量生成/导入模型面数复杂，不适合直接做 3D 物理碰撞
- 建议：验证流水线末端加凸包分解（Convex Decomposition，如 V-HACD），模型入库自动附带低面数物理碰撞体；未来接 3D 物理与载具系统时模型天然自带精准碰撞，无需人工二次加工
