# M7 B51 预登记与交付门清单（轻量步）

日期 2026-12-16，基线 main `9db27ed`（C6 BACKEND-10/11
合入后）。依据 docs/design/M7_BATCH51_PLAN.md。
内存 avail ~635MB、loadavg ~2.1：本步只做预登记、
ICD 自愈门检查与交付清单，不跑 snapshot/O4 采样
（负载下采样污染口径），不重构建。阈值逐字不变：
snapshot 5ms、O4 1.01；历史红全保留（B48 b27
7.89668、B49 b27 7.389、b23 6.68296；O4 B44
1.01386、B45 1.01852、B50 contention cross 2/8）。

## Snapshot 长尾归因预登记（采样前冻结）

- 签名三类：copy_cpu>=5 真超 / percentile_cpu>=5
  真超 / 墙钟>=5 但双 CPU<5（调度等待）。
- 分层：idle（loadavg1<1.0 起跑）与 contention
  4hog 两层分报，不合并；每层 >=8 轮 repeat
  口径样本，原始逐样本落
  docs/evidence/m7_batch51/，cross 计数规则 =
  任一签名事件计 1，跑后不改口径、不滤样本。
- 分配削减维持设计态，实施未批准。

## O4 contention 梯度预登记（采样前冻结）

- hog 档 0/2/4/8，每档 8 样本，ratio_p50 主指标，
  cross = ratio_p50>1.01 计数；paired 诊断-only，
  O3 RETAIN OLD，1.01 不变。idle/contention 分报，
  记录负载/hog/时段，历史红对照只追加。

## ICD 自愈门检查（本步实测）

- tools/icd_restore.sh 检查：system_icd_present=1、
  md5 与 prefix 一致（d7239843…）、rhi_init=OK
  vulkan_physical_devices=1、exit 0。证据
  docs/reports/next-increment/icd_check.log。
- 口径不变：用户级 VERIFIED LOCALLY（适用范围
  受限），系统级 OPEN；「用户级持久+会话自愈」
  替代口径待 GPT 裁决，不自宣关闭。不刷存续样本。

## 交付门逐载体清单（DELIVERED 0/4 不变）

四载体 racing/platformer_2d/arpg/full_3d：五闭环
VERIFIED、交付包 VERIFIED_WITH_LIMITATIONS、
01-08 有证据、09 真硬件 NOT VERIFIED、10 平台
资产音频 NOT VERIFIED，09/10 不可替代。七设计
模板四态 56/56、56/56、0/7、0/7 不变（见
M7_TEMPLATE_STATE_MATRIX_B21.md）。判据：真实
目的地核验才算 DELIVERED，本地 exit 0 不算。
