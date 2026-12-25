# Q8 IMPLEMENTATION DEVIATION — PLANAR SPECIALIZATION

- 登记：WF-M7-BATCH6-REVIEW-001（2026-12-12 19:56 CST，
  GPT 窗口 (10)）正式接受本偏差，功能 PASS、架构
  一致性 CONDITIONAL，共享层抽取延期。
- 原 Q8 口径（M7 准入包/第一批次裁决）：2D 物理复用
  3D 求解器，Z 锁定 + 2D 形状映射，独立性能基准。

## 实际实现

- 3D 求解器为 `PhysicsWorld` 内部实现
  （`src/physics/`），framework 层仅链接 core，
  无公开 solver 接口可复用。
- 2D 模块（`include/weftforge/framework/physics2d.h`、
  `src/framework/physics2d.cpp`）为同一求解方案的
  平面特化：顺序冲量、双点接触流形、摩擦/恢复/
  睡眠、确定性双跑位级一致、独立基准；batch6
  实测修复 4 处真实缺陷（接触点力臂、单点倾覆、
  位置修正双倍过冲、候选点过滤）。
- **当前不存在字面共享同一 solver implementation。**
  不得在文档/报告/对外口径声称「复用 3D 求解器」
  或「完整字面复用」。

## 共享不变量与维护边界

- 共享算法不变量：顺序冲量迭代、warm starting 口径、
  位置修正与速度求解分离、睡眠阈值语义、确定性
  （同输入同顺序位级一致）。
- 数据结构差异：2D 圆/盒平面形状与双点流形 vs 3D
  六形状+HeightField+Compound 与三维流形；2D 无
  region/partition 集成。
- 维护边界：2D 缺陷在 framework 内修；3D 求解器
  行为变更不自动传播到 2D，须双侧回归对照。

## 延期演进（不要求本批重写）

- core 层补充未来可复用 solver policy / contact
  primitives 设计（接口草案登记，实施另行排期）。
- 真正共用层抽取列入后续架构演进；P7 集成验收
  验证 2D 物理实际行为，不以偏差豁免功能证据。
