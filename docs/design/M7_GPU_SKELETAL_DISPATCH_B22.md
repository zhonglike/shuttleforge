# GPU 骨骼 Dispatch 契约（B22-02）

依据：WF-M7-BATCH21-REVIEW-001（B22-02 真实执行
准备：绑定契约、工作组/对齐边界、权重异常矩阵、
CPU/GPU 误差程序；无真实 GPU 不伪造执行证据）。

## 绑定契约（set 0，skinning.comp）

| Binding | 内容 | 访问 | 布局 |
|---|---|---|---|
| 0 | Bones SSBO | readonly | Bone Buffer ABI v1：列主序 mat4/关节，段基址 256 B 对齐，MAX_JOINTS=128 |
| 1 | VerticesIn SSBO | readonly | 64 B/顶点：position vec4、normal vec4、joints ivec4、weights vec4 |
| 2 | VerticesOut SSBO | writeonly | 32 B/顶点：position vec4、normal vec4 |

Push constants 恰 12 B：`bone_offset_mat4`
（segment_offset/64）、`joint_count`（1..128）、
`vertex_count`。工作组 `local_size_x=64`，
`groups_x=ceil(vertex_count/64)`，上限 65535
（Vulkan 最小 maxComputeWorkGroupCount.x）。
`plan_skinning_dispatch` 纯 CPU 校验上述边界，
具名拒绝：vertex_count=0/超界、joint_count 越界、
段偏移未 256 B 对齐。

## 权重异常矩阵

CPU 准备、shader 原始和不重归一（B21 契约不变）。
准备容差固定 `|sum-1| <= 1e-6`
（`kSkinWeightSumTolerance`，float32 ≤4 权重累加）。
`classify_skin_weights` 互斥分类（顺序：non-finite、
negative、positive-without-joint、joint-out-of-range、
zero-sum、needs-normalize、prepared），不修改网格。
执行侧行为：未准备输入（和=2）原始和偏离恰 2 倍；
越界关节钳制 0；零和零位置不 UB（strict 模拟与
dispatch 实测一致，见 batch22 证据）。

## CPU/GPU 误差程序

预注册判据（B18 设计 §4，不事后改）：位置误差
≤1e-4×包围球半径，法线角 ≤0.5°。
`compare_skinned_vertices` 通用比较 CPU 参考与候选
流（模拟或 dispatch 回读），尺寸不符具名拒绝。

## 执行证据边界

batch22 在本 VM llvmpipe（software_device=true）
上经 RHI 真实 dispatch skinning.comp 并回读对照：
这是**软件范围**执行证据，证明绑定/布局/push/
工作组/回读路径在软件驱动上成立。真实 GPU 执行、
驱动行为、浮点差异、性能仍 NOT VERIFIED；
`gpu_verified=false`；权重债务
WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001 保持
OPEN，关闭须真实硬件 Shader 执行 + CPU/GPU 对照 +
异常输入证据（B22-03，硬件可用时）。
