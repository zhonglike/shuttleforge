# M7 O4 假设台账增补（B77，2026-12-16）

承 B72–B76 台账。GPT 2026-12-16 12:22 CST
B76 PARTIAL（窗口 6b220144）。门禁
ratio_p50 ≤1.01 冻结，历史红全保留。
B76 结论：NOT_IDENTIFIABLE_AT_CURRENT_N，
检出 Δp=0.25 需 47.5 rep/臂。

## B77 预登记功效化干预

B75 nice 干预放大到 n=48/臂：hog 工作量
不变，仅 hog 线程 nice+15 vs 0（逐线程
getpriority 验证），8-rep 块 ABBA 交错，
hog0×8 对照。连续量 wall_ratio 与 cross
计数并行判读（median 差 + Mann-Whitney U）。
- H_sched_causal_powered：niced cross ≤
  normal−12 且 median_wall 差 ≤−0.005 且
  |median_cpu 差|≤0.003。
- H_sched_falsified_powered：cross 差 ≥−4
  且 median_wall 差 >−0.002（nice 已验证）
  → 调度仲裁非主要原因（功效化口径）。
- 否则 INCONCLUSIVE/交互，根因 OPEN。

## 结果（o4_summary.log，逐 rep 原始样本）

- hog0 wall_cross 0/8，median_wall 1.00230。
- normal wall_cross **16/48**、cpu_cross
  7/48、median_wall 0.99813、median_cpu
  1.00421、mean_wall 1.00030。
- niced15 wall_cross **13/48**、cpu_cross
  11/48、median_wall 1.00511、median_cpu
  1.00355、mean_wall 1.00417。
- cross_diff −3，median_wall_diff
  **+0.00698**（方向与因果预测相反），
  median_cpu_diff −0.00066，Mann-Whitney
  U=1351.0、z=1.458（niced 分布整体偏高，
  未达双侧 .05）。
- nice_ok_total=48、nice_fail_total=0，
  hash_eq 全 1。外部 loadavg 全程低
  （0.2–2.4），与 B76 高负载段不同，
  如实记录不混口径。
- causal_line=0，**falsified_line=1**。

## 判读边界

按预登记线，功效化口径下调度仲裁
（nice 可操纵的 CFS 优先级）**不是
O4 越界的主要原因**：n=48/臂仍无
Δp=0.25 量级改善，连续量中位数甚至
反向。边界：这不排除调度等待参与
（B74 wall/cpu 分离仍成立）、不排除
nice 未触及的调度面（唤醒延迟、迁移、
cgroup/宿主层仲裁），也不解释 normal
臂 median<1 而 cross 率 33% 的分布
形状（右尾驱动）。根因 ROOT CAUSE
OPEN，门禁 1.01 不切换，历史红 OPEN。
后续方向应转向右尾事件级归因或宿主层
因素，而非继续放大 nice 干预。
