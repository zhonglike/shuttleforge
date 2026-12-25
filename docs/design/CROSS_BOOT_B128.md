# CROSS_BOOT B128：启动边界只读调查 + 自动启动最终盘点 + 五样本供给链

GPT 裁决 B127 PARTIAL PASS 批准 B128。只读工具
tools/boot_boundary_b128.py（不写、不启停、不装服务、不执行 hook、
不修复），exit0。零删除，不提权、不改 PID1、不改系统 ICD、
不真实重启。本批 boot 7bc7da80（2026-12-16 22:06:44 UTC）与
B127 同 boot，无新重启样本；探针 exit2 FAIL_CLOSED（system
MISSING/system-only -9/user-only devices=1/default=1/hook 本
boot 0，用户 md5 66aa5880… 不变）。

## 启动边界（每项五分类，不推断宿主能力）
| 项 | 分类 | 客体内证据 |
|---|---|---|
| PID1 类型/身份 | PRESENT | comm=systemd，cmdline=/usr/lib/systemd/systemd，uid0，NSpid=1 |
| PID1 参数 | PRESENT | argv 仅程序路径，无额外参数 |
| 容器/VM 边界 | PRESENT | detect-virt=systemd-nspawn（仅客体可观测，宿主类型不推断） |
| 客体系统管理器 | PRESENT | is-system-running=running |
| 启动控制者（宿主侧） | NOT_ACCESSIBLE | 客体内无接口标识谁启动 PID1/容器 |
| 宿主初始化 | UNKNOWN | 客体内不可观测，不推断 |
| 客体权限 | PRESENT | uid0，PID1 CapEff=000001fff7b4cfff，NoNewPrivs=1，Seccomp=2；边界内 uid0 ≠ 宿主权限 |
| 命名空间 | PRESENT | pid/net/user/uts/ipc 与 PID1 相同；mnt/cgroup 与 PID1 不同（执行入口自带挂载视图） |
| 已启用真实入口 | PRESENT | hatch-ca-trust.path active/waiting、hatch-git-guard.service active/exited、home-assistant-ensure.timer active（均为宿主供给侧 unit，非我方） |
| 已启用未激活入口 | PRESENT_BUT_DISABLED | hatch-execd.socket/hatch-ca-trust.service/rsyslog/getty@tty1 enabled+inactive；dbus/logind static+inactive（enabled≠active） |
| cron | ABSENT | cron.service not-found，/etc/crontab、/usr/sbin/cron 不存在 |
| 会话生命周期 | ABSENT | user manager 不存在（bus No medium found）、loginctl exit1、/run/user 空、DISPLAY/XDG/DBUS env 全 unset；无登录/桌面会话生命周期 |
| 执行入口 | PRESENT | 祖先链 bash<-hatch-execd，不经登录 shell/user manager/桌面 |
| 宿主注入进程 | PRESENT | ppid=0 进程在客体 pid ns 可见（hatch/hatch-execd/apt provisioning）；其宿主侧控制者 NOT_ACCESSIBLE |
| 挂载/overlay | PRESENT | / overlay lowerdir=/sysroot upperdir=/run/hatch/overlay/upper fsync=volatile；/run tmpfs 1,638,168K；<local-path> btrfs subvol |
| overlay upper 持久性 | ABSENT | 写 /etc、/usr 落 tmpfs upper，重启即丢（B74/B122/B127 三样本实证） |
| home 持久性 | PRESENT | btrfs，用户 manifest md5 跨 5 boot 不变 |

挂载变化：五样本 /、/run、<local-path> 挂载形态一致（overlay+
tmpfs upper+btrfs home），无样本间挂载形态变化证据；变化的只是
provisioning 是否把 mesa 写进 upper。

## 自动启动最终盘点（限实际存在机制）
| 候选路径 | 层 | 注册/加载/启用 | 身份 | 触发证据 | 早于消费者 | 安全 | 判定 |
|---|---|---|---|---|---|---|---|
| ~/.config/systemd/user/wf-icd-restore.service | btrfs home 持久 | 注册+enable 链接在位，NOT_LOADED（无 user manager） | uid0 客体 | 本 boot 0，历史自动触发 0/27 | 管理器事务不发生 | 配置在持久层 | 不成立：触发缺失 |
| ~/.config/autostart/wf-icd-restore.desktop | btrfs 持久 | 注册 enabled，桌面会话不存在 | uid0 | 0 | 登录后，且无会话 | 同上 | 不成立 |
| ~/.profile hook 行 | btrfs 持久 | 行在位 hook 可执行，无登录事件 | uid0 | 本 boot 0 | 登录时刻，登录前不覆盖 | 同上 | 不成立 |
| /etc/systemd/system/wf-icd-restore.service | 易失 overlay upper | 我方 unit 不存在；系统管理器 running | 需系统级写 | — | 可早于消费者 | 装服务未授权+配置重启即丢 | 不成立 |
| cron @reboot /etc/crontab | 易失层 | 机制不存在 | — | — | — | — | 不成立 |
| /etc/rc.local | 易失层 | 不存在 | — | — | — | — | 不成立 |
| tmpfiles.d 我方 conf | 易失层 | 不存在；机制只能建文件不能跑 hook | — | — | 早 | 配置不持久 | 不成立 |
| udev rules 我方 | 易失层 | 不存在；无 /dev/dri 设备事件 | — | — | 设备事件 | 配置不持久 | 不成立 |
| /etc/profile.d 我方脚本 | 易失层 | 不存在；登录 shell 才读 | — | — | 登录时刻 | 配置不持久 | 不成立 |

全部不成立，保留 `NO_VALID_AUTOSTART_MECHANISM_IDENTIFIED`，
不自创服务。宿主侧已启用入口（hatch-*）非我方机制，不借用、
不推断可扩展性。

## ICD 五样本供给链（2/5 仅观察，不作概率宣称）
共同：系统路径 /usr/share/vulkan/icd.d/lvp_icd.json（在位时
135B、0644 root:root、md5 d7239843…、dpkg mesa-vulkan-drivers
ii 25.2.8、8 manifest）；用户路径
~/.local/share/vulkan/icd.d/lvp_icd.json（211B、0660、md5
66aa5880…、birth 2026-12-14、btrfs，五样本不变，Loader
user-only devices=1 恒成立）。/ overlay upper=tmpfs、镜像
lower 无 icd.d（/sysroot 不可达/无此目录），在位只能来自
provisioning 写 upper，消失=upper 随重启丢失。宿/客边界：
provisioning 进程客体内可见（ppid=0 apt），触发/调度宿主侧
NOT_ACCESSIBLE，机制 OPEN。
| 样本 boot | 系统在位 | 生成/消失 | Loader 搜索/发现 | 枚举/初始化 | 分类 |
|---|---|---|---|---|---|
| B74 f271b081 | 否，整目录不存在 | provisioning 未写 | system-only -9 未发现 | user 路径 instance OK | 对象缺失 |
| B106 3b9309a8 | 是 8 manifest | birth 开机+2m39s 写 upper | default 发现双来源 | default=2/system=1/user=1 双初始化 OK | 在位 |
| B122 8621d89f | 否，整目录不存在 | 未写；手动 restore 后仅 1 文件 birth=restore 时刻 | system-only -9 | user OK | 对象缺失 |
| B124 5d270ddc | 是 8 manifest | birth 开机+1m56s | 双来源 | default=2/system=1/user=1/none=-9 | 在位 |
| B127/128 7bc7da80 | 否，整目录不存在 | 检查时 provisioning 仍在跑，后续未确认，按时刻登记 | system-only -9 | user-only=1/default=1 | 对象缺失（时刻样本） |
四层区分：缺失样本为对象不存在（非未发现——路径/权限/挂载
五样本一致；非枚举失败——user-only 枚举恒成功；非初始化
失败——在位样本双设备初始化成功，none 负控 -9 为预期）。
日志：hook 五 boot 中 8621d89f/5d270ddc/7bc7da80 触发 0，
3b9309a8 首次触发在系统在位之后（none_already_ok），
f271b081 历史 27 次 start 经 B127 审计真实自动触发 0/27。

## 恢复方案分级（本批不执行系统变更）
| 级 | 方案 | 范围/权限 | 持久源 | 时序 | 回滚 | 失败影响 |
|---|---|---|---|---|---|---|
| A 当前权限只读 | 用户级 manifest 正式路径+只读探针 fail-closed | 客体当前权限，不写系统 | btrfs home，五 boot md5 实证 | Loader 默认发现，早于消费者构造 | 删用户 manifest 即回滚（本批不删） | 系统缺失时 default=1 仍可用；双在位时隔离门 B118 闭环双枚举 |
| B 所有者授权客体系统级 | 系统 unit/hook 硬化/系统 ICD 写入 | 须所有者授权装服务/改启动链 | 配置落易失 upper，重启即丢，持久源不能证明 | 可早于消费者 | 移除 unit/文件 | 授权后仍不跨重启，单独不构成持久恢复 |
| C 宿主配合 | 镜像预装 mesa/upper 迁移/provisioning 保证写入 | 宿主侧，客体不可达 | 宿主持久层（未证明，待宿主证据） | 开机供给，样本 +1m56s/+2m39s | 宿主侧回滚 | 供给间歇（2/5）即当前失败形态 |
不能证明持久源者不标 READY：B 不标、C 不标；A 为现行路径
但不等于 CROSS_BOOT VERIFIED。CROSS_BOOT 仍 OPEN，仅真实
重启前后一致+hook 成功+Loader 发现三者齐备才可 VERIFIED。

## Hook 状态机保全
REGISTERED=EVIDENCED（unit+enable 链接+desktop+profile 行+
hook 可执行齐全）；LOADED→PROBE_VERIFIED 六阶段
NOT_EVIDENCED_THIS_BOOT。配置存在≠加载，模拟/历史不标 VERIFIED。
