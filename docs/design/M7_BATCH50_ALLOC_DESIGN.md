# M7 B50 Snapshot 分配削减测量与设计（P0③，只测量+设计）

GPT B49：大范围分配削减暂不批准。本批不扩大
重构，只测量每快照分配构成并给出设计。

## 测量方法
- [b50] allocation measurement 测试：full ring
  600/256 稳态快照，mallinfo2 uordblks 前后差
  （结果存活期）+ arena_delta 分布；对照
  sizeof 推算构成。
- 构成推算：window_records 600×sizeof
  (PhysicsStepRecord)；anomaly_events 256×
  sizeof(AnomalyEvent)；region_waits 实际计数；
  percentile scratch 复用后 0 次/快照（②前
  kPhysicsStageCount 次 600 double 分配）。
- 实测（[b50] alloc_measure，200 快照）：
  arena_delta median/min/max 均为 237280 B
  （结果存活期，完全确定性）。
  构成：window_records 600×368=220800 B +
  anomaly_events 256×64=16384 B + 96 B
  分配器开销 = 237280 B，逐项对账闭合。
- percentile scratch：②后每快照 1 次分配
  （600 double=4800 B，调用内释放，不进
  存活期 delta）；②前 9 次/快照。
- region_waits 本工作负载为空集，精确
  reserve 后 0 分配。

## 设计（待裁决，未实施）
1. records 返回语义必需（window_records 所有权
   转移给调用方），不动；如需削减只能改 API
   为借用/池化，属大范围变更，暂不批准范围。
2. anomaly_events 同理。
3. scratch 复用已在②完成（单函数、受控）。
4. 后续候选（需新裁决）：snapshot 输出缓冲
   复用 API（调用方提供 PhysicsSnapshot& 复用
   vector 容量）、region_waits 小缓冲优化。
   风险：生命周期/别名/并发语义变更，须独立
   设计与对照回归，不与本批捆绑。
