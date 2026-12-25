# Vulkan 隔离门禁集成候选审计包 B119

申请状态：`PRE_DEVICE_CREATION_ISOLATION_GATE_INTEGRATION_CANDIDATE`（申请不等于正式合入批准，合入由所有者/GPT 单独决定）。基线 B118 `33e5cf3`+证据 `06c858d`，GPT 2026-12-16 16:58 B118 PASS。

## 设计
四正式入口（editor/game/viewer/world_viewer）`device_desc.isolation_mode=Isolated` → `Device::create` → `VulkanDevice::create`：先解析模式（env `WF_VULKAN_ISOLATION_MODE=isolated|default` 覆盖 desc，其他非空值在 vkCreateInstance 前 fail-closed），枚举后、设备选择与唯一 `vkCreateDevice`（src/rhi/vulkan_backend.cpp:1265）前以纯函数 `evaluate_isolation_gate(mode,candidates)` 判定。Isolated 要求 candidates=1（ACTIVE），否则 VALIDATION_FAILED 拒绝、attempts=0；显式默认 DEFAULT_MODE_EXPLICITLY_SELECTED 放行多候选并明示非隔离；Unspecified 明示 ISOLATION_NOT_ACTIVE 不冒充。门禁无 NDEBUG/assert 依赖，src/rhi 无线程/异步创建路径。

## Device 创建调用点清单
| 调用点 | 来源 | 经门禁 | 覆盖 |
|---|---|---|---|
| src/rhi/vulkan_backend.cpp:1265 vkCreateDevice（全仓 src/include 唯一实际调用） | VulkanDevice::create ← Device::create | 是，枚举后创建前 | 28 矩阵 + [b118] |
| apps/editor,game,viewer,world main.cpp | 正式入口 Isolated | 是 | 矩阵四入口 |
| apps/win32_acceptance/main.cpp:88 | Unspecified | 经同一函数但模式未指定，明示 NOT_ACTIVE | 未覆盖 OPEN |
| tools/dual_device_init_probe.cpp:24、tools/isolation_lifecycle_probe.cpp:37 | 独立诊断探针直调 vkCreateDevice | 否（非正式入口、不交付） | 登记限制，不冒充门禁覆盖 |
| tests Device::create 多处 | Unspecified（[b118] 显式 Isolated/Default） | 同一函数 | [b118] 17/18 断言 |

## 证据（B119 独立复核）
- 28 矩阵复跑 total=28 fails=0 exit 0（Release build-b118）；脚本断言 exit/state/candidates/ready，失败场景 gate 行在场时 attempts=0 严格断言（direct/both/no_icd 共 12 项），invalid_mode 4 项 attempts=unknown 但 exit=1 ready=0 且代码序在 vkCreateInstance 前，bad_icd 4 项 state=none exit=1 ready=0。gate 行 attempts 恒为创建前计数 0，ready 区分是否创建——口径如实登记，不覆盖 B118 原记录。
- 兼容：隔离单候选 ACTIVE candidates=1 ready=1 exit0；显式默认 candidates=2 ready=1 exit0；枚举失败 bad ICD exit1 未伪装；无效/大小写模式值 exit1 fail-closed；[b118] 默认 env 17 断言、隔离 env 18 断言全过。
- 构建配置：Release（build-b118，-O3 -DNDEBUG）矩阵 28/28；Debug（build-b119-debug viewer 64/64 build exit0）direct 双候选 exit1 attempts=0、隔离单候选 ACTIVE exit0。RelWithDebInfo/MinSizeRel/Windows/macOS NOT VERIFIED。
- 并发：B118 61/60/1 原样保留；B119 新跑 5 轮 planned=20 started=20 init_ok=15 rejected=5 terminated=0，每轮 post 兄弟默认 candidates=2，父 env unset，orphan=none。

## 已知限制 / 回滚
win32_acceptance Unspecified、诊断探针直调、真实 GPU/多适配器、Loader 其他版本、权限不可读（uid=0）、CROSS_BOOT OPEN。回滚：revert B118 提交恢复 B117 行为；或运行时显式 `WF_VULKAN_ISOLATION_MODE=default`（明示非隔离）。无 manifest/系统配置改动。
