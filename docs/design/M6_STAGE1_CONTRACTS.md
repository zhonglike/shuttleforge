# M6 阶段① 公共契约（资产地基 + RHI 扩展 + 帧图）

状态：IMPLEMENTED（Linux/lavapipe 功能验证见
`tests/test_m6_stage1.cpp`）；GPU 性能 NOT VERIFIED（VM 无
GPU，lavapipe 仅功能证据）。依据：WF-M6-KICKOFF-REVIEW-001
阶段①「资产地基 + 公共契约」与
`docs/design/M6_REALITY_DESIGN_DRAFT.md` P0 地基期。

## 1. 资产地基（`include/weftforge/assets/asset_foundation.h`）

- **身份**：内容寻址 `AssetId` = SHA-256（规范源字节）+
  `AssetKind` + cook 版本；与物理 cook 共用寻址原则、
  独立命名空间。身份由内容派生，永不由路径派生。
- **元数据 schema**：来源路径、许可证 id、生成方式
  （Authored/Imported/Procedural/AiGenerated）、AI 生成
  标记与商用隔离登记位（Q8：P0 预留，避免后期迁移）、
  依赖列表、预算占用字节、格式版本。
- **导入校验门**：staging（哈希定身份）→
  `validate_and_register`（具名拒绝：未知许可证、
  AI 生成缺标记、未解析依赖、自依赖、预算超限、同 id
  元数据冲突）→ 注册。无绕过路径；拒绝不改变注册表。
- **依赖图**：确定性拓扑 cook 序（依赖先于被依赖，同级
  按内容哈希序）；增量重 cook 集 = 变更资产 + 传递依赖
  者（cook 序）；环以具名错误拒绝。
- **预算**：注册时累计预算占用，超上限具名拒绝
  （AllocationFailed）——Cook 前移清单（HF-LOW-07）的
  预算元数据落点。
- **许可证登记**：`register_license`（商用/署名/再分发
  条款）；`commercial_exclusions()` 列出商用构建须排除的
  资产（隔离位或许可证无商用权）。
- **版本迁移**：`MigrationChain` 单步迁移链（v→v+1），
  缺步具名 Unavailable、禁止降级、整链成功才产出（无
  半迁移资产）。

## 2. RHI 扩展（`include/weftforge/rhi/rhi.h`）

- **能力面** `DeviceCapabilities`：compute、storage_image、
  storage_buffer、indirect_draw、multi_draw_indirect、
  ray_tracing / acceleration_structure（**仅扩展存在性
  探测**，不实现 RT 路径）、compute 工作组上限、subgroup
  大小。能力为 false 时调用点以 Unavailable 具名降级，
  禁止静默替代。
- **Compute**：`ComputePipelineDesc` +
  `create_compute_pipeline`（descriptor 集与图形管线共用
  句柄空间）；`bind_compute_pipeline` / `dispatch`；
  push constants 走 COMPUTE stage。
- **Storage**：`ImageUsage::Storage`、`ImageLayout::General`、
  `DescriptorType::StorageBuffer/StorageImage`（显式命名，
  默认推断保持 M6 前语义）；descriptor 池含 storage 类型。
- **间接绘制**：`BufferUsage::Indirect` +
  `draw_indirect` / `draw_indexed_indirect`（参数布局与
  Vulkan indirect 命令结构一致）。
- 阶段位 `kStageCompute`。

## 3. 帧图地基（`include/weftforge/render/frame_graph.h`）

- Pass 声明读/写资源与所需布局；`compile()` 校验
  （未声明资源、无生产者的非外部读、环——全部具名
  错误）并派生**确定性执行序**（拓扑序、声明序破平）
  与逐 pass 布局转换 barrier。
- `execute()` 先全量校验 barrier 资源绑定，再逐 pass
  发 barrier + 回调。帧图为纯呈现编排：不触碰世界
  状态（不变量：档位/pass 只改呈现成本）。

## 4. 不变量映射（裁决七条，本阶段相关项）

- 呈现不改世界状态：帧图只读消费、资产注册不写世界；
  物理确定性路径零改动（TD-04I 的 cook 输出逐位等价由
  共享规范化保证，cook 版本 1→2 经 S24 复核）。
- 具名失败：校验门、能力降级、帧图编译错误全部具名，
  无静默替代。
- 证据分层：lavapipe 功能验证 ≠ GPU 性能结论；
  L1 低配与 Windows 崩溃恢复继续 NOT VERIFIED 单列。

## 5. 后续阶段消费面

- 阶段② L0–L4 框架消费 `DeviceCapabilities` 做档位
  能力门控；阶段③ Forward+ 消费帧图 + compute 光照
  分簇 + 间接绘制；阶段④ 时序接口消费帧图的 pass
  编排与布局契约；阶段⑤ LIGHT FX 消费帧图与资产
  元数据（光效资产登记）。资产 cook（纹理压缩/mip/
  材质烘焙）与流送地基随 P3/VT 落地，本阶段只定
  身份/元数据/依赖/校验契约。
