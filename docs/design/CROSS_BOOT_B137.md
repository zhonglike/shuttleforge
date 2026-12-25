# CROSS_BOOT B137：DUP-01/05/06 独立审查 + 阶段收口

GPT 裁决 B136 PASS WITH CONDITIONS 批准 B137。零删除，
只读，不提权、不装服务、不改启动/ICD、不真实重启、
不自行外发。单次只读探针 23:08:11Z exit0，同 boot
7bc7da80，Loader 2/1/1/-9，hook_runs_this_boot=0。
独立审查不沿用 B136 结论作证据，逐项重查合法只读
来源后判定；名称/文件/时间/位置相似不确认身份。

## 合法只读来源覆盖与 EVIDENCE_PATH_EXHAUSTED
已查来源（覆盖）：① 设计文档 CROSS_BOOT_B125–B136
共 12 份（md5 核 B130 086e0062…/B131 dc9b1488…/
B133 57522d2e…/B135 7f9d4351…/B136 fcdf5db6…）；
② 批次报告与证据日志（design+reports md 内
DEP-03/05/09 各命中 5 文件、DUP-01/05/06 各 4 文件）；
③ 客体文件系统只读观测（系统/用户 manifest、hook、
overlay/tmpfs，B123/B130 及本批探针）；④ 只读探针
tools/icd_cross_boot_probe.py 本批 exit0。
未查且不可查：宿主控制面日志/镜像定义/供给范围
（R1/R4，NOT_ACCESSIBLE，未呈送未授权）、所有者
保留 R5–R7。客体侧合法只读路径已穷尽：
`EVIDENCE_PATH_EXHAUSTED`（限客体侧；外部 R1/R4
路径未发送、未穷尽，不宣称外部穷尽）。
证据可达性分类：不存在 / 不可访问 / 来源未知 /
需授权 / 已检查不足，逐项标注如下。

## DUP-01 独立审查 → INSUFFICIENT_EVIDENCE
- 对象 ID/类别：交接#1 MISSING「provisioning 写入
  记录」↔ DEP-03 UNKNOWN「provisioning 每 boot 写入」。
- 计数位置：#1 为 MISSING 3/8 之一（分母 8）；
  DEP-03 为 UNKNOWN 4/4 之一。
- 状态：OVERLAP_IDENTITY_UNRESOLVED，未扣减。
- 已检查证据引用：B130 birth 时间戳观测（B106
  +2m39s/B124 +1m56s/B130 +14m01s）、B131 证据边界
  （birth 仅支持 upper inode 出现）、本批探针
  manifest md5 d7239843…/66aa5880…。
- 缺失关键证据：写入日志对象本身、写入者/触发源、
  「记录项 vs 行为保证项」计数单位定义。
- 可达性：日志对象在客体**不存在**；写入者
  **来源未知**；宿主日志**需授权**（R1 未呈送）；
  单位定义待 GPT 裁决，非客体证据可决。
- 合法只读来源：上列 ①–④ 全查，无新证据。
- 授权：R1 REGISTERED 未发送；不自行外发。
- 最终判定依据：无记录对象可比对、无单位定义，
  既不能 CONFIRMED_DUPLICATE，也不能
  CONFIRMED_NON_DUPLICATE（同源事件未排除）。
  `INSUFFICIENT_EVIDENCE`，外部子状态
  BLOCKED_PENDING_EXTERNAL_EVIDENCE（R1）。

## DUP-05 独立审查 → UNRESOLVED
- 对象 ID/类别：交接#5 MISSING「宿主持久层证明」
  ↔ DEP-05 UNKNOWN「宿主持久层」。
- 计数位置：#5 MISSING 3/8 之一；DEP-05 UNKNOWN
  4/4 之一。状态 OVERLAP_IDENTITY_UNRESOLVED。
- 已检查证据引用：B123/B130 upper=/run tmpfs 易失、
  home btrfs 持久；两表同指未证对象「宿主持久层」。
- 缺失关键证据：「证明（证据项）vs 层本身（实体
  项）」计数单位定义；层存在证明本身亦缺。
- 可达性：客体证据**已检查不足**（到定义层为止）；
  层说明**需授权**（R4）；单位定义待 GPT 裁决，
  R4 即使到达也只能决层存在、不能决计数身份。
- 合法只读来源：①–④ 全查，无新证据。
- 授权：R4 REGISTERED 未发送。
- 最终判定依据：底层同指、冲突在单位定义而非
  证据缺失。`UNRESOLVED`。

## DUP-06 独立审查 → INSUFFICIENT_EVIDENCE
- 对象 ID/类别：交接#6 MISSING「镜像预装 mesa/icd.d
  保证」↔ DEP-09 NOT_ACCESSIBLE「宿主配合供给」。
- 计数位置：#6 MISSING 3/8 之一；DEP-09
  NOT_ACCESSIBLE 3/3 之一。状态同上未扣减。
- 已检查证据引用：B123/B128 镜像 lower 无 icd.d；
  B133「近似映射」标注；B129/B131 DEP-09 仅一行
  登记（host_evidence/pending_external），无范围
  定义文本（本批 grep 复核）。
- 缺失关键证据：DEP-09 供给范围定义（仅预装还是
  涵盖写入/持久层）、包含/等同关系证明。
- 可达性：范围定义**来源未知**；宿主说明**需授权**
  （R4）；客体侧**已检查不足**。
- 合法只读来源：①–④ 全查，无新证据。
- 授权：R4 REGISTERED 未发送。
- 最终判定依据：定义缺失，既不能确认重复，也不能
  确认非重复。`INSUFFICIENT_EVIDENCE`，外部子状态
  BLOCKED_PENDING_EXTERNAL_EVIDENCE（R4）。

汇总：CONFIRMED_DUPLICATE 0、CONFIRMED_NON_
DUPLICATE 0、UNRESOLVED 1（DUP-05）、INSUFFICIENT_
EVIDENCE 2（DUP-01/06），与 B136 一致但为独立
重查结果，非沿用。

## 区间 13–16 假设逐项/传递性/双视图回归
- 假设逐项：未决 3 处确认重复数 k=0/1/2/3 →
  唯一对象 16/15/14/13，组合数 1/3/3/1，共 8 种。
  16 需三处全非重复；15 恰一处重复；14 恰二处；
  13 三处全重复且跨对无包含。当前无一条件满足，
  保留区间 13–16，不取中点。
- 传递性：条目层三对互斥（#1/#5/#6、DEP-03/05/09
  互异），每对至多扣 1、同一底层对象至多扣 1 次，
  无多次扣减；对象层风险保留——DEP-09 若涵盖
  DEP-03/05 对象，对象层下限可能低于条目层 13，
  未证明，13 为条件性下限。
- 双视图一致性回归：原始视图交接 0/3/3/2/0 分母 8，
  依赖 2/2、4/4、3/3、4/4，一字不改；分析视图
  16∈[13,16] 仅扣确认 5（DUP-02/03/04/07/08）。
  核对矩阵 8=5+3、依赖独有 5+映射 8=13、
  16=13+3、13=13+0，算术自洽，回归 PASS。
- `OVERALL_SATISFACTION_RATE=NOT_DEFINED`，
  `COUNT_DEFINITION_UNRESOLVED` 保留。

## 阶段收口判定
无新外部证据、客体侧合法只读路径穷尽、未决 3 项
独立审查完成、区间与双视图回归自洽。阶段收口：
`DUPLICATE_AUDIT=CLOSED_WITH_UNRESOLVED_ITEMS`。
收口不等于身份确认：DUP-01/05/06 仍未决，区间
13–16 保留，总体率 NOT_DEFINED。重开条件：GPT
计数单位/DEP-09 范围裁决，或 R1/R4 外部证据到达，
或 R5–R7 授权。无新证据不重复客体扫描/身份判定。

## R1–R7 与登记保全
R1–R7 冻结：REGISTERED 7/7，SENT/RECEIVED/
APPROVED/EVIDENCE_PROVIDED/REJECTED/NO_RESPONSE/
NOT_APPLICABLE 均 0，R1–R4 NOT_ACCESSIBLE 4/7，
R5–R7 所有者保留未呈送未授权。`NO_NEW_EXTERNAL_
EVIDENCE`。CROSS_BOOT OPEN +
BLOCKED_PENDING_EXTERNAL_CONTROL_PLANE_EVIDENCE。
B NOT_READY_BLOCKED_BY_STARTUP_CONTROL_ACCESS、
C NOT_READY_BLOCKED_BY_HOST_INFORMATION 不升级。
方案 A 用户级 manifest 现行唯一跨重启自足路径。
DELIVERED 0/4，正式资产 0/4，音频证据 0，09
BLOCKED，逐类 Win32 NOT VERIFIED。O4 16/48 vs
17/48、噪声 4.41 倍、cpu +0.56% 未排除、1.01
冻结。Snapshot 7.09ms/EVIDENCE GAP OPEN。
