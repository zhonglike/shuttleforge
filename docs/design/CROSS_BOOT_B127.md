# CROSS_BOOT B127：真实启动机制盘点 + Hook 状态机 + 27 次更正审计

GPT 2026-12-17 B126 PASS WITH CONDITIONS 批准 B127。只读盘点
tools/autostart_inventory_b127.py（不写、不启停服务、不执行 hook、
不修复；首跑正则转义 exit1 保留 attempt1，修正后 exit0）。
零删除，不提权、不装服务、不改系统 ICD、不真实重启。

## 环境定性（新 boot 样本）
本批 boot 7bc7da80（2026-12-16 22:06:44 UTC 开机），与 B126 的
5d270ddc 不同——期间发生过一次真实重启（非本批触发）。check-first：
系统 icd.d 整目录不存在，探针 exit2 FAIL_CLOSED_NOT_REPAIRED
（system MISSING、system-only -9、user-only devices=1、default=1、
hook_runs_this_boot=0，用户 manifest md5 66aa5880… 不变）。
四样本更新为五样本：B74/B122/本批整目录不存在，B106/B124 在位
8 manifest，**2/5 仅样本观察**，provisioning 机制 OPEN。
注意本批检查时开机仅约 3 分钟、宿主 provisioning 进程仍在运行，
系统 ICD 后续是否被写入未在本批窗口内确认，样本按检查时刻登记。
PID1=systemd（系统管理器 running），systemd-detect-virt=
systemd-nspawn（容器式受限环境）；/ overlay upper=/run tmpfs
fsync=volatile，<local-path> btrfs，/run tmpfs。实际执行入口：
本会话祖先链 bash <- hatch-execd（宿主执行代理），不经登录 shell、
不经 user manager、不经桌面会话。uid=0、HOME=<local-path>。
user manager 不存在（bus No medium found、/run/user 空、
loginctl exit1），桌面会话环境全 unset，cron/at/会话二进制缺失，
cron/dbus/logind 均 inactive，/dev/dri、/dev/snd 不存在。

## 候选矩阵（存在/启用/加载/身份权限/时机/依赖/日志/可验证）
| 候选 | 配置存在 | 启用 | 加载证据 | 配置持久性 | 时机 vs Vulkan 消费者 | 判定 |
|---|---|---|---|---|---|---|
| systemd 系统 unit | 目录在位，我方 unit 无 | — | 系统管理器 running | /etc 在易失 overlay upper，重启丢失 | 可早于消费者 | 不可用：配置不持久+装服务未授权 |
| systemd user unit | 在位 | wants 链接在位解析回本体 | 无：user manager 不存在 | btrfs home 持久 | 管理器事务，本环境不发生 | NOT_LOADED（B126 根因） |
| XDG autostart | 在位 enabled=true | — | 无：桌面会话不存在 | btrfs 持久 | 登录后 | CONDITION_NOT_MET |
| profile 登录 shell | 行在位 hook 可执行 | — | 无：本 boot 无登录事件 | btrfs 持久 | 登录时刻，登录前消费者不覆盖 | CONDITION_NOT_MET |
| cron @reboot | /etc/crontab 无 | — | cron 二进制/服务缺失 | 易失层 | — | 机制不存在 |
| rc.local/init.d | rc.local 无 | — | sysv 兼容脚本仅系统自带 | 易失层 | — | 不可用 |
| tmpfiles.d | 在位 | — | boot 时执行 | 易失层 | 早 | 只能建文件/链接，不能跑 hook 逻辑；且配置不持久 |
| udev rules | /etc 空目录 | — | 无 /dev/dri 设备事件 | 易失层 | 设备事件 | 不可用 |
| PAM session | 在位 | — | 本 boot 无登录会话 | 易失层 | 登录时刻 | 不可用 |
| D-Bus 激活 | 服务文件在位 | — | 系统 dbus inactive | 易失层 | 按需 | 不可用 |
| profile.d | 在位 | — | 登录 shell 才读 | 易失层 | 登录时刻 | 同 profile 且不持久 |
| systemd 系统 timer | 目录在位 | — | timers 存在但我方无 unit | 易失层 | 定时 | 配置不持久+未授权 |

结论：持久配置源只有 btrfs home 三路（user unit/autostart/profile），
三路触发在本环境全部缺失；能早于消费者的系统侧机制配置全部落在
易失 overlay upper（写 /etc 重启即丢，与系统 ICD 同一根因），且
装服务/改系统启动链未授权。登记
`NO_VALID_AUTOSTART_MECHANISM_IDENTIFIED`，不虚构入口。

## 恢复入口选择
要求：不依赖 user manager/易失层、持久源、授权对象明确、早于
消费者、幂等、并发安全、失败 exit 明确、探针可验证。
唯一满足：A 用户级 manifest 正式路径（btrfs 持久、Loader 默认
发现、user-only devices=1 本批实测、隔离门 B118 闭环双枚举）。
B hook 硬化/C 镜像预装/系统 unit：
BLOCKED_PENDING_OWNER_AUTHORIZATION，且系统 unit 配置本身不持久，
授权后仍须宿主侧持久化配合。CROSS_BOOT 仍 OPEN。

## Hook 状态机（本 boot，逐阶段独立证据）
REGISTERED=EVIDENCED（unit+enable 链接+desktop+profile 行齐全）；
LOADED/CONDITION_EVALUATED/SCHEDULED/EXECUTED/RESTORE_CHECKED/
PROBE_VERIFIED=NOT_EVIDENCED_THIS_BOOT（hook starts 本 boot 0，
探针 exit2 系统 ICD MISSING）。配置存在不等于加载；模拟/历史
执行不标真实 VERIFIED。

## 条件矩阵实际环境一致性
B126 矩阵复跑 22/22 fails=0。真实环境：autostart NOT_MET、
profile NOT_MET 与 B126 一致；internal 由 B126 SATISFIED 变
READ_FAILED（dst 系统 manifest 本 boot 缺失，md5 读取失败），
与新 boot 样本一致，非矩阵漂移。未知不默认健康保持。

## 27 次 start 更正审计（逐项追溯）
原始：hook 日志 74 行、start 27、end 27、end exit 全 0、run 配对
27/27 无未配对。B125 原文「27 次全 profile」错误；B126 更正为
profile 21 + systemd-user 标签 3 + xdg-autostart 标签 3。
本批逐项追溯：前 10 次同秒（2026-12-16 05:29:03 UTC，f271b081）
标签 systemd3/xdg3/profile4，与 B88 证据 icd_boot_hook.log 逐 run
对应（三路命令各 1 + 强制 restore profile 1 + 混合并发 x6），
全部人工带参测试调用，source 是 argv 标签，不证明管理器/桌面/
登录真实触发。其余 profile 17 次（f271b081 16 + 3b9309a8 1）
时间分散、exit 全 0，逐项触发者无独立证据，登记
origin_per_item=OPEN_label_only，不宣称登录触发。
分母/分子影响：真实自动触发分子=0/27（已证自动触发 0 次），
脚本可执行性分子=27/27 exit0；结论由「profile 路可自动触发」
更正为「脚本被调用时可执行，自动触发从未被证实」，与三 boot
（8621d89f/5d270ddc/7bc7da80）hook 0 触发一致。B125/B126 原文
不改写，本节为审计更正链。
