# CROSS_BOOT B136：未决 3 项逐项复核 + 唯一对象 13–16 区间审计

GPT 裁决 B135 PASS WITH CONDITIONS 批准 B136。零删除，
只读，不提权、不装服务、不改启动/ICD、不真实重启、
不自行外发。单次只读探针保全 23:03:12Z exit0，同 boot
7bc7da80，Loader 2/1/1/-9，hook_runs_this_boot=0。
判定分类：CONFIRMED_DUPLICATE / CONFIRMED_NON_
DUPLICATE / UNRESOLVED / INSUFFICIENT_EVIDENCE。
名称、文件、时间、位置相似不作为身份确认依据；
B133 映射仅作候选配对来源，不作身份证明。

## 未决 3 项逐项复核
字段：duplicate_id / 类别对象 ID（交接 B130 ↔ 依赖
B131）/ 原始计数位置 / 已有证据 / 缺失身份证据 /
合法补充 / 判定 / 理由 / 区间影响。

### DUP-01（交接#1 ↔ DEP-03）INSUFFICIENT_EVIDENCE
- 类别对象：#1 MISSING「provisioning 写入记录（何时
  写 mesa/icd.d）」↔ DEP-03 UNKNOWN「provisioning
  每 boot 写入」。
- 原始计数位置：#1 为 MISSING 3/8 之一（交接分母
  8）；DEP-03 为 UNKNOWN 4/4 之一（依赖类别内分母）。
- 已有证据：客体仅见结果 birth 时间戳（B106
  +2m39s / B124 +1m56s / B130 boot +14m01s）与
  manifest md5；B131 证据边界表已登记 birth 仅支持
  「upper inode 出现观测」，不支持写入者/触发/每
  boot 保证。
- 缺失身份证据：① 写入日志本身（记录对象不存在于
  客体）；② 「证据记录项」与「每 boot 行为保证项」
  是否同一计数单位的定义裁决。单次写入记录即使
  存在，也只证明该次事件，不证明每 boot 普遍行为；
  两项所指一为记录、一为行为，单位不同。
- 合法补充：R1 宿主侧写入日志摘录（只读，含时刻/
  路径/触发源）+ GPT 计数单位定义裁决；客体不提权、
  不自行外发。
- 判定理由：既无记录对象可比对，也无单位定义，
  不能确认重复；但同源事件关系未被排除，也不能
  确认非重复。`INSUFFICIENT_EVIDENCE`，保留
  `OVERLAP_IDENTITY_UNRESOLVED`。
- 区间影响：若未来确认重复，唯一对象 −1；确认
  非重复则 0。本批不扣减。

### DUP-05（交接#5 ↔ DEP-05）UNRESOLVED
- 类别对象：#5 MISSING「宿主持久层证明（镜像/upper
  迁移目标）」↔ DEP-05 UNKNOWN「宿主持久层」。
- 原始计数位置：#5 为 MISSING 3/8 之一；DEP-05 为
  UNKNOWN 4/4 之一。
- 已有证据：upper=/run tmpfs 易失已证、home btrfs
  持久已证（B123/B130）；持久层本身未证，两表均
  登记同一未证对象「宿主持久层」。
- 缺失身份证据：#5 所指为「证明」（证据项），
  DEP-05 所指为「层本身」（依赖项）；底层对象同名
  同指，但计数单位一为证据、一为实体，是否构成
  重复计数取决于计数定义，非客体证据可决。
- 合法补充：R4 宿主持久层说明（只读）可决层存在
  与否，但不能决计数身份；仍须 GPT 定义裁决
  「证据项与实体项是否同一计数对象」。
- 判定理由：证据齐备到定义层为止，冲突在单位
  定义而非证据缺失。`UNRESOLVED`，保留
  `OVERLAP_IDENTITY_UNRESOLVED`。
- 区间影响：确认重复 −1，确认非重复 0。本批不扣。

### DUP-06（交接#6 ↔ DEP-09）INSUFFICIENT_EVIDENCE
- 类别对象：#6 MISSING「镜像预装 mesa/icd.d 保证」
  ↔ DEP-09 NOT_ACCESSIBLE「宿主配合供给」。
- 原始计数位置：#6 为 MISSING 3/8 之一；DEP-09 为
  NOT_ACCESSIBLE 3/3 之一。
- 已有证据：镜像 lower 无 icd.d（B123/B128）；
  B133 映射明确标注「近似映射」；DEP-09 仅 B129
  登记一行，无范围定义文本。
- 缺失身份证据：DEP-09「配合供给」的范围定义
  缺失——是否仅指镜像预装、还是涵盖 provisioning
  写入/持久层等更宽供给，未证明；#6 具体承诺与
  DEP-09 宽泛供给的包含/等同关系无据。主题相似
  不等于同对象。
- 合法补充：R4 宿主侧镜像预装保证/供给范围说明
  （只读）+ DEP-09 定义补登后重审；客体不推断。
- 判定理由：定义证据缺失，既不能确认重复，也
  不能确认非重复（若 DEP-09 范围恰为预装供给，
  则可能重复）。`INSUFFICIENT_EVIDENCE`，保留
  `OVERLAP_IDENTITY_UNRESOLVED`。
- 区间影响：确认重复 −1，确认非重复 0。本批不扣。

汇总：CONFIRMED_DUPLICATE 0（本批新增）、CONFIRMED_
NON_DUPLICATE 0、UNRESOLVED 1（DUP-05）、
INSUFFICIENT_EVIDENCE 2（DUP-01/06）。未决 3 处
维持未决，不以名称/文件/时间/位置强行确认。

## 唯一对象 13–16 区间审计
- 原始计数：交接 8 + 依赖 13 = 21（朴素合并数，
  原始视图不采用、不作分母）。
- 5 确认影响：DUP-02/03/04/07/08 各 −1，合计 −5，
  分析视图唯一对象 21−5=16。五对交接项（#2/#3/#4/
  #7/#8）与依赖项（DEP-07/08/04/10/12）互不重叠，
  扣减互不干扰。
- 3 未决不同判定影响：每确认一处 −1。8 种组合：
  确认 0 处→16（1 种）；1 处→15（3 种）；2 处→14
  （3 种）；3 处→13（1 种）。
- 传递性重叠防多次扣减：三对在条目层互斥（交接
  #1/#5/#6 互异、依赖 DEP-03/05/09 互异），条目层
  扣减独立、不会对同一条目重复扣减。但对象层存在
  传递风险：若 DEP-09 宽泛供给实际涵盖 DEP-03
  写入行为与 DEP-05 持久层对象，则依赖表内部对象
  已重叠，对象层唯一数下限 13 只是条目层下限
  （=依赖表 13 项本身），对象层可能更低，未证明。
  故 13 为条件性下限（条目层计数 + 跨对无包含），
  不宣称对象层绝对下限；扣减时每对至多扣 1、同一
  底层对象至多扣 1 次，防多次扣减。
- 13–16 各自证据条件：16 需三处全确认非重复
  （单位定义裁决为不同对象 + DEP-09 范围证明与
  #6 不等同）；15 需恰一处确认重复、余二确认
  非重复；14 需恰二处确认重复；13 需三处全确认
  重复且跨对无包含。当前证据一项条件均未满足，
  无法证明单值，保留区间 13–16，不取中点、不算率。

## 双视图一致性
原始视图：交接 AVAILABLE 0/8、MISSING 3/8、NOT_
ACCESSIBLE 3/8、OWNER_AUTHORIZATION_REQUIRED 2/8、
NOT_APPLICABLE 0/8；依赖 CONFIRMED_SATISFIED 2/2、
UNKNOWN 4/4、NOT_ACCESSIBLE 3/3、OWNER_
AUTHORIZATION_REQUIRED 4/4、UNMET 0、NOT_APPLICABLE
0。分析去重视图：16（区间 13–16），仅扣确认 5。
一致性核对：交叉矩阵合计 8=确认 5+未决 3；依赖
独有 5 + 映射 8 = 依赖 13；交接 8 项全在映射内；
16=13（依赖）+3（未决交接项至多各成唯一对象），
13=13+0，两视图算术自洽。原始计数一字不改，
分析视图不替代原始视图、不作总体率分母。
`OVERALL_SATISFACTION_RATE=NOT_DEFINED` 保全，
`COUNT_DEFINITION_UNRESOLVED` 保留。

## R1–R7 与外部入口
状态冻结无新证据：REGISTERED 7/7、SENT/RECEIVED/
APPROVED/EVIDENCE_PROVIDED/REJECTED/NO_RESPONSE/
NOT_APPLICABLE 均 0，R1–R4 NOT_ACCESSIBLE 4/7，
R5–R7 所有者保留未呈送未授权。不自行外发。
`NO_NEW_EXTERNAL_EVIDENCE`。

## 登记与债务保全
CROSS_BOOT OPEN + `BLOCKED_PENDING_EXTERNAL_
CONTROL_PLANE_EVIDENCE`。B `NOT_READY_BLOCKED_BY_
STARTUP_CONTROL_ACCESS`、C `NOT_READY_BLOCKED_BY_
HOST_INFORMATION` 不升级。方案 A 用户级 manifest
现行唯一跨重启自足路径。DELIVERED 0/4，正式资产
0/4，音频证据 0，09 BLOCKED，逐类 Win32 NOT
VERIFIED。O4 16/48 vs 17/48、噪声 4.41 倍、cpu
+0.56% 未排除、1.01 冻结。Snapshot 7.09ms/
EVIDENCE GAP OPEN。
