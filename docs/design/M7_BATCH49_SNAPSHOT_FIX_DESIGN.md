# M7 B49 Snapshot/repeat 最小修复设计（P0）

债务 WF-M7-SNAPSHOT-COPY-TIMING-001 OPEN，
5ms 门禁不变。本批不实施产品修复：根因未
确凿（见 §3），按任务单「确凿且低风险才
实施」判定为不实施，设计待裁决后实施。

## 1. run3b 原始 trace 固化（B48 repeat）
- 身份：repeat run3b（run3 中断后重跑轮，
  不改名），exit 42，1054/1056，2 红：
  b27 cpu_max 7.89668<5.0 失败、b28
  StallProduct 分类红。日志
  docs/evidence/m7_batch48/ctest_full19.txt
  行 1320-1386 + repeat_run3b_reds.txt。
- b27 contention8hog3s 聚合：n=7061，
  loadavg 1.52->1.52，wall_internal(copy)
  mean 0.01974 max 5.46910，percentile_portion
  mean 0.11419 max 67.11213，wall_external
  mean 0.13445 max 67.13616，cpu_total
  mean 0.09115 p99 0.14076 max 7.89668，
  ctx_vol 0，ctx_invol 316，minor_faults 0，
  arena_delta 262640。
- 分离（禁止合并成一个数字）：
  - 实际 CPU 执行：cpu_total 是
    CLOCK_THREAD_CPUTIME_ID 在 snapshot()
    两侧差，含 copy 阶段 + percentile 阶段 +
    分配/其他内核记账；max 7.897 = mean 的
    86.6 倍。
  - 墙钟等待：wall_external max 67.136 与
    percentile_portion max 67.112 同量级，
    pct 阶段墙钟被调度等待主导。
  - 调度等待：事件级 wait=wall_ext-cpu，
    聚合 max 相减（59.239）不是事件 wait，
    maxes 未证明同一事件（b27 只存聚合）。
  - 锁等待：mutex_ 无竞争者（hogs 不触
    observatory），ctx_vol=0 无 futex 睡眠
    证据；锁等待不可从现有 trace 分离，
    判定为无证据、非已排除。
- 证据缺口：b28 rank0-4 事件行未被 B48
  捕获保存（仅 rank5-9 + worstwait 入证据），
  cpu_max 事件身份不可恢复。本批 [b49] 改
  top-by-cpu + top-by-copy 双身份落盘。

## 2. [b48] 独立测量 vs repeat b27 路径
- 相同：名义工作负载（full ring 600/256、
  8 hogs 3s）、snapshot() 路径、cpu/wall
  计时边界（cpu0/wall0/snapshot/wall1/cpu1）。
- 不同：进程位置（[b48] 独立跑 vs repeat
  全套件 1056 例中段）、堆历史/碎片、每事件
  rusage+mallinfo2 仪器开销、环境负载与
  可用内存（B48 多线并行、可用约 0.1GB）。
- 结果：[b48] n=2816 cpu_max 0.432 copy_max
  3.135 pct_max 61.520；repeat n=7061
  cpu_max 7.897。吞吐比 2.51，口径同、
  上下文不同，未复现不构成消除。

## 3. b28 StallProduct 分类链分析
- classify28：copy_wall<1 Normal；<5
  Elevated；>=5 且 cpu_total>=5 ->
  StallProduct；>=5 且 minor>0 或
  arena>474560 -> StallAllocation；否则
  StallScheduling。
- 链缺陷：copy_wall 是含调度/锁等待的墙钟，
  cpu_total 是全阶段 CPU；两者拼接不证明
  copy 阶段 CPU>=5。B36 先例 cpu_max 6.185
  时 at-event copy_wall 0.016、pct_wall
  73.41——同形态事件若 copy_wall 恰 >=5
  即被标 StallProduct。run3b b28 红只证明
  存在 copy_wall>=5 且 cpu_total>=5 的事件，
  不证明 copy 阶段产品 CPU 超限。
- B49 live 分解（[b49]）：contention n=4564
  cpu_max 0.569（at-event pct_wall 66.815、
  wait 66.267、copy_wall 0.019），copy_max
  3.067（at-event cpu 0.102、wait 3.032）；
  pct 外部复刻 cpu mean 0.038 max 0.266。
  两阶段算法 CPU 均值合计约 0.087ms，
  7.897 需约 90 倍膨胀，算法本身无此量级
  路径（copy 220KB memcpy + 每 stage
  600 元 nth_element x3）；候选为环境/内核
  记账（内存回收、malloc 固结、虚拟化
  CPU 记账），minor_faults=0 排除缺页主导，
  但无事件级证据定案。根因未确凿。

## 4. 最小修复设计（待裁决，未实施）
1. 阶段 CPU 戳（诊断先行，低风险）：
   snapshot() 内 copy 结束与 percentile 结束
   各加 CLOCK_THREAD_CPUTIME_ID 戳，新增
   snapshot_copy_cpu_ms / percentile_cpu_ms
   字段（ABI 追加、默认 0）；不改现有墙钟
   字段与 5ms 门禁。影响面：observatory
   头/实现 + panel 显示可选；正确性风险低
   （只读时钟）；回归：[b27][b28][b49] +
   observatory 全标签 + panel 脚本。
2. percentile scratch 复用：compute_percentiles
   每 stage 分配 values（600 double）改为
   调用方单 scratch 跨 stage 复用，消除
   kPhysicsStageCount 次分配/快照。影响面
   单函数；风险低（值逐字相同）；回归：
   percentile 数值等值测试 + [b49] 复刻对照。
3. 分配削减（中风险，后置）：records
   220KB/快照分配为返回语义必需，不动；
   anomaly/region reserve 已精确化，不动。
   待 (1) 证据指向分配固结再议。
- 不实施依据：无阶段 CPU 证据时改产品
  无法证明修对了什么，且可能掩盖环境签名；
  先 (1) 取证、再 (2) 削减、债务保持 OPEN，
  5ms 与统计口径不变。

## 5. B49 repeat run3 事件级复现（追加）
- run3 红：b23 SNAP23 max 6.68296 vs 5.0
  （n=200 mean 0.05139 p95 0.02086，墙钟
  签名），exit 42，1059/1060，身份捕获。
- 同轮 [b49] contention 事件级：topcpu0
  idx=3695 cpu 7.38923、copy_wall 0.02206、
  pct_wall 7.57560、wait 0.20936、minor 0、
  ctx_invol 2——CPU 膨胀落在 percentile
  阶段墙钟窗内，copy 阶段干净（B36 签名
  事件级复现）；topcopy0 copy_wall 66.382
  而 cpu 3.244、wait 63.245——copy 墙钟
  膨胀为调度等待。两签名同轮分离成立，
  StallProduct=0。pct 复刻同轮 cpu max
  2.596（mean 0.038），算法路径仍无
  7.4ms 量级；根因维持未确凿（环境/内核
  记账候选），设计 §4 不变，债务 OPEN。
