# O4 假设台账增补 B80（最终证据审查）

承接 B72 台账与 B73–B79 增补。GPT 2026-12-16
13:08 CST 裁决 B79 PARTIAL：状态调整申请进入
审查，摘要缺具体数字。本批不新增采样，对 B78
原始逐 rep 样本（104 行，docs/evidence/
m7_batch78/o4_summary.log）独立复算并补环境
变量关联（docs/evidence/m7_batch80/
o4_final_review.log）。

## 逐项证据（hog8，n=48/臂，块交错，hash_eq 全 1）

- off_full wall_cross 16/48（33.3%），Wilson95
  [0.217,0.475]；full_full 零差异对照 17/48
  （35.4%），Wilson95 [0.234,0.496]；双比例
  z=−0.215，越界率不可区分。
- median_wall off 0.99808 / full 0.99825，差
  +0.00016，bootstrap CI95 [−0.01544,+0.01047]
  含 0；SD off 0.04834 / full 0.03937，合并
  SD 为门禁裕量 0.01 的 4.41 倍。
- hog0 对照 n=8：0/8 越界，SD 0.00176，
  median 1.00273——空闲时估计量稳定，噪声随
  hog 竞争放大。
- cpu 口径：cpu_cross off 12/48、full 5/48；
  median_cpu 差（off−full）+0.00563，CI95
  [+0.00226,+0.00927] 不含 0。observatory
  真实 CPU 开销约 0.56% 存在、未排除，小于
  1.01 裕量；wall 越界在零差异对照同等复现。
- 环境关联（hog8 合并 n=96）：load_before 与
  |wall−1| Pearson −0.173、Spearman −0.108；
  load 三分位越界 10/32、10/32、13/32，
  SD 0.052/0.042/0.036——外部 loadavg 不是
  驱动变量，hog 竞争本身即环境。dnivcsw 与
  |wall−1| Pearson 0.421（越界 rep 中位
  dnivcsw 694 vs 未越界 635），抢占参与
  wall 噪声但 B77 已证伪调度仲裁为主因。
  dminflt 关联 −0.190，弱。

## 竞争解释与未排除因素

- 已排除为 wall 越界主因：调度仲裁（B77
  n=48/臂 powered）、真实差异工作（B78 零
  差异对照同率越界）、外部 loadavg 剂量、
  内存剂量（B71 无单调）、顺序/迁移/同步/
  页故障（B72 台账 NOT SUPPORTED）。
- 未排除：cpu 口径约 0.56% 真实开销（不
  构成 wall 越界主因，但属真实成本）；多
  因素交互尾部；真实硬件上行为（NOT
  VERIFIED）；历史 B44/B45 越界样本的单点
  归因（原始逐 rep 证据不全）。

## 建议状态（待 GPT 裁决，不自批）

三结论分离维持：(1) 环境噪声足以解释 wall
越界——支持；(2) 当前实验无法识别稳定 wall
差异效应——支持；(3) O4 问题已排除/已修复
——不支持。申请 O4 状态调整为
ESTIMATOR_ENVIRONMENT_SUFFICIENT /
ROOT_CAUSE_UNIDENTIFIABLE_AT_CURRENT_DESIGN，
历史 OPEN 债务与原始失败记录全保留，门禁
1.01 冻结不切换。是否关闭根因债务由 GPT
另行裁决，本批不申请 CLOSED。
