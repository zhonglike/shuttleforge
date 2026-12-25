# CROSS_BOOT B135：8 处重复逐项明细 + 类别交叉矩阵 + 双视图

GPT 裁决 B134 PASS WITH CONDITIONS 批准 B135。零删除，
只读，不提权、不装服务、不改启动/ICD、不真实重启、
不自行外发。单次只读探针保全 22:58:34Z exit0，同 boot
7bc7da80，Loader 2/1/1/-9，hook_runs_this_boot=0。
映射来源 B133 显式登记（#1→DEP-03、#2→DEP-07、
#3→DEP-08、#4→DEP-04、#5→DEP-05、#6→DEP-09 近似、
#7→DEP-10、#8→DEP-12；依赖独有 DEP-01/02/06/11/13）。
来源 md5 见 evidence/m7_batch135/duplicate_audit.log。

## 身份判定准则（先于逐项结论）
`CONFIRMED_DUPLICATE` 须同时满足：① B133 显式映射；
② 同一底层对象或同一动作；③ 同一授权/核验路径。
名称或路径相似不直接认定同对象。对象粒度不同
（证据记录 vs 行为保证、证明 vs 层本身、具体承诺 vs
宽泛供给）不确认，分别登记疑似/无法确认/非重复相似，
并统一标 `OVERLAP_IDENTITY_UNRESOLVED`，待 GPT 或外部
证据裁决，本批不擅自合并。

## 8 处重复逐项明细
字段：duplicate_id / source_category_a（交接 B130）/
source_category_b（依赖 B131）/ underlying_object_id /
original_count_a / original_count_b / overlap_evidence /
deduplication_status / evidence_reference。
original_count 为该项在原表类别中的计数位置（1 项）
及类别分子/分母，原样保全不改写。

| duplicate_id | source_category_a | source_category_b | underlying_object_id | original_count_a | original_count_b | overlap_evidence | deduplication_status | evidence_reference |
|---|---|---|---|---|---|---|---|---|
| DUP-01（#1↔DEP-03） | MISSING | UNKNOWN | provisioning 写入事件 | 1（MISSING 3/8 之一） | 1（UNKNOWN 4/4 之一） | #1 是写入记录（证据项），DEP-03 是每 boot 写入行为保证（依赖项）；同源事件但单位不同，记录存在≠行为成立 | IDENTITY_UNCONFIRMABLE + OVERLAP_IDENTITY_UNRESOLVED | B130 #1；B131 DEP-03；B133 映射 |
| DUP-02（#2↔DEP-07） | NOT_ACCESSIBLE | NOT_ACCESSIBLE | provisioning 触发/调度机制 | 1（3/8 之一） | 1（3/3 之一） | 同一机制对象、同一「客体内无接口」依据、同一 host_evidence 授权路径 | CONFIRMED_DUPLICATE | B130 #2；B131 DEP-07；B128/B129 |
| DUP-03（#3↔DEP-08） | NOT_ACCESSIBLE | NOT_ACCESSIBLE | 启动控制者标识 | 1（3/8 之一） | 1（3/3 之一） | 同一标识对象、同一 PID1 无参数观测、同一 host_evidence 路径 | CONFIRMED_DUPLICATE | B130 #3；B131 DEP-08 |
| DUP-04（#4↔DEP-04） | NOT_ACCESSIBLE | UNKNOWN | 宿主初始化方式 | 1（3/8 之一） | 1（4/4 之一） | B134 显式登记同项异类（类边界细化）；同一对象、类别定义不同 | CONFIRMED_DUPLICATE（类别不一致保全） | B130 #4；B131 DEP-04；B134 B 节第 3 条 |
| DUP-05（#5↔DEP-05） | MISSING | UNKNOWN | 宿主持久层 | 1（3/8 之一） | 1（4/4 之一） | #5 是持久层证明（证据项），DEP-05 是持久层本身（依赖项）；疑似同源但证明≠层存在，粒度未裁决 | SUSPECTED_OVERLAP + OVERLAP_IDENTITY_UNRESOLVED | B130 #5；B131 DEP-05 |
| DUP-06（#6↔DEP-09） | MISSING | NOT_ACCESSIBLE | 镜像预装保证 / 宿主配合供给 | 1（3/8 之一） | 1（3/3 之一） | B133 标注近似映射；#6 是具体预装承诺，DEP-09 是宽泛配合供给，包含关系未证明，主题相似不等于同对象 | NON_DUPLICATE_SIMILAR + OVERLAP_IDENTITY_UNRESOLVED | B130 #6；B131 DEP-09；B133 近似映射注 |
| DUP-07（#7↔DEP-10） | OWNER_AUTHORIZATION_REQUIRED | OWNER_AUTHORIZATION_REQUIRED | 系统级 unit/hook 安装动作 | 1（2/8 之一） | 1（4/4 之一） | 同一安装动作、同一所有者授权+维护窗口路径、同一 B 类 NOT_READY 依据 | CONFIRMED_DUPLICATE | B130 #7；B131 DEP-10 |
| DUP-08（#8↔DEP-12） | OWNER_AUTHORIZATION_REQUIRED | OWNER_AUTHORIZATION_REQUIRED | 真实重启三条件验证 | 1（2/8 之一） | 1（4/4 之一） | 同一验证动作、同一三条件（前后一致+hook+Loader）、同一维护窗口授权 | CONFIRMED_DUPLICATE | B130 #8；B131 DEP-12 |

汇总：CONFIRMED_DUPLICATE 5（DUP-02/03/04/07/08）、
SUSPECTED_OVERLAP 1（DUP-05）、IDENTITY_UNCONFIRMABLE
1（DUP-01）、NON_DUPLICATE_SIMILAR 1（DUP-06）；
标 `OVERLAP_IDENTITY_UNRESOLVED` 共 3（DUP-01/05/06）。
B134「8 项重复计数」据此修正为：确认重复 5、未决 3，
不把 8 全部当已确认重复。

## 类别交叉矩阵（8 处映射，行=交接类别，列=依赖类别）
| 交接＼依赖 | CONFIRMED_SATISFIED | UNKNOWN | NOT_ACCESSIBLE | OWNER_AUTHORIZATION_REQUIRED | UNMET | NOT_APPLICABLE |
|---|---|---|---|---|---|---|
| AVAILABLE（0/8） | 0 | 0 | 0 | 0 | 0 | 0 |
| MISSING（3/8） | 0 | 2（DUP-01/05，未决） | 1（DUP-06，未决） | 0 | 0 | 0 |
| NOT_ACCESSIBLE（3/8） | 0 | 1（DUP-04，确认） | 2（DUP-02/03，确认） | 0 | 0 | 0 |
| OWNER_AUTHORIZATION_REQUIRED（2/8） | 0 | 0 | 0 | 2（DUP-07/08，确认） | 0 | 0 |
| NOT_APPLICABLE（0/8） | 0 | 0 | 0 | 0 | 0 | 0 |
矩阵合计 8，与映射数一致。未知身份 3 处（DUP-01/05/06）
在矩阵中标未决，不计入确认重复。依赖独有 5 项不在
矩阵内：CONFIRMED_SATISFIED 2（DEP-01/02）、UNKNOWN
1（DEP-06 正式资产）、OWNER_AUTHORIZATION_REQUIRED
2（DEP-11 系统 ICD 写入、DEP-13 真实 GPU）。

## 双视图（原始保全 + 分析去重）
原始统计视图（保全，不扣 8）：交接 8 项 AVAILABLE
0/8、MISSING 3/8、NOT_ACCESSIBLE 3/8、OWNER_
AUTHORIZATION_REQUIRED 2/8、NOT_APPLICABLE 0/8；
依赖 13 项 CONFIRMED_SATISFIED 2/2、UNKNOWN 4/4、
NOT_ACCESSIBLE 3/3、OWNER_AUTHORIZATION_REQUIRED
4/4、UNMET 0、NOT_APPLICABLE 0。两表分母定义不同
（总项数 8 vs 类别内项数），朴素合并 21 项不采用，
原始计数一字不改。
分析去重视图（仅明确身份证据记录差异）：仅确认重复
5 处计去重，合并宇宙唯一对象 21−5=16；未决 3 处
不扣减，若未来全部确认则降至 13（即依赖表本身），
若全部否定则维持 16，区间 13–16 仅作分析记录。
本视图不计算任何满足率，不替代原始视图，不作总体率
分母。`OVERALL_SATISFACTION_RATE=NOT_DEFINED` 保全，
`COUNT_DEFINITION_UNRESOLVED` + `COUNT_PROVENANCE_
INCOMPLETE` 保留，待 GPT 定义裁决。

## R1–R7 冻结与外部入口
REGISTERED 7/7、SENT/RECEIVED/APPROVED/EVIDENCE_
PROVIDED/REJECTED/NO_RESPONSE/NOT_APPLICABLE 均 0
（无发送记录不标 NO_RESPONSE/REJECTED），R1–R4
NOT_ACCESSIBLE 4/7，R5–R7 所有者保留未呈送未授权。
不自行外发。`NO_NEW_EXTERNAL_EVIDENCE`。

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
