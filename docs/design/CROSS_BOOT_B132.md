# CROSS_BOOT B132：证据链完整性只读审计 + 最小授权请求包

GPT 裁决 B131 PASS WITH CONDITIONS 批准 B132。零删除，
只读不提权、不装服务、不改启动/ICD、不真实重启。
审计对象：B129–B131 原始证据（不以结论文字替代原始
证据，逐项回原始日志核）。本批复核探针 22:37:23Z
exit0，boot 7bc7da80，Loader 2/1/1/-9，hook 0。

## 证据链完整性审计（逐项）
| # | 项 | 状态 | 原始证据（文件/字段） | 缺口 |
|---|---|---|---|---|
| 1 | boot 关联 | COMPLETE | B129/130/131/132 probe 日志各含 probe_utc+boot_id=7bc7da80；timing_freeze collect_utc+boot_id+btime 1797458804+uptime -s 22:06:44 | 无 |
| 2 | 首次缺失/在位 | COMPLETE | B129 probe 22:18:39 system_icd_state=MISSING exit2；B130 probe 22:23:09 VALID exit0；间隔 4m30s 原始时间戳可算 | 区间内无观测（结构性，见 #3） |
| 3 | +14m01s 依据 | INCOMPLETE | timing_freeze 原始 stat：目录 Birth 22:20:45.260、文件 .261、ctime .290、mtime 包时间；22:20:45−22:06:44=+14m01s 可复算 | birth 仅 upper inode 出现观测，非精确创建时间；B129 未记录目录存在与否，写入/copy-up/挂载可见不可区分（B131 CAUSE_UNKNOWN 不变） |
| 4 | 路径/摘要/manifest | COMPLETE | timing_freeze：8 系统 manifest 全路径+md5 表、用户 manifest 211B md5 66aa5880…、overlay upper=/run/hatch/overlay/upper fsync=volatile、/run tmpfs、home btrfs | 无（摘要为 md5，跨批一致性可核；非 sha256 强摘要，登记为口径限制不升级） |
| 5 | Loader 与文件分离 | COMPLETE | 各 probe 日志文件字段（present/state/md5）与 enumerate 四模式（default/system_only/user_only/none）分列；B129 文件 MISSING 时 system_only=-9、user_only=1；B130 起 2/1/1/-9 | Loader 缓存未测（B131 已登记，不宣称） |
| 6 | Hook 真实触发 | INCOMPLETE | hook 日志尾：末次运行 boot 3b9309a8 07:40:38Z profile 来源；本 boot 7bc7da80 条目 grep=0；各 probe hook_runs_this_boot=0 | 「本 boot 未触发」负证据完整；「真实自动触发成功」正证据 MISSING（27 次启动审计真实自动触发 0/27，B127）——正证据缺失故整体 INCOMPLETE |
| 7 | 探针关联 boot | COMPLETE | 探针输出自带 boot_id（B129–B132 四份一致 7bc7da80）；探针只读 fail-closed exit2 具名 MISSING 不修复（B129） | 无 |
| 8 | 依赖原始口径 | INCOMPLETE | 交接清单 8 项（B130 逐项表）与依赖 13 项（B131 DEP-01..13 结构化表）均有逐项原始登记 | 两套分母来源不同（8 交接 vs 13 依赖），DEP numerator 为类计数非逐项原始量；B129 计数 2/4/3/4 溯源到逐项表但类边界曾细化（UNKNOWN→NOT_ACCESSIBLE，B130 #4）。登记 `COUNT_PROVENANCE_INCOMPLETE`，保留 `COUNT_DEFINITION_UNRESOLVED`，不合并 |
| 9 | 原始日志可复核 | COMPLETE | B129/130/131 证据日志已提交 main（timing_freeze 随 fd57ad0），本批 audit 日志记录各文件 md5（9579e41d…/3aba0351…/ab69a723…/d3cc7981…）可复算对照 | 证据日志无独立 sha256 清单文件（md5 在本批 audit 日志内，口径限制登记） |

汇总：COMPLETE 6/9（1/2/4/5/7/9）、INCOMPLETE 3/9
（3/6/8）、MISSING 0/9（#6 正证据子项 MISSING）、
NOT_ACCESSIBLE 0/9、NOT_APPLICABLE 0/9。INCOMPLETE
三项均非客体内重复扫描可补：#3 需写入侧记录，
#6 需真实自动触发事件，#8 需统一计数定义裁决。

## 依赖口径保全（不合并）
交接清单 8 项：AVAILABLE 0、MISSING 3、NOT_ACCESSIBLE
3、OWNER_AUTHORIZATION_REQUIRED 2、NOT_APPLICABLE 0
（0/3/3/2/0，分母 8）。依赖 13 项：CONFIRMED_
SATISFIED 2/2、UNKNOWN 4/4、NOT_ACCESSIBLE 3/3、
OWNER_AUTHORIZATION_REQUIRED 4/4、UNMET 0、
NOT_APPLICABLE 0（分母 13）。两套不合并、不算统一
满足率，`COUNT_DEFINITION_UNRESOLVED` +
`COUNT_PROVENANCE_INCOMPLETE` 并存登记。未知/不可达/
待授权不计满足。

## 最小授权请求包（7 项，逐项）
每项：为什么 / 读什么 / 只读与否 / 回答什么问题 /
需何授权 / 阻塞哪项验收。未授权前一律不执行。

| # | 请求 | 为什么 | 读什么 | 只读 | 回答问题 | 授权 | 阻塞验收 |
|---|---|---|---|---|---|---|---|
| R1 | 宿主 provisioning 写入日志摘录 | #3 INCOMPLETE：birth 非创建时间，写入者/时刻客体内不可见 | 宿主侧 mesa/icd.d 写入记录（时刻/路径/触发源），脱敏摘录 | 是（宿主提供，客体只读对照） | +14m01s 是写入、copy-up 还是挂载可见；每 boot 是否写 | 宿主/所有者提供 | CROSS_BOOT 根因关闭；B/C READY 判定 |
| R2 | provisioning 触发/调度机制说明 | 五样本 2/5 在位、时刻分布无解释（+1m56s/+2m39s/+14m01s/缺失） | 触发条件/调度周期/失败重试说明文档 | 是 | 在位概率与延迟是否有界；缺失 boot 是否补写 | 宿主/所有者提供 | CROSS_BOOT 可靠性判定；方案 B/C 前提 |
| R3 | 启动控制者标识与宿主初始化说明 | PID1 无参数、控制者无标识（B128/B129 NOT_ACCESSIBLE） | 谁启动容器/PID1、初始化顺序、overlay upper 供给方式说明 | 是 | hook 应挂哪一层才有真实触发机会（#6 正证据） | 宿主/所有者提供 | 方案 B（hook 硬化）READY 判定 |
| R4 | 宿主持久层/镜像预装保证 | upper=/run tmpfs 易失已证，系统 ICD 持久性无保证 | 镜像 lower 清单或预装 mesa/icd.d 书面保证、upper 迁移承诺 | 是（清单/保证文件） | 系统级 ICD 能否跨重启自足 | 宿主/所有者提供 | 方案 C（镜像预装）READY；SYSTEM 持久性 |
| R5 | 系统级 unit/hook 安装授权 | 用户级三路由真实自动触发 0/27，系统级配置落易失 upper | 安装后只读探针+状态机核验（REGISTERED→PROBE_VERIFIED） | 否（安装为写操作，核验只读） | hook 能否在登录前真实触发并恢复 | 所有者授权+维护窗口 | 方案 B 实施；CROSS_BOOT 三条件之一（hook 成功） |
| R6 | 真实重启验证授权 | CROSS_BOOT 三条件（前后一致+hook 成功+Loader 发现）从未齐备 | 重启前后探针 exit/md5/devices/hook 日志对照 | 核验只读，重启本身为维护操作 | 跨重启一致性是否成立 | 所有者授权+维护窗口 | CROSS_BOOT VERIFIED（唯一路径） |
| R7 | 真实 GPU（Iris Xe）测试授权 | 09 四载体 NOT VERIFIED，lavapipe 不替代 | IRIS_XE_GPU_TEST_PLAN_B97 计划内画质/性能记录 | 否（所有者 PC 上运行） | 09 真硬件基线 | 所有者授权 | 载体 09；DELIVERED 0/4 解除条件之一 |

最小性：R1–R4 为信息请求（只读、不改任何状态），
任一到达即可推进对应判定；R5/R6/R7 为所有者保留
授权，不打包索取、不预设同意。正式资产交付（台账
PENDING）与逐类 Win32 证据不在本包（另行解除）。

## 登记与状态
`GUEST_SIDE_REINVESTIGATION_NOT_JUSTIFIED_WITHOUT_
NEW_EVIDENCE`：客体内候选已穷尽（B127–B129），
证据链 INCOMPLETE 三项均需外部证据/事件/裁决，
无新外部证据不重复扫描、不重开客体侧调查。
CROSS_BOOT OPEN + `BLOCKED_PENDING_EXTERNAL_
CONTROL_PLANE_EVIDENCE`。B `NOT_READY_BLOCKED_BY_
STARTUP_CONTROL_ACCESS`、C `NOT_READY_BLOCKED_BY_
HOST_INFORMATION` 不升级。方案 A 用户级 manifest
现行唯一跨重启自足路径不变。
