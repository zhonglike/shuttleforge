# CROSS_BOOT B131：同 boot 时序冻结 + 原因分类 + 证据边界 + 依赖规范化

GPT 裁决 B130 PARTIAL PASS 批准 B131。零删除，只读，不提权、
不装服务、不改启动/ICD、不真实重启。引用 B123–B130 证据，
本批新采集 probe_real.log / timing_freeze.log（2026-12-16
22:29:35–38 UTC，同一 boot）。

## 同 boot 时序冻结（boot 7bc7da80-4b58-47ef-b1b7-76a4d66b7e36）
| 字段 | 冻结值 |
|---|---|
| boot ID | 7bc7da80-4b58-47ef-b1b7-76a4d66b7e36（/proc/sys/kernel/random/boot_id，三探针一致） |
| 启动基准来源 | uptime -s = 2026-12-16 22:06:44 UTC；/proc/stat btime=1797458804（同刻）。基准为客体内核时钟，非宿主时钟证明 |
| 首次不在位 | 22:18:39 UTC（B129 探针，boot+11m55s）system_icd_state=MISSING、system-only vkCreateInstance=-9 devices=0、probe exit2 fail-closed |
| 首次在位 | 22:23:09 UTC（B130 探针，boot+16m25s）135B/md5 d7239843…、default=2/system-only=1/user-only=1/none=-9、exit0 |
| 本批复核 | 22:29:35 UTC 探针 exit0，枚举 2/1/1/-9 不变，hook_runs_this_boot=0 |
| 探测间隔 | B129→B130 探针间隔 4m30s；无连续轮询，转变时刻仅知落在区间 (22:18:39, 22:23:09] |
| 路径/fs/挂载 | /usr/share/vulkan/icd.d/lvp_icd.json；/ 为 overlay（lowerdir=/sysroot, upperdir=/run/hatch/overlay/upper, fsync=volatile, metacopy=on），/run 为 tmpfs 1,638,168K；用户 manifest 在 <local-path> btrfs |
| 创建/修改时间 | 目录 birth 22:20:45.260 UTC、lvp 文件 birth 22:20:45.261、ctime 22:20:45.290、mtime 2026-10-26 20:00:07（包内时间保留）；用户文件 birth 2026-12-14 23:02:25、mtime 2026-12-16 05:24:16 |
| 摘要 manifest | 系统 8 manifest md5 全表见 timing_freeze.log（lvp d7239843299ba8bb644dd3fccbb18eef）；用户 md5 66aa58808cb4247aa7064d1277efe033 不变；valid_manifests=2、conflict=0 |
| Loader 发现 | B129：default=1（仅用户）/system-only=-9；B130/B131：default=2/system-only=1/user-only=1/none=-9。Loader 发现随文件在位状态变化 |
| 探测失败/权限/缓存 | B129 失败为具名 MISSING 非权限错误；目录 0755、文件 0644 可读，无 EACCES 记录；探针每次新进程枚举，无 Loader 缓存证据（缓存存在与否未测，不宣称）；atime 为 relatime 语义，不作时序证据 |

**+14m01s 口径**：22:20:45 − 22:06:44 = 14m01s，是 overlay
upper 中目录/文件 inode birth 相对启动基准的偏移，**不解释为
精确创建时间**：birth 只证明该 inode 在 upper 层于此时出现，
内容 mtime 为 2026-10-26 包时间，写入/copy-up/挂载可见三者
在 birth 上不可区分。转变时刻以区间表示：探针区间
(boot+11m55s, boot+16m25s]，birth 落在区间内（boot+14m01s）
仅作区间内观测点，不收窄为精确事件时刻。

## 原因分类（逐项支持/排除依据）
| 原因 | 判定 | 依据 |
|---|---|---|
| DELAYED_FILE_CREATION | 部分支持、未确认 | 目录+8 文件 birth 同一秒（22:20:45.260–.291）落在探针区间内，与延迟写入一致；但 birth 同样与 copy-up 一致，mtime 保留包时间，无写入者日志，不能单独确认 |
| MOUNT_OVERLAY_VISIBILITY | 不能排除 | upper 在 /run tmpfs、metacopy=on；客体内无挂载事件日志接口，挂载/upper 可见性变化与文件创建在观测上等价 |
| MANIFEST_VISIBILITY | 不能区分 | B129 探针只记录文件路径 MISSING，未记录目录是否存在；整目录缺失与单文件缺失不可区分（B122 样本为整目录不存在，本 boot 无此记录） |
| LOADER_DISCOVERY | 排除为唯一原因 | B129 文件 MISSING 与 system-only -9 同时发生，B130 文件在位后 system-only=1；Loader 发现跟随文件状态，非文件在位而 Loader 未发现 |
| POLLING_GAP | 结构性存在 | 探针间隔 4m30s、无连续轮询，转变只能区间定位；birth 是区间内观测点而非轮询收窄结果 |
| CAUSE_UNKNOWN | **总体判定** | DELAYED_FILE_CREATION / MOUNT_OVERLAY_VISIBILITY / MANIFEST_VISIBILITY 三者现有证据无法区分，按规则登记 CAUSE_UNKNOWN，不选边 |

## 证据边界表
| 证据 | 能支持 | 不能支持 |
|---|---|---|
| 文件存在/stat（birth/ctime/mtime/权限） | 探针时刻文件在位与否；upper inode 出现时刻区间内观测点；权限可读 | 写入者/触发机制；内容创建时间；下 boot 在位；持久性 |
| manifest 内容/摘要（md5/size/api_version） | 内容与已知 mesa manifest 一致；8 manifest 齐备；用户/系统双源身份 | 来源供给链；写入路径；跨 boot 一致性保证 |
| Loader 枚举（default/system/user/none） | 探针时刻 Loader 发现与设备枚举结果；双注册 devices=2 | 文件何时出现；枚举失败的根因层级（文件 vs 挂载）；真实 GPU |
| 同 boot 序列（缺失→在位三探针） | 同一 boot 内状态转变发生于探针区间内；非我方 hook（hook_runs=0） | 转变精确时刻；每 boot 必然在位；转变机制 |
| 摘要跨批一致（用户 md5 五 boot 不变等） | 用户 manifest 持久源；系统 manifest 内容稳定 | 系统侧持久层存在；provisioning 每 boot 执行 |

## 依赖清单规范化（结构化字段，分母不合并）
字段：dependency_id / category / numerator / denominator /
evidence_ref / access / authorization / verification。
category 取值区分：CONFIRMED_SATISFIED（确认满足）/
UNMET（未满足）/ UNKNOWN（未知）/ NOT_ACCESSIBLE（不可达）/
NOT_APPLICABLE（不适用）/ OWNER_AUTHORIZATION_REQUIRED
（待授权）。numerator/denominator 为该 category 内计数，
**不合并分母、不合成统一满足率**；无统一模型，保留
`COUNT_DEFINITION_UNRESOLVED`。
| dependency_id | category | num/den | evidence_ref | access | authorization | verification |
|---|---|---|---|---|---|---|
| DEP-01 用户 manifest 持久源 | CONFIRMED_SATISFIED | 2/2 | B130/B131 probe md5 66aa5880… user-only=1 | guest_read | none | read_only_probe |
| DEP-02 探针 fail-closed | CONFIRMED_SATISFIED | 2/2 | B129 exit2 具名 MISSING；B131 exit0 | guest_read | none | read_only_probe |
| DEP-03 provisioning 每 boot 写入 | UNKNOWN | 4/4 | B130 延迟在位观测；B131 CAUSE_UNKNOWN | guest_partial | host_evidence | pending_external |
| DEP-04 宿主初始化方式 | UNKNOWN | 4/4 | B128/B129 不可观测 | none | host_evidence | pending_external |
| DEP-05 宿主持久层 | UNKNOWN | 4/4 | upper tmpfs 易失已证，持久层未证 | guest_partial | host_evidence | pending_external |
| DEP-06 正式资产交付 | UNKNOWN | 4/4 | 台账 B131 PENDING，正式 0/4 | guest_read | asset_delivery | ledger_check |
| DEP-07 provisioning 触发机制 | NOT_ACCESSIBLE | 3/3 | B128/B129 客体内无接口 | none | host_evidence | pending_external |
| DEP-08 启动控制者标识 | NOT_ACCESSIBLE | 3/3 | PID1 无参数、控制者无标识 | none | host_evidence | pending_external |
| DEP-09 宿主配合供给 | NOT_ACCESSIBLE | 3/3 | B129 登记 | none | host_evidence | pending_external |
| DEP-10 系统级 unit/hook 安装 | OWNER_AUTHORIZATION_REQUIRED | 4/4 | B 类 NOT_READY（下） | guest_write_blocked | owner | pending_authorization |
| DEP-11 系统 ICD 写入 | OWNER_AUTHORIZATION_REQUIRED | 4/4 | 未授权不写系统目录 | guest_write_blocked | owner | pending_authorization |
| DEP-12 真实重启验证 | OWNER_AUTHORIZATION_REQUIRED | 4/4 | 三条件从未齐备 | none | owner_maintenance_window | pending_authorization |
| DEP-13 真实 GPU 09 | OWNER_AUTHORIZATION_REQUIRED | 4/4 | 无 /dev/dri，Iris Xe 计划未执行 | none | owner | pending_authorization |
本批 UNMET 0 项、NOT_APPLICABLE 0 项（无登记项落入，不虚构）。
满足仅 CONFIRMED_SATISFIED 2 项；UNKNOWN/NOT_ACCESSIBLE/
待授权一律不计满足。

## 外部阻塞与方案状态
本批无新外部源到达：`NO_NEW_EXTERNAL_EVIDENCE`。B130 交接
清单 8 项分类不变（AVAILABLE 0/8、MISSING 3/8、
NOT_ACCESSIBLE 3/8、OWNER_AUTHORIZATION_REQUIRED 2/8）。
方案 B `NOT_READY_BLOCKED_BY_STARTUP_CONTROL_ACCESS`、
方案 C `NOT_READY_BLOCKED_BY_HOST_INFORMATION`，不升级。
CROSS_BOOT 仍 OPEN +
`BLOCKED_PENDING_EXTERNAL_CONTROL_PLANE_EVIDENCE`。

## 债务保全
DELIVERED 0/4，正式资产 0/4，音频证据 0，09 BLOCKED 待授权，
逐类 Win32 NOT VERIFIED。O4 16/48 vs 17/48、噪声 4.41 倍、
cpu +0.56% 未排除、1.01 冻结。Snapshot 7.09ms/EVIDENCE
GAP OPEN。
