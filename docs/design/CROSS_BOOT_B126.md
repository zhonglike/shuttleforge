# CROSS_BOOT B126：NOT_LOADED 加载链 + CONDITION_NOT_MET 条件链根因

GPT 2026-12-17 B125 PASS WITH CONDITIONS 批准 B126。探针冻结：与 375e5bc
diff 0 行（探针/矩阵/guard 三文件），矩阵复验 16/16 不扩。真实探针 exit0：
双 manifest VALID、冲突 0、枚举 default2/system1/user1/none-9、
hook_runs_this_boot=0。零删除，不提权、不装服务、不改系统 ICD、不真实重启。
当前 boot 5d270ddc（与 B124/125 同 boot，无新重启样本）。

## NOT_LOADED 加载链（工具 tools/hook_load_chain_audit_b126.py，只读）
逐环证据（evidence load_chain_audit.log）：
1. 配置存在且有效：unit 解析成功，Type=oneshot、
   ExecStart=<local-path> systemd-user、
   WantedBy=default.target、After=default.target；无 Condition*/Assert* 键
   （unit 内无条件门）。
2. 启用：default.target.wants 符号链接在位，解析回 unit 本体，enabled=1。
3. 引用路径/用户权限：hook 存在、可执行（mode 770、owner uid0、
   shebang #!/usr/bin/env bash），restore 脚本/SRC/DST manifest 均存在；
   当前身份 uid=0、HOME=<local-path>，路径穿越无阻（namei 全程可达）。
4. 依赖/阶段：仅 After=default.target（排序弱依赖，无 Requires/Wants 硬
   依赖）；阶段=user manager 的 default.target 事务，不是系统启动期、
   不是登录前。管理器不存在时该事务根本不发生。
5. 启动管理器读取：systemd --user 进程 0 个；/run/user/0 不存在
   （/run/user 为空目录）；XDG_RUNTIME_DIR unset；
   systemctl --user show exit1「Failed to connect to bus: No medium found」；
   loginctl exit1。管理器实例不存在 ⇒ 无人读取 unit，
   文件存在 ≠ 已加载。
6. 解析失败跳过/日志证据：journal 本 boot 无 wf-icd 条目；hook 日志
   starts_total=27、starts_this_boot=0。无管理器 ⇒ 本 boot 不可能发生
   加载/解析事件，解析失败跳过被「解析器不存在」排除（非由解析成功
   记录排除，管理器加载日志本身缺失，如实标缺失）。
结论：`NOT_LOADED_ROOT_CAUSE=IDENTIFIED_NO_USER_MANAGER_INSTANCE`
（限本环境/本 boot）。健康判定 NOT_HEALTHY_TRIGGER_ABSENT，exit0 仅表示
审计链完整且根因已识别，不表示触发健康；未知情形工具 exit2 OPEN。
更正 B125 一处：历史 27 次 start 并非全 profile，实际 profile 21
（f271b081 20 + 3b9309a8 1）、systemd-user 标签 3、xdg-autostart 标签 3，
后两者为 f271b081 同一秒（05:29:03 UTC）B88 并发测试的人工带参调用，
source 是 argv 标签，不证明管理器/桌面会话曾真实触发。B125 原文不改写。

## CONDITION_NOT_MET 条件链（工具 tools/hook_condition_matrix_b126.py，只读）
条件表达式与数据源：
- autostart 路由：桌面会话处理 ~/.config/autostart/*.desktop 且
  X-GNOME-Autostart-enabled=true 且 Exec 可执行；数据源=会话环境
  （DISPLAY/XDG_SESSION_TYPE/DESKTOP_SESSION/DBUS）与会话进程。
  真实环境四者全 unset、无会话进程 ⇒ NOT_MET（judgment_exit=2），
  enabled=true/exec_ok=true 均满足，短路在会话缺失，Exec 未达。
- profile 路由：登录 shell 读 ~/.profile 且 `[ -x hook ]` 为真
  （&& 短路：-x 假时静默跳过、无 hook 日志行）。真实环境行在位、
  hook 可执行，但本 boot 无登录 shell 事件证据（starts_this_boot=0）
  ⇒ NOT_MET（exit2）。历史 profile 21 次证明登录时可触发；
  时序=登录时刻，登录前 ICD 消费者不在覆盖内（B89 消费者 0）。
- hook 内部：`[ -n src_md5 ] && [ src_md5 = dst_md5 ] && [ force != 1 ]`
  ⇒ none_already_ok；数据源=SRC（btrfs prefix manifest）与 DST（系统
  manifest）md5、WF_ICD_FORCE。真实环境 src=dst=d7239843…、force=0
  ⇒ SATISFIED（若被调用将 none_already_ok；本 boot 未被调用）。
  读取失败默认：md5sum 失败 ⇒ 空串 ⇒ -n 短路/等值假 ⇒ 走 restore
  分支，不默认健康；双空同样 restore。路径/权限/环境：SRC 在 btrfs
  home、DST 在 overlay upper（/run tmpfs），读失败与对象缺失在
  shell 层同为空串，靠日志 src_md5/dst_md5=missing 区分，静态审计
  保留该区分要求。
只读条件矩阵 22 例（autostart 6/profile 6/internal 9/unknown 1），
覆盖满足/不满足/缺失/读取失败/不一致/无法判断六类，逐例记录
input/judgment/judgment_exit，expected=actual 22/22，fails=0；
非 SATISFIED 一律 judgment_exit=2，未知不默认健康
（unknown_default=NOT_HEALTHY）。

## 启动链端到端静态审计时间线（本 boot，UTC，evidence timeline_raw.log）
| 阶段 | 时刻/证据 | 状态 |
|---|---|---|
| 内核启动 | boot 5d270ddc，uptime -s 2026-12-16 19:54:52 | 有证据 |
| overlay/tmpfs 挂载 | / upper=/run/hatch/overlay/upper fsync=volatile；/run tmpfs 1,637,964K | 有证据 |
| 系统管理器 | PID1 systemd | 有证据 |
| provisioning 写 mesa | icd.d birth 19:56:48（开机+1m56s），8 manifest，dpkg ii 25.2.8 | 有证据，机制 OPEN |
| 用户 manifest | btrfs birth 2026-12-14，md5 66aa5880… 不变 | 有证据 |
| user manager | 进程 0、/run/user/0 缺失、bus No medium found | 缺失（根因） |
| 桌面会话 | DISPLAY/XDG/DBUS unset、会话进程 0 | 缺失 |
| 登录 shell | 本 boot profile 触发 0 | 缺失 |
| hook 执行 | starts_this_boot=0 | 未发生 |
| Loader 发现/枚举 | 探针 default2/system1/user1/none-9 | 有证据 |
| ICD 消费者 | 登录前消费者 0（B89） | 有证据（历史） |
缺失阶段如实标缺失，不以配置文件存在代替阶段发生。

## ICD 四样本差异保全（2/4 仅样本观察，不作概率宣称）
B74/B122 整目录不存在、B106 birth+2m39s/B124 birth+1m56s 在位 8 manifest；
overlay upper=/run tmpfs fsync=volatile 四样本一致，用户 manifest btrfs
md5 66aa5880… 不变；差异仅 provisioning 是否把 mesa 写入 upper，
机制宿主侧 OPEN。本批无新 boot，不新增样本、不改计数。

## 恢复设计最小风险静态审计（未执行）
A 用户级 manifest 正式路径：现行推荐，跨重启自足，不依赖 hook/管理器/
会话/登录，风险最低；代价=双 manifest 双枚举（隔离门 B118 已闭环）。
B hook 硬化（常驻触发/登录前覆盖）：须装服务或改启动链，
BLOCKED_PENDING_OWNER_AUTHORIZATION；且本环境无 user manager，
单纯改 unit 条件/依赖不能修复（根因在管理器缺失，非 unit 内容）。
C 镜像预装 mesa / upper 迁移：宿主侧，
BLOCKED_PENDING_OWNER_AUTHORIZATION。
最小风险结论：维持 A；B/C 未授权不实施。CROSS_BOOT 仍 OPEN，
仅真实重启前后一致+hook 成功+Loader 发现三者齐备才可 VERIFIED。
