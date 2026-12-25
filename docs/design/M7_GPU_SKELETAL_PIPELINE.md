# M7 GPU 骨骼管线设计（B18-04）

- 状态：DESIGN（2026-12-13，M7 batch18）
- 依据：WF-M7-BATCH17-REVIEW-001（CPU 骨骼链局部
  VERIFIED；GPU Bone Buffer / Skinning Shader / 真实
  GPU 表现与性能 NOT VERIFIED）
- 边界：本文件只定布局、约定与验收标准，不含实现
  宣称。GPU 证据须真硬件；lavapipe/SwiftShader 只算
  功能/软件证据，不冒充 GPU VERIFIED。

## 1. CPU 参考路径（既有，VERIFIED 口径）

`include/weftforge/framework/animation.h`：Skeleton
（joint_names/parents）、Pose 采样/混合/crossfade、
SkinMesh（每顶点 ≤4 影响、权重校验）、Bind Pose
inverse-bind、CPU LBS 位置+法线、确定性重放。
GPU 路径以此为对照基准，不改 CPU 语义。

## 2. Bone Buffer 布局（拟定）

- 每角色一个 SSBO 段：`mat4 bone_matrices[MAX_JOINTS]`
  （列主序，与 CPU global joint matrix × inverse-bind
  的合成结果一致；合成在 CPU 完成，GPU 只做 LBS）。
- MAX_JOINTS 首版 128；超限具名拒绝，不截断。
- 每帧更新：仅 pose 变化角色重写其段；段分配走
  帧环形缓冲（frames-in-flight 份），避免写读竞争；
  角色卸载释放段并登记 generation，旧段引用失效
  具名拒绝（与皮肤切换 generation 计数同口径）。
- 对齐：mat4 64 B 对齐；段基址以 joint 数向上取整
  到 256 B（SSBO offset 对齐保守值，目标平台更严
  时取更严者并登记）。

## 3. Shader 输入输出约定（拟定）

- 顶点输入：position(vec3)、normal(vec3)、
  joints(uvec4)、weights(vec4)；weights 归一由
  CPU 校验保证（SkinMesh 既有校验），shader 不
  再归一；joints 越界（≥ joint_count）为数据错误，
  调试构建具名断言，发布构建钳制到 0 并计数。
- LBS：`p' = Σ w_i · (bone[j_i] · p)`，法线同式后
  归一；与 CPU `skin_mesh_cpu` 同公式同顺序。
- 皮肤切换只换材质/纹理绑定，不换 bone buffer；
  姿态保持由 CPU pose 不变保证（B17 已验）。

## 4. CPU/GPU 误差标准（拟定，验收前登记）

不要求逐位一致（浮点顺序/精度差异）。对照集：
bind pose、单关节 90°、混合姿势、极端权重
（单影响 1.0、四影响均分、近零权重）、128 关节
上限、皮肤切换前后同 pose。

- 位置误差：max |p_gpu − p_cpu| ≤ 1e-4 × 模型包围
  球半径（相对口径，登记半径）。
- 法线角度误差：max angle ≤ 0.5°。
- 权重和偏差：GPU 侧不重归一，输入偏差由 CPU
  校验拦截，不进对照。
- 任一超限即 FAIL，不放宽阈值；阈值变更须新裁决
  且在验收运行前登记。

## 5. 真硬件验收用例（拟定）

1. 对照集在真 GPU（登记厂商/型号/驱动/OS）跑
   compute 回读，与 CPU 参考逐项比误差（§4）。
2. 多角色（≥64）同帧更新 bone buffer，无串段、
   无闪烁（截图 + 回读抽查）。
3. 角色卸载/重建后段复用无旧姿态残留。
4. 帧时与上传字节数记录（测量口径，非承诺；
   环境全登记）。
5. 设备丢失/重建后 bone buffer 重建恢复。

## 6. 未决

- MAX_JOINTS 与段分配策略待真硬件数据后定版。
- 双四元数蒙皮不在首版范围（如需另行裁决）。
- GPU 实现排期待 B18 裁决；本设计不预判升格。

## 7. B21-03 原型二阶段登记（2026-12-13）

依据 WF-M7-BATCH20-REVIEW-001 B21-03：

- **ABI 固化 v1**：`kBoneBufferAbiVersion=1`，
  列主序 mat4 float32、MAX_JOINTS=128、段基址
  256 B 对齐、段大小 align_up(joints×64, 256)；
  `BoneBufferLayout` 描述符 + static_assert 固化于
  `gpu_skeletal.h`。改任一字段 = ABI 破坏，须升
  版本并同步 shader。
- **权重归一契约**（债务
  `WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001`）：
  CPU 准备（`normalize_skin_weights`：有限、≥0、
  正权重须有关节、和>0，具名拒绝不半提交；输出
  和=1），shader 原始加权和不重归一
  （`shaders/skinning.comp` +
  `skin_mesh_shader_sim_strict` 模拟同式，未准备
  输入按和因子偏离并计数）。batch20 偏差契约侧
  已解决；债务保持 OPEN 至 Shader 执行 + 真硬件
  证据（§5 用例未跑，GPU NOT VERIFIED）。
- **Shader 编译验证**：`shaders/skinning.comp`
  入构建（CMake WF_SHADER_SOURCES，
  glslangValidator -V 编译 SPIR-V 嵌入）；仅编译
  验证，未在 GPU 执行，不宣称 GPU 正确/性能。
- **段分配器**：first-fit 复用、generation 校验、
  不分裂不合并（carved 只增至容量）；压力账目
  [b21] 登记（allocations == releases + live，
  reserved ≤ carved ≤ capacity）。
