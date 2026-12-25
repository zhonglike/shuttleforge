# Metal 兼容设计（苹果渲染）

2026-12-25，所有者问「要不要兼容苹果那个渲染」。
**结论：要兼容，双轨路线。**

- **短期：MoltenVK**——Vulkan→Metal 转译层，现有 Vulkan
  路径（着色器代码生成、离屏探针、地形管线）不改代码
  先在 Mac/iOS 上跑起来，拿到第一份苹果实机证据。
- **长期：原生 Metal 后端**——RHI 抽象下新增后端，吃
  Metal 独有能力（argument buffer、tile shading、
  mesh shader、光追），性能与功耗上限更高。

本文件是设计与计划；已落地的代码在
`include/weftforge/render/metal_compat.h`（MSL 代码生成、
后端能力结构、像素格式映射、纹理烹饪计划），报告
`docs/reports/METAL_COMPAT_20261225.md`。
**未验证口径**：本 VM 无 Metal 编译器、无苹果 GPU；
MSL 只做了文本生成+结构校验，未经 Metal 工具链编译、
未在任何 Mac/iPhone 上运行。真实 GPU（任何厂商）
NOT_VERIFIED，carrier 0/4、template 0/7、READY NONE、
M7 交付门不变。

## 1. Metal 能力对照（公开文档常识，版本门槛待实机核）

下表版本门槛来自公开文档的一般知识，**标注「待核」**：
引入前须在所有者 Mac 上以 SDK 头文件/官方文档逐项核对，
不得直接当验收依据。

| 能力 | Metal 形态 | 大致门槛（待核） | 本引擎对应物 |
|---|---|---|---|
| Argument buffers | tier 1/2，资源打包进 buffer | macOS 10.13+/iOS 11+ 起，tier2 需较新 GPU | Vulkan descriptor set；Frame Graph 资源绑定 |
| Indirect command buffers | GPU 生成绘制命令 | macOS 10.14+/iOS 12+（待核） | Vulkan indirect draw；植被/实例剔除 |
| Mesh shaders | mesh/object 两阶段 | Apple silicon M3+/A17 世代起（待核） | 无对应（Vulkan mesh shader 同为可选）；植被/地形远景候选 |
| Ray tracing | MPS/原生 RT 管线，硬件加速 M3+/A17+（待核） | 软件 RT 旧设备可用但慢 | 无；反射/阴影增强候选，不进基线 |
| Tile shading / imageblocks | TBDR 架构独有 | Apple GPU 全系 | Forward+ 光源分簇可改 tile 内计算，功耗收益 |
| Function constants | 管线特化常量 | 全系 | Vulkan specialization constants |
| SIMD-group 操作 | simd_shuffle 等 | Apple GPU | compute 内归约（粒子/剔除） |
| 纹理压缩 | ASTC 主力，无 BC（Apple silicon） | ASTC 全系 Apple GPU | 见 §5 烹饪计划 |
| MSAA | 最高 4x（典型） | 全系 | 质量档 DRS/SSAA 兜底 |

关键差异（写后端时必须处理）：

- **NDC z 为 0..1**，与 Vulkan 一致，无 OpenGL 式
  -1..1 重映射；投影矩阵可共用。
- **帧缓冲/纹理行 0 在顶部**；UV 原点约定与 Vulkan
  图像布局的对应关系须逐资源核对。生成的 MSL 阴影
  UV 已显式写 y 翻转并标注待实机复核。
- **绑定模型**：Metal 每阶段独立 buffer/texture/sampler
  索引表（`[[buffer(n)]]` 等），无 descriptor set；
  argument buffer 是可选的打包层。代码生成的绑定计划
  已按此布局并做冲突校验。
- **uniform 布局**：MSL `float3` 在 constant 结构体中
  按 16 字节对齐（与 std140 类似但细节不同），宿主侧
  结构体须按 MSL 规则填充并加静态断言，实机核对。
- **着色器编译**：MSL 源码→`.metallib`（离线
  `xcrun metal`/`metallib` 或运行时编译）。分发形态
  优先离线预编译进包，运行时编译作开发兜底。
- **同步**：无 Vulkan 式显式 barrier/layout transition；
  hazard tracking 自动或手动（untracked resource），
  Frame Graph 的 barrier 计划在 Metal 后端映射为
  encoder 边界与 fence/event。
- **深度格式**：`Depth24Unorm_Stencil8` 仅 macOS；
  跨苹果系统统一用 `Depth32Float_Stencil8`
  （格式表已注明）。

## 2. 与现有系统的映射

| 现有系统 | MoltenVK 短期 | 原生 Metal 长期 |
|---|---|---|
| 着色器代码生成（GLSL 450） | 原样：glslang→SPIR-V→MoltenVK 内部转 MSL | 新增 MSL 生成器（本批已落文本层）：同一材质图双出 GLSL/MSL |
| Frame Graph 计划 | barrier/layout 原样下发，转译层处理 | pass→render encoder，alias 槽→heap/untracked 资源，barrier 计划降级为 encoder 边界 |
| RHI/管线状态数据层 | Vulkan 后端直用 | 新增 Metal 后端：管线状态→MTLRenderPipelineDescriptor，顶点布局→MTLVertexDescriptor |
| 资源管理/文件 IO | 不变 | 不变（平台无关） |
| 纹理资产 | 烹饪 ASTC（MoltenVK 下 Vulkan ASTC 格式可用，BC 不可用） | 同左 |
| 窗口/呈现 | CAMetalLayer + MoltenVK surface | CAMetalLayer + MTKView/自管 drawable |
| 输入/触屏 | 不变（规格已定） | 不变 |

## 3. MoltenVK 路线优劣

优点：

- 现有 Vulkan 代码零改动先行，苹果实机证据最快；
  着色器、管线、同步语义全部沿用已验证路径。
- 许可证 Apache-2.0，与项目分发不冲突（引入时仍须
  按依赖规矩登记：源/版本/SHA/许可证进
  `docs/DEPENDENCIES.md`，未登记未引入前**不写已支持**）。
- 跨 macOS/iOS/tvOS 同一份。

代价与风险：

- 转译层性能损耗与功耗（CPU 命令翻译、barrier 模拟）；
  TBDR 独有优化（tile shading）吃不到。
- Vulkan 特性子集：部分扩展缺失或模拟，geometry
  shader、transform feedback 等老特性受限（本引擎
  不依赖，引入时逐项核对特性表）。
- 能力是**交集**而非并集：BC 纹理在 Apple silicon
  上依然不存在，纹理必须烹饪 ASTC；MSAA/纹理尺寸
  上限是 Metal 的。`caps_moltenvk_on_apple_silicon()`
  已按交集建模。
- 多一层第三方依赖的版本跟随与 bug 面。

定位：**验证与早期分发通道**，不是终点。原生后端
立项后 MoltenVK 保留为对照/兜底。

## 4. 原生 Metal 后端工作量拆分（估算，待实机校准）

| 块 | 内容 | 前置 |
|---|---|---|
| B1 设备/队列/呈现 | MTLDevice 枚举、command queue、CAMetalLayer drawable、帧同步三缓冲 | 所有者 Mac 编译环境点头 |
| B2 资源 | buffer/texture/sampler 创建、heap、上传路径接资源管理器 | B1 |
| B3 管线 | MSL 离线编译管线、pipeline cache、顶点描述符、深度/混合状态映射 | MSL 生成器（已落文本层）+ 实机编译验证 |
| B4 Frame Graph 执行 | pass→encoder、alias 槽、附件 load/store action | B2/B3 |
| B5 绑定 | buffer/texture/sampler 索引表下发；argument buffer 二期 | B3 |
| B6 计算 | compute encoder、粒子/植被/高度场内核 MSL 版 | B3 |
| B7 能力探测 | feature family 查询回填 DeviceCaps，替换预设 | B1 |
| B8 验收 | 双场景锚点机位与 Vulkan/CPU 参考帧差异统计、帧时/功耗记录 | B4 |

每块以实机证据验收，不以编译通过冒充画面正确。

## 5. 纹理压缩多格式烹饪计划

一份源纹理按平台族各烹一份，资产管线校验每个出货
平台都有变体且格式在该平台 API 上可解析、压缩族被
设备能力支持（`validate_cook_plan` 已实现校验逻辑）：

| 平台族 | Albedo | Normal | Mask/Data | HDR |
|---|---|---|---|---|
| Apple（Metal/MoltenVK） | ASTC 6×6 sRGB | ASTC 4×4 | ASTC 6×6 | RGBA16Float |
| Windows/Linux 桌面 | BC7 sRGB（兜底 BC3） | BC5 RG | BC7 | RGBA16Float |
| Android | ASTC 6×6（兜底 ETC2 RGBA） | ASTC 4×4/ETC2 | ASTC/ETC2 | RGBA16Float |

待补（接 asset_pipeline 时）：ASTC/BC7 的 unorm 变体
条目（法线/数据纹理不该带 sRGB 标签，现计划以注释
明示占位）、mip 链完整性校验、块对齐尺寸校验、
烹饪工具选型与许可证登记（astcenc/BC7 编码器均为
第三方，引入前登记源/版本/SHA/许可证）。

## 6. 所有者 Mac 实机验证清单（需他点头才用他的机器）

不擅自使用所有者 Mac。点头后按序：

1. 环境：Xcode/命令行工具版本、Metal 编译器
   `xcrun metal --version` 记录；磁盘空间确认
   （Mac 磁盘曾近满，大下载先问）。
2. MSL 编译：本批证据 `.metal` 四文件离线编译为
   `.metallib`，警告/错误原文回仓；修生成器直至
   零错误（这是 MSL 文本层第一次真编译）。
3. 最小呈现：CAMetalLayer 三角形（MoltenVK 路径与
   原生路径各一），截图回仓，标注设备/系统版本。
4. 双场景锚点机位出图，与 CPU/Vulkan 参考帧做
   mean_abs_diff；阴影 UV 翻转、UV 原点、sRGB
   呈现逐项核对。
5. 能力回填：feature family、max texture、MSAA、
   ASTC/BC 支持实测值替换 `DeviceCaps` 预设。
6. 帧时记录：同场景 MoltenVK vs 原生（若已立项）
   对照，不外推其他机型。
7. iOS 真机同清单（触屏规格验收合并进行），
   模拟器不替代真机。

## 7. 口径

- 未引入 MoltenVK、未写原生后端前，对外只说
  「Metal 兼容设计+MSL 代码生成文本层已落，实机
  NOT_VERIFIED」，不说「已支持苹果渲染」。
- carrier 0/4、template 0/7、READY NONE、M7 交付门、
  真实 GPU NOT_VERIFIED 全部不变；本批不碰 M7。
