# B53 分配削减设计（仅设计/隔离原型，不实施）

GPT 2026-12-16 06:47：分配削减仅设计/隔离原型，
不进产品路径。承接 B50 arena delta 237280B 测量。

- 候选：snapshot 输出向量复用池（调用方持有 scratch
  扩展到 window_records/region_waits/anomaly_events）、
  region_waits 改两段 insert 免逐条 push_back。
- 隔离原型要求：与现实现 bit-identical、并发
  4 读者 1 写者 0 失败、分配 delta 对账。
- 实施门：B53 子段戳先定案离群落点；若 reserve
  非主导，分配削减不实施。产品代码本批只加戳。
