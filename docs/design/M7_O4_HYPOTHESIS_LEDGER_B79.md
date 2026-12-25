# O4 假设台账增补 B79（证据收敛）

承接 B72 台账与 B73–B78 增补。GPT 2026-12-16
13:03 CST 裁决 B78 PARTIAL 后执行。本批不新增
采样，只对 B78 原始样本做定量收敛
（docs/evidence/m7_batch79/o4_convergence.log，
bootstrap seed 20261223，20000 次）。

## 定量结果（B78 hog8，n=48/臂）

- off_full wall_cross 16/48，Wilson95
  [0.217, 0.475]；full_full（零差异工作）
  17/48，Wilson95 [0.234, 0.496]。两区间
  几乎重合，越界率不可区分。
- median_wall 差（full−off）点估计 +0.00016，
  bootstrap CI95 [−0.01544, +0.01047]，含 0；
  差 >0.01（门禁裕量）概率 0.027。
- wall_ratio 噪声 SD：off 0.048、full 0.039，
  合并 SD 为门禁裕量 0.01 的 4.41 倍。
  hog0 对照 SD 0.00176、0/8 越界——噪声
  随 hog 竞争放大，空闲时估计量稳定。
- cpu 口径：median_cpu 差（off−full）
  +0.00563，CI95 [+0.00226, +0.00927] 不含
  0——observatory 真实 CPU 开销约 0.56%
  存在，未被排除；但小于 1.01 裕量，且
  wall 越界在零差异对照下同等复现。

## 三结论分离（按 GPT B79 P0）

1. 环境噪声可以解释现有 wall 越界波动：
   支持（同臂对照 + SD/裕量 4.41）。
2. 当前实验无法识别稳定的 wall 差异效应：
   支持（CI 含 0、越界率不可区分）。
3. 已排除 O4 相关问题：**不支持**。cpu
   开销 0.56% 真实存在；历史越界样本保留；
   门禁 1.01 冻结不切换。

## 状态申请

申请 O4 根因状态由 OPEN 调整为
ESTIMATOR_ENVIRONMENT_SUFFICIENT（估计量+
环境噪声足以解释 wall 越界，cpu 开销已
量化），**不申请关闭债务、不申请改门禁**。
最终状态待 GPT 裁决。调度仲裁
FALSIFIED_AS_PRIMARY_CAUSE（B77）不变；
同步/锁/资源/系统调用假设未被本批检验，
不提前选定。
