# WEFTFORGE 进程级 Vulkan 隔离正式集成候选冻结 B116

状态：申请 PROCESS_SCOPED_VULKAN_ISOLATION_DESIGN_FROZEN_CANDIDATE（设计冻结候选）；未合入正式分支/启动器，未改系统级或用户级正式配置。设计冻结 ≠ 代码合入 ≠ VERIFIED 全覆盖。

## 审计结论（B116 实测/静态）
- src/include 内无启动器设置隔离 env、无 setenv 写全局配置；唯一引用 VK_ICD_FILENAMES 的是原型校验器 tools/vulkan_isolation_check.py。正式集成须新增启动器职责：子进程 env 设置 + 启动前校验器 fail-closed 判定，四状态 ISOLATION_ACTIVE / ISOLATION_NOT_ACTIVE（校验器现以 VALIDATION_FAILED reason=config_missing 表达，合入时须显式命名）/ ISOLATION_VALIDATION_FAILED / DEFAULT_MODE_EXPLICITLY_SELECTED。
- 直接运行二进制绕过隔离：默认 rhi_candidates=2（实测 viewer），不静默伪装隔离；校验器 inherit 无 env → exit 2 明确失败。若直接运行为正式支持入口，合入时须二选一：入口自校验或安全拒绝，待 GPT 裁。
- 覆盖：四 RHI 入口 editor/game/viewer/world_viewer 候选 2→1（B115）；smoke/tests [rhi] 双模式过（B115）；bench 无 Vulkan 行 NOT_VERIFIED。
- 继承：子/孙进程 devices=1；子进程清除 env → 2、重设用户 manifest → 1（继承可覆盖，辅助进程须复设校验）；兄弟进程 2；父 env 无回漏；隔离 env 若泄漏无关应用 vulkaninfo GPU 2→1，故 env 限定 WEFTFORGE 子进程。
- 并发：4 隔离 + 2 默认并发，隔离各 devices=1、默认各 2，杀一隔离进程其余 5 个 exit 0 继续，无共享污染/持久状态。
- 配置变化：manifest 移位副本仍 ACTIVE devices=1；驱动库路径无效 → UNAVAILABLE -9 exit 2；VK_ICD 与 VK_DRIVER_FILES 冲突时 devices=1（本 Loader 1.3.275 行为，不外推）；空 env → -9；权限不可读 NOT_VERIFIED（uid=0 绕过 mode bits）；Loader 版本变化 NOT_VERIFIED（仅 1.3.275）。
- fail-closed 独立复核 9/9 断言 exit 符合预期。
- RHI：默认/隔离身份全同（deviceUUID/driverUUID/extensions=161/queueFamilies=1），生命周期 10+10 cycles fails=0；未靠隐藏设备或伪造计数。UUID 去重仍独立防御候选未实施。

## 回滚
不设 env 即恢复默认双来源 devices=2；无文件改动、无需重启；两 manifest md5 全程不变（66aa5880…/d7239843…）。

## 未覆盖
真实 GPU/多适配器/混合显卡、Windows/macOS 启动链、Loader 其他版本、权限不可读、CROSS_BOOT OPEN、bench 入口，均 NOT VERIFIED/OPEN。
