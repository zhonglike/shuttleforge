# CROSS_BOOT B138：未决边界固化 + 流程/事实分离

GPT 裁决 B137 PARTIAL PASS 批准 B138。零删除，
只读，不提权、不装服务、不改启动/ICD、不真实重启、
不自行外发、不重复已穷尽的客体侧调查。单次只读
探针 23:12:06Z exit0，同 boot 7bc7da80，
Loader 2/1/1/-9，hook_runs_this_boot=0。同 boot
在位观察不等于跨 boot 持久性。

## 状态词表（五态严格区分）
- `CLOSED`：事实已确认关闭（本批三项均非此态）。
- `CLOSED_WITH_UNRESOLVED_ITEMS`：审计流程关闭，
  未决事实保留（DUPLICATE_AUDIT 本态）。
- `OPEN`：事实未决（DUP-01/05/06 身份、CROSS_BOOT）。
- `BLOCKED_EXTERNAL_EVIDENCE`：待外部证据
  （DUP-01←R1、DUP-06←R4、CROSS_BOOT 控制面）。
- `EVIDENCE_PATH_EXHAUSTED`：合法只读路径穷尽，
  本批限定 `OBJECT_SIDE_ONLY`（见下）。
流程关闭不改写为事实确认；三项未决不因审计关闭
自动认定重复或非重复。

## 三项未决逐项固化
### DUP-01 → OPEN + BLOCKED_EXTERNAL_EVIDENCE
- 对象：交接#1 MISSING「provisioning 写入记录」
  ↔ DEP-03 UNKNOWN「provisioning 每 boot 写入」。
- 已有证据：B130 birth 观测（B106 +2m39s/
  B124 +1m56s/B130 +14m01s）、B131 证据边界
  （birth 仅 upper inode 出现）、探针 manifest
  md5 d7239843…/66aa5880…。
- 缺失证据：写入日志对象、写入者/触发源、
  「记录项 vs 行为保证项」计数单位定义。
- 已尝试客体路径：设计 B125–B136 共 12 份、
  报告/证据 grep（DEP-03 命中 5 文件）、客体
  只读观测、探针 exit0（B137 全查，本批不重跑）。
- 穷尽依据：日志对象客体不存在、写入者来源
  未知，客体侧无可比对对象与单位定义。
- 宿主/外部依赖：R1 写入日志摘录（NOT_ACCESSIBLE
  未发送）+ GPT 单位定义裁决。
- 当前状态：INSUFFICIENT_EVIDENCE（判定保全），
  身份 OPEN，未扣减。
- 重开条件：R1 摘录到达（时刻/路径/触发源）
  且单位定义裁决下达，两者齐备才重估。

### DUP-05 → OPEN（定义层）
- 对象：交接#5 MISSING「宿主持久层证明」
  ↔ DEP-05 UNKNOWN「宿主持久层」。
- 已有证据：B123/B130 upper=/run tmpfs 易失、
  home btrfs 持久；两表同指未证对象「宿主持久层」。
- 缺失证据：「证明（证据项）vs 层本身（实体项）」
  计数单位定义；层存在证明本身亦缺。
- 已尝试客体路径：同上 ①–④（DEP-05 命中 5）。
- 穷尽依据：客体证据已检查不足到定义层为止；
  冲突在单位定义而非证据缺失，客体扫描无增益。
- 宿主/外部依赖：R4 持久层说明（NOT_ACCESSIBLE
  未发送）只能决层存在、不能决计数身份；
  决定项为 GPT 单位定义裁决。
- 当前状态：UNRESOLVED（判定保全），身份 OPEN，
  未扣减。非 BLOCKED_EXTERNAL_EVIDENCE 主态：
  外部证据到达亦不足以单独关闭。
- 重开条件：GPT 单位定义裁决；R4 到达仅作
  层存在子问题证据。

### DUP-06 → OPEN + BLOCKED_EXTERNAL_EVIDENCE
- 对象：交接#6 MISSING「镜像预装 mesa/icd.d
  保证」↔ DEP-09 NOT_ACCESSIBLE「宿主配合供给」。
- 已有证据：B123/B128 镜像 lower 无 icd.d；
  B133「近似映射」标注；B129/B131 DEP-09 仅
  一行登记，无范围定义文本（B137 grep 复核）。
- 缺失证据：DEP-09 供给范围定义（仅预装还是
  涵盖写入/持久层）、包含/等同关系证明。
- 已尝试客体路径：同上 ①–④（DEP-09 命中 5）。
- 穷尽依据：范围定义来源未知、客体已检查不足。
- 宿主/外部依赖：R4 镜像预装保证/范围说明
  （NOT_ACCESSIBLE 未发送）+ GPT 范围裁决。
- 当前状态：INSUFFICIENT_EVIDENCE（判定保全），
  身份 OPEN，未扣减。
- 重开条件：R4 范围说明到达或 GPT 范围裁决，
  且能区分包含/等同/互斥才重估。

汇总保全：确认重复新增 0、确认非重复 0、
UNRESOLVED 1、INSUFFICIENT_EVIDENCE 2；
OVERLAP_IDENTITY_UNRESOLVED 3 处保留。

## 审计保全与双视图映射完整性
`DUPLICATE_AUDIT=CLOSED_WITH_UNRESOLVED_ITEMS`；
`UNIQUE_OBJECT_COUNT=CONDITIONAL_RANGE(13,16)`；
`OVERALL_SATISFACTION_RATE=NOT_DEFINED`，
`COUNT_DEFINITION_UNRESOLVED` 保留。
- 确认 5 原始引用保全：DUP-02 触发、DUP-03
  控制者、DUP-04 宿主初始化、DUP-07 系统级
  安装、DUP-08 真实重启（B135 明细）。
- 未决 3 独立审查依据保全：B137 逐项记录
  （md5 3f8b208a…），本批固化不改判定。
- 原始视图：交接 0/3/3/2/0 分母 8，依赖
  2/2、4/4、3/3、4/4（合计 13），朴素合并
  21=8+13 不采用为正式统计。
- 分析视图：16 仅扣确认 5；k=0/1/2/3 →
  16/15/14/13（组合 1/3/3/1），13 条件性下限
  （三处全重复且跨对无包含；DEP-09 涵盖风险
  保留，对象层下限未证明）。
- 映射完整性核对（本批 boundary_audit.log）：
  矩阵 8=5+3、依赖独有 5+映射 8=13、
  16=13+3、13=13+0，算术自洽 PASS。分析性
  唯一对象数不升级为正式统计对象数。

## EVIDENCE_PATH_EXHAUSTED 边界
`EVIDENCE_PATH_EXHAUSTED=OBJECT_SIDE_ONLY`。
覆盖：设计 B125–B136 共 12 份、报告/证据
grep、客体只读观测、只读探针。不扩大解释为：
宿主侧路径穷尽、外部控制面不可访问、全部授权
路径失败、CROSS_BOOT 无法解决、未来证据不存在。
新合法只读来源可登记评估，不提权/装服务/改系统。

## CROSS_BOOT 独立债务与外部依赖
`CROSS_BOOT=OPEN` +
BLOCKED_PENDING_EXTERNAL_CONTROL_PLANE_EVIDENCE；
`NO_NEW_EXTERNAL_EVIDENCE`。B
NOT_READY_BLOCKED_BY_STARTUP_CONTROL_ACCESS、
C NOT_READY_BLOCKED_BY_HOST_INFORMATION 不升级。
方案 A 用户级 manifest 现行唯一跨重启自足路径。
证据链完整性清单：五样本 2/5 在位（B127）、
延迟在位 +14m01s CAUSE_UNKNOWN（B130/B131）、
hook 真实自动触发 0/27（B127）、探针 fail-closed
16/16（B125）、条件矩阵 22/22（B126）、证据
审计 6/9（B132）、本批探针同 boot 在位仅观测。
客体已穷尽：身份判定、来源扫描、状态机登记。
宿主依赖：写入者/触发/控制者/持久层（R1–R4）。
缺失分类：权限问题 R5–R7（所有者保留）；
访问问题 R1–R4（无宿主渠道 NOT_ACCESSIBLE）；
来源问题 DEP-09 范围/DUP-01 写入者（来源未知）；
尚未辨识 转变机制 CAUSE_UNKNOWN。
R1–R7 真实状态冻结：REGISTERED 7/7，SENT/
RECEIVED/APPROVED/EVIDENCE_PROVIDED/REJECTED/
NO_RESPONSE/NOT_APPLICABLE 均 0；R1–R4
NOT_ACCESSIBLE 4/7 未发送，R5–R7 所有者保留
未呈送未授权。REGISTERED 不等于已发送/批准。

## 债务保全
Guard VERIFIED（限覆盖范围）、探针 16/16、
条件矩阵 22/22、NOT_LOADED 根因 IDENTIFIED。
正式资产 0/4、DELIVERED 0/4、音频证据 0、
09 BLOCKED 待授权、逐类 Win32 NOT VERIFIED。
O4 16/48 vs 17/48、噪声 4.41 倍、cpu +0.56%
未排除、1.01 冻结。Snapshot 7.09ms/EVIDENCE
GAP OPEN。配对三轮 50/50 RSS 848/1016/976KB
仅观测。包 b138-35ada1f build/verify exit0
10/4、10/4、12/6、14/8。state_check exit0。
