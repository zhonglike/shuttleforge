# M7 B50 审计（P5）

基线 b8104ba；A 5090664；① 812a3e4；
②③ a9a39f4；④+P3 98ae549。阈值逐字未变
（5ms/1.01）；历史红保留；GPU NOT VERIFIED；
DELIVERED 0/4；四态 56/56、56/56、0/7、0/7。

## 债务矩阵
- WF-M7-SNAPSHOT-COPY-TIMING-001 OPEN：
  阶段 CPU 戳+scratch 复用已实施，债务未关；
  历史红 B48 b27 7.89668、B49 b27 事件 cpu
  7.389、B49 b23 墙钟 6.68296 全部保留，
  不重试刷绿、不改称非阻断。
- b28 分类缺陷：新链已修复（stage CPU，
  StallPercentileCpu 独立类），与 b23 不共用
  状态；run3b 历史红保留、不可追溯重分类。
- O4 历史红 B44 1.01386/B45 1.01852 OPEN；
  O3 RETAIN OLD；预登记 ratio_p50 主指标、
  paired 诊断-only、双层分报。本批 contention
  诊断 cross 2/8 原始保留。
- ICD：USER_LEVEL_MANIFEST_PERSISTENCE =
  VERIFIED LOCALLY (2/2)（适用范围见
  M7_BATCH50_ICD_SYSTEM_ROOTCAUSE.md）；
  系统级 OPEN（overlay upper 在 tmpfs /run，
  平台语义限制）。本批 2 次真实重启均
  present=0、用户级存续、restore 自愈 OK，
  如实记录不刷样本口径。
- 12 类历史红矩阵 OPEN，无一类证明消除。
- GPU weight / RTS scalability 等既有债务
  OPEN 不变；09/10 NOT VERIFIED。

## Snapshot 核验
- ①阶段戳：idle copy_cpu max 0.405/
  pct_cpu max 0.320；contention8hog
  copy_cpu max 4.054/pct_cpu max 4.170
  （步1轮），stall_product=0、
  stall_pct_cpu=0；CPU/墙钟严格分离，
  线程上下文 id 验证（同线程稳定、
  跨线程不同）。
- ②scratch：旧实现对照 bit-identical
  （9 stage×3 轮），并发 4 读者+1 写者
  failures=0，无 stale cache，精确
  percentile（含重复值/空环）通过。
- ③分配：arena delta 237280B 确定性对账
  闭合（220800+16384+96），只测量+设计，
  未扩大重构。
- ④b28：idle500/contention5185
  stall_product=0、stall_pct_cpu=0。

## O4 核验
- idle median 1.00315 cross 0/8、paired
  cross 0/8；contention4hog median 1.00193
  cross 2/8（1.03189/1.04534 原始保留）、
  paired cross 0/8；门禁未切换。

## CTest 核验
- 检查点契约组装 19/19（冻结身份 98ae549/
  build-b50/二进制 sha256 入
  ctest_frozen_identity.txt；manifest 逐组
  attempt/起止/退出码/日志 sha256；心跳落盘）。
- unit PASS 3093.92s（1068 例）、stress PASS
  2.83s、rest16 16/16 PASS 23.04s、
  repeat_run1 attempt2 PASS（attempt1 VM 重启
  INTERRUPTED 不计 PASS）、repeat_run2 PASS、
  repeat_run3 attempt2 PASS（attempt1 VM 重启
  INTERRUPTED）。分段组装不宣称单次连续
  19/19；INTERRUPTED/历史红保留。

## 载体/交付核验
- [b50] 七载体 rejection-legal/pause/
  lifecycle 通过；[b17] 3/1594；
  [streaming]+[capacity] 10/726。
- 交付包 b50-98ae549 build/verify exit 0，
  manifest 哈希入证据；09/10 NOT VERIFIED，
  DELIVERED 0/4（exit 0 不算交付）。

## 其他
- clean build build-b50 290/290（头文件布局
  变更，batch-7 ABI 教训）。
- state_check 通过；零删除。
- 未碰 ~/workspace/weftforge-rush。
