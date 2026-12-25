# M7 B48 审计集（P5）

- 基线 a7da518；A 提交 99903c6；裁决
  WF-M7-BATCH47-REVIEW-001 PARTIAL。
- P0 O4 诊断质量：双负载层各 8 reps 原始值
  全落盘（b48_tests.txt）。idle ratio_p50
  median 1.00250 cross 0/8、paired cross 2/8；
  contention4hog ratio_p50 median 1.00846
  max 1.01268 cross 3/8、paired median
  0.99970 cross 0/8。调度敏感形态复现，
  门禁估计量未切换、1.01 不变；B44
  1.01386 / B45 1.01852 历史红 OPEN。
- P0 CTest 组装 18/19（中断+分段口径）：
  unit Passed 2959.77s、stress Passed
  2.21s、rest16 16/16 Passed；repeat
  run1 OK（1056 例）、run2 OK（1056 例）、
  run3b FAILED exit 42（1054/1056，2 红：
  b27 cpu_max 7.89668 vs 5.0、b28
  StallProduct 分类），身份捕获
  repeat_run3b_reds.txt，不重试刷绿。
  VM 重启 4 次中断 repeat（日志保留）。
- P1 ICD 两状态：系统持久性 OPEN（4 次
  真实重启后 system_icd_present=0、
  check-only exit 1 失败关闭、restore 后
  md5 一致 RHI OK）；用户级 manifest
  4 次重启均存续、devices=1 RHI OK
  （本批新增 4 样本，单独登记不自宣称关闭）。
- P2 snapshot：[b48] idle cpu_max 0.190、
  竞争 cpu_max 0.432、memcpy chunks8
  cpu_max 0.378 未复现 ≥5；但 repeat
  run3b b27 cpu_max 7.897 真实复现，
  债务 OPEN，5ms 不变。
- P3 七载体：[b48] 5/33,732、[b17]
  3/1,594、[streaming]+[capacity]
  10/726 全过；四态 56/56、56/56、
  0/7、0/7 不变不升格。
- P4 交付包 b48-99903c6 build/verify
  exit 0，manifest 哈希入证据；
  09/10 NOT VERIFIED，DELIVERED 0/4。
- M7 PARTIAL，DELIVERY GATE OPEN，
  GPU NOT VERIFIED，产品代码未改。
