# M7 B49 审计集（P5）

- 基线 d2035b5；A 提交 fa1c7f5；裁决
  WF-M7-BATCH48-REVIEW-001 PARTIAL，M7 GATE
  OPEN。产品代码未改（P0 设计未实施，依据
  docs/design/M7_BATCH49_SNAPSHOT_FIX_DESIGN.md
  §4：根因未确凿）。
- P0 snapshot/repeat：run3b trace 固化与
  四分离（CPU 执行/调度等待/锁等待/墙钟）
  见修复设计 §1；[b48] vs repeat b27 口径
  对比 §2（同工作负载/边界、不同上下文，
  吞吐比 2.51）；b28 StallProduct 分类链
  缺陷 §3（copy_wall 墙钟 + cpu_total 全阶段
  不证明 copy 阶段 CPU>=5，B36 先例）。
  [b49] live：idle cpu_max 0.139；contention
  n=4564 cpu_max 0.569 cpu_over5=0 copy_max
  3.067 pct_max 66.815 stall_product=0；
  pct 复刻 cpu mean 0.038 max 0.266。repeat
  run3 同轮事件级复现 cpu 7.389 落 pct 阶段
  （copy_wall 0.022），见修复设计 §5。
  债务 OPEN，5ms 不变。
- P1 CTest 检查点：契约
  docs/design/M7_BATCH49_CTEST_CHECKPOINT_CONTRACT.md
  + tools/ctest_checkpoint.sh；冻结身份
  fa1c7f5/build-b42/19 项清单/二进制哈希入
  ctest_frozen_identity.txt；manifest.tsv
  逐组 attempt/起止/退出码/日志哈希。组装
  18/19：unit PASS 2979.83s、stress PASS、
  rest16 16/16、repeat_run1 attempt2 PASS
  （attempt1 VM 重启 INTERRUPTED）、
  repeat_run2 attempt2 PASS（attempt1
  INTERRUPTED）、repeat_run3 FAILED exit 42
  （b23 SNAP23 max 6.68296 vs 5.0，1059/1060）。
  恢复跳过已 PASS 组不重复计数，中断不计
  PASS，失败不改名；19/19 未达成如实登记，
  历史中断与 run3b 两红留档。
- P2 O4：预登记
  docs/design/M7_BATCH49_O4_PREREG.md 冻结
  主指标 ratio_p50/界 1.01/paired 诊断-only/
  双层分报；[b49] live idle cross 0/8
  median 1.00096、contention4hog cross 0/8
  median 0.99639，paired cross 0/8+0/8，
  原始逐 rep 入 b49_tests.txt；B44/B45
  历史红 OPEN，门禁未切换。O3 RETAIN OLD。
- P3 ICD 两状态：本批 2 次真实重启
  （13:39Z/15:20Z）后系统级 present=0、
  check-only exit 1 失败关闭、restore md5
  一致 RHI OK，系统持久性 OPEN；用户级
  manifest 2 次均存续 check-only exit 0
  devices=1，单独登记不自宣称关闭。
- P4 七载体/交付：[b49] 七载体用例过
  （4 例 19,733 断言含七载体）；四态
  56/56、56/56、0/7、0/7 不变；交付包
  b49-fa1c7f5 build/verify exit 0，09/10
  NOT VERIFIED，DELIVERED 0/4，exit 0
  不算交付。
- 历史红矩阵：12 类无一证明消除，债务全
  OPEN；阈值逐字未变（5ms/1.01/1.00）；
  零删除；GPU NOT VERIFIED；M7 PARTIAL，
  DELIVERY GATE OPEN。
