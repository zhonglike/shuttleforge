# M6 阶段④设计：四类时序接口骨架 + 运动矢量（WF-M6-015）

依据：WF-M6-BATCH4-REVIEW-001 准入（四类时序接口骨架 +
运动矢量）；设计基础 `M6_REALITY_DESIGN_DRAFT.md` §6。
状态：IMPLEMENTED + TESTING（lavapipe 功能验证；GPU 性能 /
RT / Windows / 点光阴影 / 运动矢量多帧正确性 NOT VERIFIED，
不继承阶段③结论）。

## 1. 运动矢量定义（契约）

- 对当前帧像素中心 UV `c` 处可见的表面点，运动矢量 `m`
  满足 `previous_uv = c + m`，其中 `previous_uv` 是同一
  表面点在上一帧的 UV。两帧均包含各自的子像素抖动。
- UV 原点为左上纹素角，u 向右、v 向下；像素 (x,y) 中心
  UV = ((x+0.5)/w, (y+0.5)/h)。NDC→UV 用 Vulkan 约定
  （NDC y 向下）：`uv = ndc*0.5 + 0.5`。
- 无效运动（表面点在上一帧相机后方、本帧无表面覆盖、
  或无上一帧）存有限哨兵 `(1e30, 1e30)` 且 `valid=false`；
  消费者必须把无效运动当作「无历史」，绝不当作零运动。
  哨兵有限（非 NaN），字段可确定性哈希/比较。
- 产出：Forward+ 运动通道（深度预pass 之后，
  LessOrEqual 深度测试、深度写关，RG32F 单颜色目标）。
  光栅化用抖动后的 VP（与预pass 一致）；UV 由未抖动
  矩阵逐片元计算并加各自抖动偏移，使重投影落在实际
  渲染的抖动帧之间。上一帧模型矩阵按场景节点索引存
  储缓冲（`DrawItem.node_index`）；无上一帧模型的节点
  输出无效。
- CPU 参考：`compute_motion_field_cpu`（逐像素表面点 +
  上一帧表面点 + 双帧 VP + 抖动），与 GPU 通道同公式，
  作为探针真值来源。

## 2. 历史失效（公共契约）

`TemporalHistoryState::evaluate` 逐帧裁定；任一非 None
原因下后端不得采样历史，且运动通道只清无效哨兵不
产出（不跨不连续点伪造历史）：

| 原因 | 触发 |
| --- | --- |
| FirstFrame | 无历史且 frame_index==0 |
| HistoryMissing | 无历史（非首帧）或颜色历史不可用 |
| CameraCut | 调用方声明镜头切换 |
| ResolutionChange | 渲染分辨率变化 |
| TierChange | 质量档位变化 |
| ProjectionChange | 投影矩阵任一元素差 > 1e-6 |
| CapabilityMissing | 运动矢量或深度不可用 |

分辨率/档位变化行为：变化帧历史整体丢弃（reset 原因
记录、运动全无效、后端输出=当前帧或空间重建），下一
帧起以新尺寸/档位重新积累。档位切换不改变资产身份/
依赖图/校验（阶段②不变量延续）。

## 3. 遮挡与显露处理

- 重投影深度一致性：历史深度（重投影采样）与当前深度
  差超过 `rel*dc + abs`（TR 默认 0.05 / 0.02 m）→ 显露
  拒绝，输出当前帧像素并计数 `rejected_pixels`。
- 运动无效、重投影 UV 出界 → 同样拒绝。
- TR 另做 3×3 邻域钳制：历史颜色不得离开当前帧局部
  颜色范围（重影上界），再按权重上限混合。
- FG 显露像素回退当前帧采样；RR 显露像素回退空间
  双边滤波结果。拒绝计数进入确定性重放记录。

## 4. 四类接口（分离，禁止合并为含糊「超分」入口）

公共失败契约：必需输入/能力缺失 → `Unavailable`（具名
消息）；尺寸不一致 → `InvalidArgument`。后端绝不回退
为另一接口的行为。UI 永不进入时序输入（仅场景颜色）。

### 4.1 TemporalReconstruction（`weft-temporal-reconstruction-cpu`）
- 输入：current_color、motion、current_depth 必需；
  history_color + history_depth（用历史时必需）。
- 输出：渲染分辨率颜色；history_used/accepted/rejected。
- 失效：任一 reset 原因 → 输出=当前帧、history_used=false。
- 算法（CPU 参考）：运动重投影 + 深度显露拒绝 + 3×3
  邻域钳制 + 权重上限 0.9 混合。

### 4.2 SuperResolution（`weft-super-resolution-cpu`）
- 输入：current_color（渲染分辨率）、frame.output 尺寸
  必需；motion + history_color（输出分辨率）可选时序腿。
- 输出：输出分辨率颜色。运动缺失 → 仅空间重建
  （history_used=false 记录），绝不以错误分辨率冒充。
- 算法：Catmull-Rom 空间重建（纹素中心精确）+ 可选
  unsharp + 运动重投影历史积累（权重上限 0.85）。

### 4.3 FrameGeneration（`weft-frame-generation-cpu`）
- 输入：current_color、history_color（上一呈现帧）、
  motion 全部必需；缺运动 → Unavailable，绝不把复制帧
  当生成帧。
- 输出：中点帧（temporal_position=0.5）：双向半步采样
  平均；显露/无效像素回退当前帧。
- 失效：任一 reset 原因 → Unavailable（不连续点两侧
  不存在有效中点帧，生成即伪造）。

### 4.4 RayReconstruction（`weft-ray-reconstruction-cpu`）
- 输入：current_color（噪声 RT 输入）、motion、
  current_depth 必需；历史同 TR。
- 能力门：RT 路径不可用时构造 `rt_available=false`，
  info() 报告不可用、execute() 返回 Unavailable；
  绝不把光栅输入冒充光追重建输出。当前引擎 RT 仅
  探针级，故默认不可用（诚实登记）。
- 算法（rt 可用时）：深度引导双边滤波（空间腿）+
  运动重投影时序积累（显露拒绝同 TR）。

## 5. 确定性重放口径

- 每后端 execute() 可生成 `TemporalReplayRecord`：
  后端名、帧号、reset 原因、输出尺寸、history_used、
  accepted/rejected 计数、输入哈希（current/history/
  motion 字节）、输出哈希（SHA-256，`core/sha256`）。
- 相同输入 → 相同输出字节与相同记录（CPU 参考后端
  纯函数、无随机、无时间依赖）；帧序列可重放 diff。
- GPU 运动通道同输入同输出（lavapipe 确定性范围内
  探针验证；多帧正确性 NOT VERIFIED，见 §7）。

## 6. 探针（tests/test_m6_stage4.cpp，[stage4]）

CPU：静止零运动（精确 0）；平移解析值 dx=+0.1
（fov90/深度5/平移1）；旋转符号一致 + 场非常量；
后方/无覆盖无效哨兵；抖动差运动；reset 七原因矩阵；
TR 静态接受/显露拒绝/邻域钳制数值；reset 与能力
缺失具名路径；重放记录哈希一致；SR 上采样单调性/
恒等精确/时序腿权重；FG 中点边位置（4→6 边中点 5）/
无效回退/缺运动与 cut 拒绝；RR 能力门/去噪方差下降；
四接口分离断言。

GPU（lavapipe）：静止双帧 valid>1000 且 max|m|<1e-3、
背景无效；平移中位数 dx>0.002 且 >90% 同号；旋转
同号 >90%；物体运动（盒节点 +0.6）背景中位数≈0 且
≥30 像素 |dx|>0.005；分辨率变化/档位变化/镜头切换
reset 原因 + 运动全无效 + 次帧恢复；抖动静止场中
位数 = 抖动差（±2e-4）；运动禁用 → 后端 Unavailable；
GPU 运动场喂 TR：accepted == valid_count 且静态重建
与当前帧逐字节相等。验证层 0 错误。

## 7. 证据边界（NOT VERIFIED 单列）

GPU 性能、RT 正式能力、Windows 实机、点光阴影、
运动矢量多帧正确性（>2 帧积累漂移、透明/粒子/皮肤
动画运动、子像素级历史权重调优）均 NOT VERIFIED。
CPU 参考后端是正确性真值来源，不是性能结论；GPU
后端将来在同一接口后替换，接口语义不变。
