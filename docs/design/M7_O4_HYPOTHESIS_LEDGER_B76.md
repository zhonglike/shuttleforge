# M7 O4 假设台账增补（B76，2026-12-16）

承 B72–B75 台账。GPT 2026-12-16 12:06 CST
B75 PARTIAL（窗口 6b220144）后要求可识别性
分析。门禁 ratio_p50 ≤1.01 冻结，历史红
全保留。B75 结论边界：nice 干预
INCONCLUSIVE，因果未确认未证伪。

## B76 预登记可识别性分析

历史 hog8 cross 序列（n=16/批，B58–B68、
B72、B73、B74 共 14 批）：7,5,6,7,3,9,5,
4,6,6,5,9,7,8。B75 每臂 n=8 不入序列。
- 批间方差 vs 二项抽样方差。
- Wilson 95% CI 宽度（n=8/16）。
- 检出 Δp=0.25 所需每臂 n（α=.05 双侧、
  power=.8，正态近似）。
- 活体 hog8×16 复现是否落在历史 95%
  预测区间内。
- H_identifiable：required_n≤16 且活体
  落在 PI 外 → 单批可识别。否则记
  NOT_IDENTIFIABLE_AT_CURRENT_N。

## 结果（o4_summary.log，逐 rep 原始样本）

- p=0.3884（87/224）；批间方差 3.104，
  二项方差 3.801，比值 **0.817**——批间
  波动不超过纯抽样预期。
- Wilson 95%：n=8 宽度 0.560，n=16
  宽度 0.431。
- required_n **47.5/臂**（Δp=0.25）。
- 历史 95% PI 计数 [1.06, 11.36]。
- 活体：hog0 wall_cross 0/8；hog8
  wall_cross **8/16**、cpu_cross 3/16、
  median_wall 1.01792、median_cpu
  1.00139、median_paired 1.00520，
  hash_eq 全 1，落在 PI 内。
- 注：baseline_hog4.log 的 -c 过滤未生效，
  该日志含一次额外 [b76] 全跑，原始保留，
  未纳入判读样本。

## 判读（证据等级）

- **NOT_IDENTIFIABLE_AT_CURRENT_N**：
  每臂 8–16 rep 下，单批 cross 计数无法
  区分 Δp=0.25 量级的机制效应（需 ~48/臂）；
  B58–B74 批间摆动与纯二项抽样一致
  （比值 0.817<1），逐批百分比变化不构成
  机制证据。
- 这不等于根因不存在：hog0 恒 0/8 与
  hog8 p≈0.39 的层级差本身可识别；
  不可识别的是批内干预对比的小效应。
- 后续干预实验须预登记 n≥48/臂或改用
  连续量（median_wall/cpu）功效分析，
  不得再以 n=8/16 cross 差宣布因果。
- 根因 ROOT CAUSE OPEN，门禁 1.01 不
  切换，历史红 OPEN。
