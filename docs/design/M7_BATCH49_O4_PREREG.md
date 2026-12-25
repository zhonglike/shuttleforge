# M7 B49 O4 预登记（P2，冻结于 live reps 前）

- 正式主指标：ratio_p50（现有门禁估计量，
  P50(Full)/P50(Off)，60-box E2E-11 复刻、
  600 步 lockstep、AB/BA 交替），界 1.01
  不变。正式门禁仍为既有 unit/p3 测试，
  本诊断不替代、不放宽。
- paired 指标（per-step B/A 中位数）解释
  规则：仅诊断调度敏感形态；不许只选
  paired、不许与 p50 平均、不许以 paired
  绿取消 p50 红或历史红。
- 负载层：idle 与 contention4hog 两层，
  各 8 reps，逐 rep 原始值落盘，分层报告，
  不许双层合并/平均。层间差异只作诊断。
- 失败条件：正式门禁任一 ratio_p50>1.01
  即红、身份捕获、保留；诊断层 cross>0
  如实登记为诊断越界，不改判门禁、不重试
  刷绿。hash_a!=hash_b 即该 rep 无效并登记。
- 历史红：B44 1.01386、B45 1.01852 OPEN
  保留；B48 双层（idle cross 0/8、paired
  cross 2/8；contention4hog cross 3/8、
  paired cross 0/8）为诊断证据，不改变
  门禁。O3 RETAIN OLD 不变。
- 本批 live 原始数据：[b49] P2B49 行入
  docs/evidence/m7_batch49/b49_tests.txt。
