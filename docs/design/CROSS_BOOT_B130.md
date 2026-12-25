# CROSS_BOOT B130：外部证据交接清单 + 依赖口径审计

GPT 裁决 B129 PARTIAL PASS 批准 B130。不重复 9 候选扫描，
引用 B123–B129 证据。零删除，不提权、不装服务、不改启动
配置/系统 ICD、不绕宿主、不真实重启。不推断宿主。

## 本批新观测（只读探针单次，证据 probe_real.log）
同 boot 7bc7da80（开机 2026-12-16 22:06:44 UTC）：B129 探针
22:18:39 UTC 系统 ICD MISSING；本批探针 22:23:09 UTC 系统
ICD 已在位（135B/md5 d7239843…/8 manifest，birth
22:20:45 UTC=开机+14m01s），default devices=2/system-only=1/
user-only=1/none=-9，probe exit0
`READ_ONLY_CHECK_VALID_NOT_PERSISTENCE_VERIFIED`，hook 本
boot 触发 0，用户 md5 66aa5880… 不变。即同一 boot 内系统
ICD 由缺失转为在位，写入发生在开机后约 14 分钟、非我方
hook 所为；写入者/触发机制客体内不可见，不推断。五样本
口径修正：B127–129 boot 为「开机后至少 12 分钟缺失、约
14 分钟在位」，非整 boot 缺失；其余四样本时刻分类不变。
在位仍落易失 overlay upper（/run tmpfs），下 boot 是否
在位/何时在位未证明，CROSS_BOOT 仍 OPEN +
`BLOCKED_PENDING_EXTERNAL_CONTROL_PLANE_EVIDENCE`，不关闭。

## 外部证据交接清单（8 项逐项）
分类口径：AVAILABLE=客体内已有可交接证据；MISSING=应有而
无；NOT_ACCESSIBLE=客体内无接口；OWNER_AUTHORIZATION_
REQUIRED=须所有者授权才可产生/获取；NOT_APPLICABLE=不适用。
| # | 证据项 | 分类 | 来源/可访问性 | 缺失原因 | 最小授权 | 只读核验方式 |
|---|---|---|---|---|---|---|
| 1 | provisioning 写入记录（何时写 mesa/icd.d） | MISSING | 客体仅见结果 birth 时间戳（B106 +2m39s/B124 +1m56s/B130 boot +14m01s），无写入日志 | 写入者在客体外，客体内无日志接口 | 宿主侧提供写入日志摘录（只读） | 对照 birth 与 boot 时间，核对 8 manifest/md5 |
| 2 | provisioning 触发/调度机制说明 | NOT_ACCESSIBLE | 客体内无接口（B128/B129） | 控制面在宿主侧 | 宿主侧机制说明文档 | 与五样本时刻分布对照，不推断 |
| 3 | 启动控制者标识（谁启动 PID1/容器） | NOT_ACCESSIBLE | PID1 systemd 无参数、ppid=0 注入进程可见，控制者无标识 | 客体内无接口标识 | 宿主侧标识说明 | 核对 PID1 cmdline/命名空间观测一致性 |
| 4 | 宿主初始化方式 | NOT_ACCESSIBLE | 客体内不可观测（B129 UNKNOWN 细化为不可达） | 初始化在客体启动前 | 宿主侧初始化说明 | 与 detect-virt/overlay 观测对照 |
| 5 | 宿主持久层证明（镜像/upper 迁移目标） | MISSING | 仅知 upper=/run tmpfs 易失、home btrfs 持久 | 持久层未证明，不推断 | 宿主侧持久层说明或迁移承诺 | 重启前后 md5/路径对照（须授权重启） |
| 6 | 镜像预装 mesa/icd.d 保证 | MISSING | 镜像 lower 无 icd.d（B123/B128） | 未预装且无保证文件 | 宿主侧预装或书面保证 | lower 层只读清单核对 |
| 7 | 系统级 unit/hook 硬化安装 | OWNER_AUTHORIZATION_REQUIRED | 配置落易失 upper、启动控制不可达（B 类 NOT_READY） | 装服务/改启动链未授权 | 所有者授权系统级安装+维护窗口 | 安装后只读探针+状态机核验 |
| 8 | 真实重启验证（前后一致+hook+Loader） | OWNER_AUTHORIZATION_REQUIRED | 三条件从未齐备 | 真实重启未授权 | 所有者授权+维护窗口 | 重启前后探针 exit/md5/devices 对照 |
汇总：AVAILABLE 0/8、MISSING 3/8（1/5/6）、NOT_ACCESSIBLE
3/8（2/3/4）、OWNER_AUTHORIZATION_REQUIRED 2/8（7/8）、
NOT_APPLICABLE 0/8。分母为本清单 8 项，不与依赖清单合并。

## 依赖清单口径审计（B129 2/4/3/4 逐项核对）
口径定义：分子=该分类下逐项核对成立项数，分母=该分类
登记项数；四分类分母不合并、不合成满足率；UNKNOWN/
NOT_ACCESSIBLE/OWNER_AUTHORIZATION_REQUIRED 一律不计
满足，仅 CONFIRMED 计满足。
| 分类 | 登记 | 逐项核对 | 审计结论 |
|---|---|---|---|
| CONFIRMED | 2 | 用户 manifest 持久源（五 boot md5 不变+user-only=1，本批复核成立）；探针 fail-closed（B129 exit2 指名，本批 exit0 在位判定一致） | 2/2 成立 |
| UNKNOWN | 4 | provisioning 每 boot 写入（本批新观测：同 boot 延迟在位，仍非每 boot 保证）；宿主初始化；宿主持久层；正式资产交付（台账 PENDING） | 4/4 分类成立，均不计满足 |
| NOT_ACCESSIBLE | 3 | provisioning 触发；启动控制者；宿主配合供给 | 3/3 分类成立，均不计满足 |
| OWNER_AUTHORIZATION_REQUIRED | 4 | 系统级安装；系统 ICD 写入；真实重启；真实 GPU 09 | 4/4 分类成立，均不计满足 |
总登记 13 项，满足仅 2 项（CONFIRMED）。任何「2/13 满足率」
式合并分母表达未在 B129 定义，标
`COUNT_DEFINITION_UNRESOLVED`（合并口径未定义，不采用）；
分类内 2/2、4/4、3/3、4/4 口径已定义且逐项成立。
未知不计满足已执行：UNKNOWN 4 项未因本批延迟在位观测
升级为 CONFIRMED。

## 最小外部证据获取路径
有合法权限只读收集（已执行）：单次只读探针（exit0）、
birth/md5/stat 核对、资产盘点、配对/夹具/GLB、交付包
build/verify、state_check；不写系统、不修复。
无权限项最小授权请求（不执行，仅登记）：①宿主侧只读
摘录 provisioning 写入日志+触发说明（清单 1/2）；②宿主
侧启动控制者/初始化/持久层说明（3/4/5）；③宿主侧镜像
预装保证（6）；④所有者授权系统级安装（7）；⑤所有者
授权维护窗口真实重启三条件验证（8）。任一到达后按只读
核验方式对照，CROSS_BOOT 关闭仍须三条件齐备。

## 债务保全
CROSS_BOOT OPEN+BLOCKED_PENDING_EXTERNAL_CONTROL_PLANE_
EVIDENCE 不关闭。DELIVERED 0/4，正式资产 0/4，音频证据
0，09 BLOCKED 待授权，逐类 Win32 NOT VERIFIED。O4
16/48 vs 17/48、噪声 4.41 倍、cpu +0.56% 未排除、1.01
冻结。Snapshot 7.09ms/EVIDENCE GAP OPEN。
