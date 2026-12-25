# CROSS_BOOT B139：外部证据依赖可执行性审查

GPT 裁决 B138 PASS WITH CONDITIONS 批准 B139。零删除，
只读，不提权、不装服务、不改宿主/启动/ICD、不真实
重启、不自行外发、不重复已穷尽客体调查。单次探针
23:15:30Z exit0，同 boot 7bc7da80，Loader 2/1/1/-9，
hook_runs_this_boot=0。同 boot 在位不等于跨 boot
持久性。新来源核查（external_path_audit.log）：
B138 证据提交 404cb4f 后新提交 0、新设计/报告 0、
同 boot 未变、/run/user 不存在、无 user bus、
cron spool 不存在、PID1=systemd、
detect-virt=systemd-nspawn。无新合法只读来源出现，
`NO_NEW_EXTERNAL_EVIDENCE`。

## 外部路径五态（不合并为笼统 BLOCKED）
1. 来源不存在；2. 来源存在但不可访问；
3. 来源需要所有者授权；4. 来源可访问但证据不足；
5. 来源已经提供可复核证据。本批五态落点：
- 态5：0 项。无任何 R 项证据到达。
- 态3：R5/R6/R7（所有者保留，未呈送未授权）。
- 态2：R1–R4 宿主渠道 NOT_ACCESSIBLE（无宿主
  通道：/run/user 与 user bus 缺失、控制者无标识）。
- 态1/来源未知：DUP-01 写入日志对象与写入者、
  DUP-06 DEP-09 范围定义——客体内不存在，宿主侧
  存在性未证，不宣称「不存在」为已证事实。
- 态4：DUP-05 已检查证据可访问但不足到定义层；
  R4 即使到达也只能决层存在、不能决计数身份。
`EVIDENCE_PATH_EXHAUSTED=OBJECT_SIDE_ONLY` 保全，
不扩大为宿主穷尽/控制面不可访问已证/授权全失败。

## 三项未决逐项（状态保全，无新证据不改判定）
### DUP-01 → OPEN + BLOCKED_EXTERNAL_EVIDENCE
- 对象：交接#1「provisioning 写入记录」↔ DEP-03
  「provisioning 每 boot 写入」；判定
  INSUFFICIENT_EVIDENCE 保全，未扣减。
- 当前证据/来源：B130 birth 观测、B131 边界、
  探针 manifest md5 d7239843…/66aa5880…（客体侧）。
- 缺失：写入日志对象、写入者/触发源、记录 vs
  行为计数单位定义。
- 新合法只读来源：无（本批核查 0）。可访问性：
  R1 宿主日志态2+来源未知；单位定义属 GPT 裁决
  路径（可执行，未下达）。
- 下一步可执行：GPT 裁决计数单位；R1 摘录经宿主/
  所有者提供后只读对照。重审条件：两者齐备。

### DUP-05 → OPEN（定义层）
- 对象：交接#5「宿主持久层证明」↔ DEP-05
  「宿主持久层」；判定 UNRESOLVED 保全，未扣减。
- 当前证据/来源：B123/B130 upper=/run tmpfs 易失、
  home btrfs 持久（客体侧已检查，态4）。
- 缺失：「证明 vs 实体」计数单位定义；层存在
  证明亦缺（R4）。
- 新合法只读来源：无。决定项为 GPT 单位裁决；
  R4 到达仅决层存在子问题，不单独关闭。
- 下一步可执行：GPT 裁决单位定义。重审条件：
  单位裁决下达（R4 为辅证）。

### DUP-06 → OPEN + BLOCKED_EXTERNAL_EVIDENCE
- 对象：交接#6「镜像预装 mesa/icd.d 保证」↔
  DEP-09「宿主配合供给」；判定
  INSUFFICIENT_EVIDENCE 保全，未扣减。
- 当前证据/来源：B123/B128 镜像 lower 无 icd.d、
  B133 近似映射标注（客体侧）。
- 缺失：DEP-09 范围定义（来源未知）、包含/等同
  证明。
- 新合法只读来源：无。R4 范围说明态2；GPT 范围
  裁决为替代可执行路径（未下达）。
- 下一步可执行：GPT 裁决 DEP-09 范围，或 R4
  说明到达。重审条件：能区分包含/等同/互斥。

汇总：确认重复新增 0、确认非重复 0、未决 3；
BLOCKED_EXTERNAL_EVIDENCE 不改写 REJECTED/CLOSED。

## CROSS_BOOT 独立审查与责任边界
`CROSS_BOOT=OPEN` +
BLOCKED_PENDING_EXTERNAL_CONTROL_PLANE_EVIDENCE；
`NO_NEW_EXTERNAL_EVIDENCE`。B
NOT_READY_BLOCKED_BY_STARTUP_CONTROL_ACCESS、
C NOT_READY_BLOCKED_BY_HOST_INFORMATION 不升级。
方案 A 用户级 manifest 现行唯一跨重启自足路径。
证据链缺口：五样本 2/5、延迟 +14m01s
CAUSE_UNKNOWN、hook 0/27、审计 6/9；探针 16/16、
条件矩阵 22/22 已 VERIFIED（限范围）。
责任边界：客体侧已穷尽（身份判定/来源扫描/状态
登记）；宿主控制平面负责写入/触发/控制者/持久层
事实；所有者负责 R5–R7 授权；GPT 负责单位/范围
定义裁决。每项缺失责任/授权/验证：
- R1 写入日志摘录：宿主提供，只读对照验证
  时刻/路径/触发源与 birth 观测一致性。态2。
- R2 触发/调度说明：宿主提供，验证在位概率与
  延迟有界性。态2。
- R3 控制者/初始化说明：宿主提供，验证 hook
  挂载层级。态2。
- R4 持久层/预装保证：宿主提供清单/保证文件，
  验证 lower 清单与 upper 迁移承诺。态2。
- R5 系统级安装：所有者授权+维护窗口，安装后
  只读探针+状态机核验。态3。
- R6 真实重启：所有者授权+维护窗口，重启前后
  探针/md5/devices/hook 对照。态3。
- R7 Iris Xe GPU：所有者授权，按 B97 计划记录
  画质/性能。态3。
R1–R7 真实状态冻结：REGISTERED 7/7，SENT/
RECEIVED/APPROVED/EVIDENCE_PROVIDED/REJECTED/
NO_RESPONSE/NOT_APPLICABLE 均 0；R1–R4
NOT_ACCESSIBLE 未发送。REGISTERED 不等于已发送。

## 审计保全（引用完整性+映射一致性）
`DUPLICATE_AUDIT=CLOSED_WITH_UNRESOLVED_ITEMS`；
`UNIQUE_OBJECT_COUNT=CONDITIONAL_RANGE(13,16)`；
`OVERALL_SATISFACTION_RATE=NOT_DEFINED`，
`COUNT_DEFINITION_UNRESOLVED` 保留。确认 5
（DUP-02/03/04/07/08）引用保全（CROSS_BOOT_B135
md5 7f9d4351…），未决 3 依据保全（B137 md5
3f8b208a…、B138 md5 f7ef8805…）。原始视图交接
0/3/3/2/0 分母 8、依赖 2/2·4/4·3/3·4/4 合计
13、朴素合并 21 不采用；分析 16 仅扣确认 5，
k=0/1/2/3→16/15/14/13，13 条件性下限。映射
核对 PASS：8=5+3、5+8=13、16=13+3
（external_path_audit.log）。不重算确认关系、
不擅自判定未决、不选单一数字。

## 债务保全
Guard VERIFIED（限覆盖）、探针 16/16、条件矩阵
22/22、NOT_LOADED 根因 IDENTIFIED。正式资产
0/4、DELIVERED 0/4、音频证据 0、09 BLOCKED、
逐类 Win32 NOT VERIFIED。O4 16/48 vs 17/48、
噪声 4.41 倍、cpu +0.56% 未排除、1.01 冻结。
Snapshot 7.09ms/EVIDENCE GAP OPEN。配对三轮
50/50 RSS 912/848/876KB 仅观测（首跑链接失败
保留）。包 b139-404cb4f build/verify exit0
10/4、10/4、12/6、14/8。state_check exit0。
