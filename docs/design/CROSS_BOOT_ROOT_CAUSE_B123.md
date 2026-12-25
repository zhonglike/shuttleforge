# CROSS_BOOT 根因与恢复链审计 B123

状态：`ROOT_CAUSE_IDENTIFIED`（丢失机制）+ `RECOVERY_DESIGN_READY` + 系统级修复 `BLOCKED_PENDING_OWNER_AUTHORIZATION`。`CROSS_BOOT` 仍 **OPEN**，不申请 VERIFIED。Guard 冻结于 B122 已授状态，本批未改。

## 三样本（真实重启，check-first 恢复前）
| 批次 | boot 变化 | 系统 icd.d | 用户 manifest | hook 本 boot |
|---|---|---|---|---|
| B74 | b0c51cac→f271b081 | 整目录不存在 exit1 | 完好 | — |
| B106 | f271b081→3b9309a8 | 在位 md5 d7239843…（birth 开机+2m39s，dpkg mesa 25.2.8，8 manifest） | 完好 | 07:40 profile none_already_ok（在位后） |
| B122 | 3b9309a8→8621d89f | 整目录不存在，手动 restore exit0 | 完好 md5 66aa5880… | **0 条**（B123 复核 hook_runs_this_boot=0） |

## 丢失机制（root_cause_fs.log 直接证据）
- `/` 为 overlay：lowerdir=/sysroot（容器内不可见）、upperdir=/run/hatch/overlay/upper、fsync=volatile；`/run` 为 tmpfs 1,637,964K。写入 /usr 的一切只进 tmpfs upper，重启/VM 替换即丢。
- 镜像 lower 无 /usr/share/vulkan/icd.d（B85 实测 /sysroot 无此目录；B123 dpkg 对系统 lvp manifest 无归属、mesa-vulkan-drivers 未安装）。
- 当前系统 icd.d birth=2026-12-16 09:16:46 UTC = B122 手动 restore 时刻，目录内仅 lvp_icd.json 1 文件（restore 只拷 1 份；apt 的其余 7 manifest 随包丢失）——证明现存系统对象是恢复产物，不是持久供给。
- B106 在位归因 boot provisioning 当次把 mesa 包写进 upper（birth/归属/8 文件），B74/B122 provisioning 未写——供给间歇、宿主控制，机制细节不可观测，登记 OPEN，不猜测。
- 持久层：<local-path> 为 btrfs（df 实测）；用户 manifest birth 2026-12-14、prefix 源/库 birth 2026-12-13，跨 3 次重启完好，md5 66aa5880…/d7239843… 不变。

## 恢复链审计（hook_audit.log）
- hook md5 05bbf571…，源=btrfs prefix（不依赖临时层 ✓），目标=volatile 系统路径（设计即每 boot 重写），flock 串行、md5 比对、幂等、日志带 boot/run/source。
- 三触发：systemd-user unit+enable link 在位但 user bus 不可用（Failed to connect to bus）；XDG autostart 无桌面会话；profile 仅登录 shell。本 boot 三者均未触发（hook_runs_this_boot=0），B122 靠手动 icd_restore——**缺口在触发覆盖，不在恢复源/逻辑**。
- 用户级 manifest 本身不依赖 hook：loader 默认搜索即发现（user-only devices=1，readonly_probe.log），是当前唯一跨重启自足路径；代价是与系统份并存时默认 devices=2（B110–B122 已以进程隔离+创建前门禁管理）。

## 只读证据链（tools/icd_cross_boot_probe.py，readonly_probe.log）
不写不修：boot_id、系统/用户 manifest 状态+md5、hook 状态+本 boot 触发数、default/system-only/user-only/none 枚举（2/1/1/-9）。当前 exit0 且 probe_no_write=1；缺失负测 exit2 指名 SYSTEM_ICD_MISSING_NOT_REPAIRED、不创建任何文件。只读通过 ≠ 持久性通过。

## 修复方案（评估，未实施系统级修改）
- A（推荐现行）：用户级 manifest 为正式路径 + 进程隔离门禁管双枚举。零系统修改、已跨 3 重启实证；系统份有无不影响 WEFTFORGE。
- B：hook 触发硬化（linger/系统服务/宿主启动钩子）——需宿主/所有者授权，BLOCKED_PENDING_OWNER_AUTHORIZATION；即使触发，写的仍是 volatile upper，每 boot 重演，不等于系统持久化。
- C：宿主镜像预装 mesa-vulkan-drivers 进 lower——所有者/宿主侧，BLOCKED_PENDING_OWNER_AUTHORIZATION；唯一能真正关闭 SYSTEM 持久性的路径，验证须真实重启前后对照（授权+维护窗口）。
- 回滚：A 无需回滚（删用户 manifest 即恢复默认，须所有者批准）；B/C 回滚由实施方定义。
