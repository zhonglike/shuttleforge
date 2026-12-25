# WEFTFORGE 进程级 Vulkan 隔离策略候选 B115

状态：PROCESS_SCOPED_VULKAN_ISOLATION_DESIGN_READY 候选申请中；未合入正式分支/启动器，未改系统级或用户级正式配置。原型 tools/vulkan_isolation_check.py（fail-closed 校验器）。

## 适用范围
仅 WEFTFORGE 自身进程及其子进程（editor/game/viewer/world_viewer/smoke/tests 实测入口）。系统默认双 manifest 共存保留；兄弟进程与无关应用保持默认环境（B114/B115 实测）。

## 机制
启动器为子进程环境设置 VK_ICD_FILENAMES=<选定 manifest 绝对路径>（当前候选系统份 /usr/share/vulkan/icd.d/lvp_icd.json，用户份同样实测 devices=1；选哪份由所有权/持久性裁决，B113：用户份 home 持久兜底、系统份 overlay 可丢——策略须允许配置，不得硬编码唯一来源）。不写全局环境、不改 manifest。

## 启动前校验（fail-closed）
校验器以同一子进程环境跑探针，解析 vkCreateInstance/devices 后才判定：
- ISOLATION_ACTIVE：实例创建成功且 devices=期望值（当前 1），exit 0。
- ISOLATION_UNAVAILABLE：manifest 缺失/非法/实例创建失败（如 -9），exit 2，阻止以「隔离模式」启动并输出诊断。
- ISOLATION_VALIDATION_FAILED：配置缺失、双 manifest 并列致 devices=2、期望不符，exit 2。
- DEFAULT_MODE_EXPLICITLY_SELECTED：仅所有者/调用方显式选择默认双来源时，exit 0 且日志明示非隔离。
禁止静默回退：隔离失效不得伪装单设备模式继续运行。

## 继承规则
子进程默认继承 env（实测子/孙进程 devices=1）；子进程可清除/覆盖（实测清除→2、覆盖用户份→1），故辅助进程若需隔离须由启动器显式复设并校验，不得假设继承必然保留。兄弟进程不受影响（实测 devices=2）；父 shell 环境不被污染（实测 unset 保持）。

## 回滚
不设 env 即恢复默认双来源 devices=2（实测）；无文件改动、无需重启。两 manifest md5 全程不变（66aa5880…/d7239843…）。

## 未覆盖
真实 GPU/多适配器/混合显卡 NOT VERIFIED；Windows/macOS 启动链 NOT VERIFIED；Loader 版本变化行为未验证（当前 1.3.275）；CROSS_BOOT OPEN；RHI UUID 去重仍为独立防御候选、未实施，不得替代本策略或 Loader 来源治理。
