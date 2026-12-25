# M7 B51 计划：四项债务推进设计

基线 main HEAD 455f761（B50）；裁决
WF-M7-BATCH50-REVIEW-001 PASS WITH CONDITIONS
（2026-12-16 06:04 CST，转录见
docs/reviews/M7_BATCH50_REVIEW_001.md）。
本文件只做推进设计与登记，不实施重活：
启动期内存紧（avail ~500MB），禁重构建/长跑，
重证据等内存恢复后按本计划分步执行。

## 不变式（全批适用）

- 阈值逐字不变：snapshot 5ms、O4 1.01。
- 历史红全部保留：snapshot B48 b27 7.89668、
  B49 b27 事件 cpu 7.389、B49 b23 墙钟
  6.68296、b28 run3b；O4 B44 1.01386、
  B45 1.01852、B50 contention cross 2/8
  （1.03189/1.04534）。不重试刷绿、不追溯
  重分类、不改称非阻断。
- O3 RETAIN OLD；paired 诊断-only；
  ratio_p50 为 O4 预登记主指标。
- DELIVERED 0/4、09/10 NOT VERIFIED；
  build/verify exit 0 不算交付。
- GPU NOT VERIFIED。M8 条件 A SATISFIED
  单独登记，不抵扣 M7 债务。
- 每步独立提交、零删除；长跑带超时与心跳
  落盘；INTERRUPTED 不计 PASS。

## P0 Snapshot 5ms 债务（OPEN）

现状：阶段 CPU 戳、受控 scratch 复用、b28
分类链已 ACCEPTED；分配削减仅测量被接受、
实施未批准（arena delta 237280B 对账闭合，
见 M7_BATCH50_ALLOC_DESIGN.md）。

推进设计：
1. 长尾归因（先设计、后采样）：用已落地的
   copy_cpu / percentile_cpu / 对应墙钟 /
   线程上下文 id，把超 5ms 事件拆成三类
   签名——copy CPU 真超、percentile CPU
   真超、墙钟超但 CPU 未超（调度等待）。
   采样前预登记：idle 与 contention 分层、
   hog 数、样本数、cross 计数规则、原始
   数据保留路径；跑后不改口径。
2. 分配削减维持设计态：输出缓冲复用 API
   （调用方提供 PhysicsSnapshot& 复用 vector
   容量）与 region_waits 小缓冲优化只写
   设计与风险（生命周期/别名/并发语义），
   实施须新裁决；若获批，须旧实现对照
   bit-identical + 并发/生命周期回归，
   不与归因采样捆绑同一步。
3. 关闭证据包（提交 GPT 裁决，不自宣称
   关闭）：预登记口径下多轮 idle/contention
   原始分布 + 三签名计数 + 历史红对照表；
   5ms 不变，是否关债务由裁决决定。

## P1 O4 contention（历史红 OPEN，1.01 不变）

现状：B50 idle median 1.00315 cross 0/8；
contention4hog median 1.00193 cross 2/8，
paired cross 0/8（诊断-only）。

推进设计：
1. 预登记 contention 梯度：hog 数分档、
   每档样本数、ratio_p50 主指标与 cross
   计数规则跑前冻结；idle/contention 双层
   分报，原始逐样本保留。
2. 分离两类解释：估计器系统性偏差 vs
   调度敏感性。用 paired 诊断与分档趋势
   对照，但 paired 不升格为门禁指标，
   不切换 O3、不动 1.01。
3. 历史红对照：B44/B45/B50 cross 样本逐项
   列入矩阵，新数据只追加不覆盖；关闭与否
   由 GPT 裁决，证据包含分档原始分布与
   调度条件记录（负载、hog 数、时段）。

## P2 ICD 系统级（OPEN；用户级 VERIFIED LOCALLY）

现状：根因已定位——overlay upper 在 tmpfs
/run，系统级写入跨重启必丢（平台语义）；
用户级 manifest 落持久盘，VERIFIED LOCALLY
且适用范围受限（本 VM/本 HOME/固定前缀）。

推进设计：
1. 不再刷存续样本；真实重启如发生，只记录
   系统 present 与用户级存续两状态。
2. 自愈门设计：会话开始先跑 icd_restore.sh
   + 枚举验证，失败关闭不假绿；missing /
   corrupt / wrong-path 三种失效模式各有
   fail-closed 证据（沿 B47 口径复核）。
3. 口径裁决包：把「用户级持久 + 会话自愈」
   作为工程闭环替代系统级持久的申请写成
   证据包（根因、适用范围、失效模式、
   自愈证据）提交 GPT；在裁决接受前，
   系统级债务保持 OPEN 登记，不自宣称关闭。
   平台层持久 /usr 不可行，不申请、不假设。

## P3 交付门（DELIVERED 0/4）

现状：交付包 b50-98ae549 build/verify
exit 0，09/10 NOT VERIFIED；七载体独立
VERIFIED 推进中，四态口径不变。

推进设计：
1. 逐载体清单：四载体各列 01–10 项的
   证据/缺口，09/10 单列不可替代；
   七载体独立 VERIFIED 责任与证据分开
   登记，不互相抵扣。
2. 交付判据写死：以真实目的地核验为准
   （产物在目标环境实际显示/可运行），
   本地 build/verify exit 0、打包成功、
   清单齐全均不单独算 DELIVERED。
3. 推进顺序按依赖与可验证性排：先能拿到
   真实目的地证据的载体，后卡外部条件的；
   每载体状态变更须附证据链接/哈希，
   无证据维持 0/4。

## P4 审计与证据组装

- docs/design/M7_BATCH51_AUDIT.md（批末）：
  四项债务矩阵、历史红对照、预登记口径与
  原始数据索引、载体/交付核验。
- 轻量证据先行：state_check 通过；重证据
  （采样、长跑、clean build）等内存恢复后
  分步执行，每步独立提交。
- 批末报告后送审；本启动步不送审。
