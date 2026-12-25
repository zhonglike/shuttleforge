# CROSS_BOOT B129：客体侧调查收口归档

GPT 裁决 B128 PASS WITH CONDITIONS 批准 B129。本批为归档收口，
不重复无辨识扫描：全部结论引用 B123–B128 既有证据，本批仅一次
只读探针确认同 boot 状态（boot 7bc7da80，2026-12-16 22:06:44
UTC，与 B127/B128 同 boot，无新重启样本）。探针 exit2
FAIL_CLOSED（system MISSING/system-only -9/user-only devices=1/
default=1/hook 本 boot 0，用户 md5 66aa5880… 不变）。零删除，
不提权、不装服务、不改系统 ICD、不绕宿主限制、不真实重启。

## 归档结论登记
- `GUEST_AUTOSTART_CANDIDATES_EXHAUSTED_CURRENT_SCOPE`：客体内
  实际存在机制 9 候选全部不成立（下表），当前权限/当前环境
  范围内穷尽；保留 `NO_VALID_AUTOSTART_MECHANISM_IDENTIFIED`。
- `HOST_CONTROL_PLANE_ACCESS_BLOCKED`：启动控制者、provisioning
  触发/调度、宿主初始化均 NOT_ACCESSIBLE/UNKNOWN，客体内无
  接口可达，不推断宿主能力、不绕限制。
- CROSS_BOOT 仍 OPEN，登记
  `BLOCKED_PENDING_EXTERNAL_CONTROL_PLANE_EVIDENCE`：解除须
  宿主侧证据或授权维护窗口真实重启三条件（重启前后一致+hook
  成功+Loader 发现）齐备，客体侧无进一步可执行调查。

## PID1 / 启动机制摘要（引 B128 boot_boundary.log）
PID1=systemd，cmdline=/usr/lib/systemd/systemd 无额外参数，
uid0 NSpid=1，客体管理器 running；detect-virt=systemd-nspawn
（仅客体可观测）。客体权限 uid0、CapEff=000001fff7b4cfff、
NoNewPrivs=1、Seccomp=2，边界内 uid0≠宿主权限。命名空间
pid/net/user/uts/ipc 与 PID1 相同，mnt/cgroup 不同。宿主供给
入口 hatch-ca-trust.path/hatch-git-guard.service/
home-assistant-ensure.timer active（非我方，不借用）；
hatch-execd.socket/hatch-ca-trust.service/rsyslog/getty@tty1
enabled+inactive，dbus/logind static+inactive。cron ABSENT。
会话生命周期 ABSENT：无 user manager（bus No medium found）/
登录/桌面，/run/user 空，DISPLAY/XDG/DBUS env 全 unset。
执行入口 bash<-hatch-execd，ppid=0 宿主注入进程可见、控制者
NOT_ACCESSIBLE。

## 9 候选失败原因（引 B128 表，逐项收口）
| 候选 | 层 | 失败原因 |
|---|---|---|
| systemd user unit | btrfs home 持久 | 注册+enable 在位，NOT_LOADED（无 user manager），历史自动触发 0/27 |
| XDG autostart desktop | btrfs 持久 | 注册 enabled，桌面会话不存在，触发 0 |
| ~/.profile hook 行 | btrfs 持久 | 行在位 hook 可执行，无登录事件，本 boot 0，登录前不覆盖 |
| 系统 unit /etc/systemd/system | 易失 overlay upper | 我方 unit 不存在；装服务未授权+配置重启即丢 |
| cron @reboot | 易失层 | 机制不存在（cron not-found） |
| /etc/rc.local | 易失层 | 不存在 |
| tmpfiles.d 我方 conf | 易失层 | 不存在；机制只能建文件不能跑 hook，配置不持久 |
| udev rules 我方 | 易失层 | 不存在；无 /dev/dri 设备事件，配置不持久 |
| /etc/profile.d 我方脚本 | 易失层 | 不存在；登录 shell 才读，配置不持久 |

## ICD 路径 / fs / overlay 证据（引 B123/B128）
系统路径 /usr/share/vulkan/icd.d/lvp_icd.json（在位时 135B/
0644/md5 d7239843…/dpkg mesa-vulkan-drivers ii 25.2.8/
8 manifest）；用户路径 ~/.local/share/vulkan/icd.d/lvp_icd.json
（211B/0660/md5 66aa5880…/birth 2026-12-14/btrfs，五样本
不变，user-only devices=1 恒成立）。/ overlay
lowerdir=/sysroot upperdir=/run/hatch/overlay/upper
fsync=volatile，/run tmpfs，镜像 lower 无 icd.d；在位只能来自
provisioning 写 upper，消失=upper 随重启丢失。
<local-path> btrfs subvol 持久。根因
`ROOT_CAUSE_IDENTIFIED`+`SYSTEM_ICD_PERSISTENCE_NOT_VERIFIED`
（B123）保全。

## 五样本 boot 状态摘要（2/5 仅观察，不作概率宣称）
| 样本 boot | 系统 ICD | Loader | 分类 |
|---|---|---|---|
| B74 f271b081 | 整目录不存在 | system-only -9，user OK | 对象缺失 |
| B106 3b9309a8 | 在位 8 manifest，birth 开机+2m39s | default=2/system=1/user=1 双初始化 OK | 在位 |
| B122 8621d89f | 整目录不存在 | system-only -9，user OK | 对象缺失 |
| B124 5d270ddc | 在位 8 manifest，birth 开机+1m56s | default=2/system=1/user=1/none=-9 | 在位 |
| B127–129 7bc7da80 | 整目录不存在（时刻样本） | system-only -9，user-only=1/default=1 | 对象缺失 |
四层区分保全：缺失≠未发现（路径/权限/挂载五样本一致）≠枚举
失败（user 枚举恒成功）≠初始化失败（在位双初始化成功，none
-9 预期）。provisioning 触发宿主侧 NOT_ACCESSIBLE，机制 OPEN。

## 状态机 / 探针条件矩阵引用
Hook 状态机：REGISTERED=EVIDENCED；LOADED→PROBE_VERIFIED
六阶段 NOT_EVIDENCED_THIS_BOOT（B125–B128 保全）。探针条件
矩阵 B125 16/16、B126/B127 22/22 六类 unknown 不标 healthy，
真实 autostart/profile NOT_MET、internal SATISFIED 未调用；
本批不重跑矩阵，仅引用。本批探针单次确认 exit2 fail-closed，
不修复、不写系统。

## 外部依赖清单（逐项分类，不推断宿主）
| 依赖 | 分类 | 依据 |
|---|---|---|
| 用户级 manifest 持久源（btrfs home） | CONFIRMED | 五 boot md5 不变，user-only devices=1 |
| 只读探针 fail-closed | CONFIRMED | exit2 指名 MISSING，不修复 |
| provisioning 是否每 boot 写 mesa | UNKNOWN | 2/5 观察，触发不可见 |
| provisioning 触发/调度机制 | NOT_ACCESSIBLE | 客体内无接口 |
| 启动控制者（谁启动 PID1/容器） | NOT_ACCESSIBLE | 客体内无接口标识 |
| 宿主初始化方式 | UNKNOWN | 客体内不可观测 |
| 宿主持久层（镜像/upper 迁移目标） | UNKNOWN | 未证明，不推断 |
| 系统级 unit/hook 硬化安装 | OWNER_AUTHORIZATION_REQUIRED | 装服务/改启动链未授权 |
| 系统 ICD 写入/修改 | OWNER_AUTHORIZATION_REQUIRED | 本批不执行 |
| 真实重启验证 | OWNER_AUTHORIZATION_REQUIRED | 须授权+维护窗口 |
| 宿主配合供给保证（镜像预装等） | NOT_ACCESSIBLE | 宿主侧执行，客体不可达 |
| 真实 GPU 09 验收 | OWNER_AUTHORIZATION_REQUIRED | Iris Xe 路径待授权（B97 计划冻结） |
| 正式资产样本交付 | UNKNOWN | 台账 PENDING，无交付证据 |

## 恢复方案分级（收口，不升级）
A 当前权限只读（用户级 manifest+探针）：现行路径，
不等于 CROSS_BOOT VERIFIED。
B 类 `NOT_READY_BLOCKED_BY_STARTUP_CONTROL_ACCESS`：所有者
授权客体系统级（系统 unit/hook 硬化），配置落易失 upper、
启动控制不可达，持久源不能证明，不升级 READY。
C 类 `NOT_READY_BLOCKED_BY_HOST_INFORMATION`：宿主配合
（镜像预装/upper 迁移/provisioning 保证），宿主信息/持久层
未证明，不升级 READY。
