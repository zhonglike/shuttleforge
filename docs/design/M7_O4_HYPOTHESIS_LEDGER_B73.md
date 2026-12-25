# M7 O4 假设台账增补（B73，2026-12-16）

承 B72 台账。GPT 2026-12-16 11:01 CST B72
PARTIAL 后要求可证伪实验区分竞争解释。
门禁 ratio_p50 ≤1.01 冻结，历史红全保留。

## B73 预登记判别实验

同一样本（600 步，hog0x8 + hog8x16）内做
split-half（n=300）+ 确定性 bootstrap（200 次）：
- H_var 估计量方差：half 越界率 > full；
  median(half2-half1)≈0（|.|≤0.005）；
  bootstrap frac>1.01 跟踪实际越界。
- H_life 资源生命周期累积：
  median(half2-half1)>+0.005 且季度中位上升。

## 结果（o4_summary.log，逐 rep 原始样本）

- hog0 cross 0/8，half_cross 1/16，
  median_half_diff −0.00206，paired 1.00282。
- hog8 cross **7/16**，half_cross **10/32**
  （31% < full 44%），median_p50 1.00986，
  paired 1.00291，median_half1 1.00205 /
  half2 1.00202，median_half_diff **+0.00831**，
  median_q1 0.99406 / q4 1.02180，
  bootstrap 中位 cross 0.715 vs noncross 0.220。

## 判读（证据等级）

- H_var 部分证伪：half 越界率未升高，
  与纯样本量方差预测相反；但 bootstrap
  frac 强判别越界（0.715 vs 0.220），
  估计量尾部敏感仍成立。降级为
  PARTIALLY FALSIFIED，不作完整解释。
- H_life 未证伪、弱支持：half_diff 中位
  +0.00831 过预登记线、q4>q1；但 half1/
  half2 中位几乎相等（配对差驱动），单批
  16 rep 不足以定案。保留为候选，
  NOT CONFIRMED。
- 两候选均未闭环，根因仍 ROOT CAUSE OPEN。
  下一步若续：更长步数预登记对照（改口径
  须声明不替代门禁）或戳级抢占归属。

禁止：改阈值、过滤样本、以 paired/bootstrap
口径宣布通过、把弱支持写成根因确认。
