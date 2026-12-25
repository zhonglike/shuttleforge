# M7 O4 假设台账增补（B74，2026-12-16）

承 B72/B73 台账。GPT 2026-12-16 11:11 CST
B73 PARTIAL（新窗口 6b220144）后要求非方差
因素及交互作用的可证伪区分。门禁
ratio_p50 ≤1.01 冻结，历史红全保留。
纯方差部分证伪的边界：纯方差不足以单独
解释，不等于方差因素完全无关。

## B74 预登记判别实验

同一样本（600 步，hog0x8 + hog8x16）逐
步同时记 wall 与 thread-CPU：
- H_sched 调度延迟/唤醒：hog8 wall cross
  ≥4/16 且 cpu cross ≤wall_cross/2 且
  median cpu ratio ≤1.005。
- H_work 真实工作/锁/同步（步内 CPU 本身
  膨胀）：cpu cross ≥wall_cross−2 且
  median cpu ratio >1.005。
- 两者皆不满足 = 交互/未定，根因 OPEN。
测量注记：每边界多一次 clock_gettime，
两臂对称；绝对时间不作门禁。

## 结果（o4_summary.log，逐 rep 原始样本）

- hog0 wall_cross 0/8、cpu_cross 0/8，
  median_wall 1.00405、median_cpu 1.00410。
- hog8 wall_cross **8/16**、cpu_cross
  **2/16**，median_wall **1.02045**、
  median_cpu **1.00529**、median_paired
  1.00356、median_cpu_paired 1.00340，
  median_desched_a 0.8225 / b 0.8133，
  hash_eq 全 1，dnvcsw≈0。

## 判读（证据等级）

- H_work **证伪为主要解释**：wall 越界
  8/16 而 CPU 越界仅 2/16，paired/CPU
  paired 中位稳定 ~1.0035，步内真实工作
  量未随越界膨胀；锁竞争/同步阻塞若为
  主因应抬 CPU 时间，未观察到。
- H_sched **接近但未严格满足预登记线**：
  wall≥4 与 cpu≤半数满足，但 median_cpu
  1.00529 略超 1.005 线（差 0.00029）。
  按预登记不得宣布成立；记为
  SCHEDULING-DOMINANT, NOT CONFIRMED。
  desched 两臂相近（0.82/0.81），越界
  来自 wall 分布尾部不对称而非 B 臂独有
  抢占量差异。
- 交互残余：median_cpu 1.0053 高于 hog0
  的 1.0041，少量真实 CPU 膨胀与调度尾部
  并存，比例未定。根因仍 ROOT CAUSE OPEN。
- [b73] 回归重跑（首跑被真实重启 SIGTERM
  杀死，日志保留）：hog0 cross 1/8、hog8
  4/16，loadavg 尾段 12.29 如实记录。

禁止：改阈值、过滤样本、以 cpu/paired
口径宣布通过、把接近预登记线写成确认。
