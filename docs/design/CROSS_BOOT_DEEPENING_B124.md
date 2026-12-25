# CROSS_BOOT 深化 B124

状态：`ROOT_CAUSE_IDENTIFIED` 维持 + `PROBE_SEMANTICS_OPEN` 新增 + 恢复设计就绪（未实施）。`CROSS_BOOT` 仍 **OPEN**。Guard 冻结未改（git diff 1f906c6..HEAD 该文件 0 行，guard_frozen.log）。

## 四样本逐一（B124 新增第四样本，samples_fs.log）
| 样本 | boot | 系统 icd.d（check-first） | 供给 | 用户 manifest | hook 本 boot |
|---|---|---|---|---|---|
| B74 | f271b081 | 整目录不存在 | provisioning 未写 | 完好 | — |
| B106 | 3b9309a8 | 8 manifest，birth 开机+2m39s，dpkg mesa 25.2.8 | provisioning 写 upper | 完好 | 1（profile，在位后） |
| B122 | 8621d89f | 整目录不存在，手动 restore 后仅 1 文件 birth=restore 时刻、dpkg 无归属 | provisioning 未写 | 完好 md5 66aa5880… | 0 |
| B124 | 5d270ddc（2026-12-16 19:54:52 UTC） | **8 manifest 在位**，目录 birth 19:56:48（开机+1m56s），lvp 135B md5 d7239843… 0644 root，dpkg 归属 mesa-vulkan-drivers ii 25.2.8 | provisioning 写 upper | 完好 md5 66aa5880… 211B 0660 birth 2026-12-14 | **0** |

分类（不扩大结论）：消失=B74/B122 整目录不存在（对象消失，非不发现：路径/权限/mount 正常时同路径可读）；挂载变化=无样本（overlay 结构四 boot 一致）；不发现=仅 none 负测 -9 与缺失时 system-only -9；内容变化=无（lvp md5 四样本恒 d7239843…，用户恒 66aa5880…；B122 restore 份与 provisioning 份字节同、文件数 1 vs 8 不同）。供给率 2/4 间歇，宿主 provisioning 机制不可观测 OPEN。文件系统：`/` overlay lowerdir=/sysroot upperdir=/run/hatch/overlay/upper fsync=volatile，/run tmpfs 1,637,964K；<local-path> 为 btrfs subvol（/dev/mapper/rv）上叠 overlay 挂载，用户 manifest 跨 4 boot 完好为实证。Loader 发现：default devices=2（system+user 双份，内容 library_path 不同：系统相对 libvulkan_lvp.so、用户绝对 prefix 路径）、system-only=1、user-only=1、none=-9。

## hook 未触发根因（hook_rootcause.log）
注册三件齐全：unit+enable link、XDG desktop、~/.profile 第 4 行，hook md5 05bbf571… 1614B 可执行。未触发分因：systemd-user——user bus 不可用（Failed to connect to bus: No medium found，/run/user/0 不存在，uid=0 无 user manager）；XDG——无桌面会话（DISPLAY/XDG_SESSION_TYPE 未设）；profile——仅登录 shell，本环境非登录 shell 启动。日志区分：hook_log_start_total=27，boots 仅 f271b081/3b9309a8 两 boot 有记录，当前 boot 5d270ddc 与 B122 boot 8621d89f 均 0 条——触发缺失与恢复逻辑无关（历史触发 exit 均 0）。权限/依赖/顺序无异常证据。

## 只读探针 exit2 语义审计（probe_semantics.log，8 用例 stdout/stderr/exit 全存）
normal exit0；system_missing exit2 SYSTEM_ICD_MISSING_NOT_REPAIRED；user_missing exit2 USER_ICD_MISSING_NOT_REPAIRED；both_missing exit2（仅指名 system，user 缺失被遮蔽）；system_is_dir exit2（isfile 判定）；hook_missing exit0（hook 仅报告不门禁）。
**语义缺口**：system_bad_content（非 JSON）与 system_dead_library（library_path 不存在）均 exit0 且 state=READ_ONLY_CHECK_PRESENT——探针只验存在+md5，枚举结果（system_only -9/0）不参与退出判定。存在性 fail-closed 成立，内容/可加载性不成立。登记 `PROBE_SEMANTICS_OPEN`；修复（内容解析+枚举门禁）为工具改动，待 GPT 裁是否本线实施，本批未改探针。

## 最小风险恢复设计（只设计+静态审计+非破坏验证）
持久源=btrfs prefix+用户 manifest（跨 4 boot 实证）；明确目标=用户级路径为正式、系统路径仅尽力恢复；消费者前=进程隔离门禁已在 vkCreateDevice 前（B118 VERIFIED），不依赖 hook 时序；幂等并发=hook flock+md5 比对已静态审计（B87/B88）；审计日志=boot/run/source/exit 已有，缺口为触发覆盖；恢复后校验=md5+枚举（icd_restore 已有）；fail-closed=门禁 candidates≠1 拒绝、探针缺失 exit2 指名。未装系统服务、未改驱动、未提权、未真实重启；系统级硬化/镜像预装仍 BLOCKED_PENDING_OWNER_AUTHORIZATION。CROSS_BOOT 关闭条件不变：真实重启前后一致+hook 成功+Loader 发现，须所有者授权+维护窗口。
