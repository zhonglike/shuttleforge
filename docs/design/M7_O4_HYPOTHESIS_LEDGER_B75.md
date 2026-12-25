# M7 O4 假设台账增补（B75，2026-12-16）

承 B72–B74 台账。GPT 2026-12-16 11:57 CST
B74 PARTIAL（窗口 6b220144）后要求调度
因果验证。门禁 ratio_p50 ≤1.01 冻结，
历史红全保留。B74 结论边界：
SCHEDULING-DOMINANT, NOT CONFIRMED；
H_work 证伪为主要解释；纯方差部分证伪
不等于方差无关。

## B75 预登记干预实验

同一 hog 工作量（8 线程忙循环，迭代内
工作不变），仅操纵调度仲裁：hog 线程
nice +15 vs nice 0，4-rep 块 ABBA 交错
取消时间漂移，逐 rep wall+thread-CPU 双记，
nice 应用逐线程 getpriority 验证。
- H_sched_causal：niced wall_cross
  ≤normal/2 且 median_wall 降 ≥0.005 且
  |median_cpu 差| ≤0.003（工作量不变）。
- H_sched_falsified：niced wall_cross
  ≥normal−2 且 median_wall 差 >−0.002
  （nice 已验证应用）→ 仲裁非主因。
- 皆不满足 = 未定/交互，根因 OPEN。

执行缺陷（如实记录）：预登记每臂 16 rep，
块设计实际每臂 8 rep（normal 块 0/3、
niced 块 1/2），hog0 8 rep。样本量减半，
判别力下降，不重跑刷样本，本批结论按
实际样本记。

## 结果（o4_summary.log，逐 rep 原始样本）

- hog0 wall_cross 0/8、cpu_cross 1/8，
  median_wall 1.00351、median_cpu 1.00334。
- hog8_normal wall_cross **3/8**、
  cpu_cross 4/8，median_wall 1.00660、
  median_cpu **1.01036**、median_paired
  1.00529。
- hog8_niced15 wall_cross **2/8**、
  cpu_cross 1/8，median_wall 1.00438、
  median_cpu 1.00338、median_paired
  1.00121。nice_ok 8/8 两块、fail 0。
- hash_eq 全 1（24/24），loadavg 尾段
  8.62（hog 自身贡献，如实记录）。

## 判读（证据等级）

- H_sched_causal **未满足**：niced
  wall_cross 2/8 > normal/2=1.5；
  median_wall 降 0.00222 <0.005；
  median_cpu 差 0.00698 >0.003。
- H_sched_falsified **未满足**：median_wall
  差 −0.00222 不 >−0.002（方向为降）。
- 记 **INCONCLUSIVE**：nice 干预方向上
  wall/cpu/paired 三口径同向改善
  （1.00660→1.00438 / 1.01036→1.00338 /
  1.00529→1.00121），与调度仲裁参与
  一致，但幅度未达预登记线且 cpu 口径
  同步移动说明干预未纯隔离 wall 等待
  （hog 降优先级同时改变测量线程 CPU
  供给，步内 CPU 时间本身受影响）。
  因果未确认、未证伪。根因仍
  ROOT CAUSE OPEN。
- normal 臂 median_cpu 1.01036 高于
  B74 的 1.00529，批间波动大，单批
  8 rep 不足以定案；后续若续做须预登记
  足量样本与更纯干预（如测量线程优先级
  反向干预或 cgroup cpu.weight 对照），
  不得事后改线。

禁止：改阈值、过滤样本、以 niced 口径
宣布通过、把方向一致写成因果确认、
把样本缺陷藏匿或重跑覆盖首跑。
