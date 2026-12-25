# Vulkan 隔离门禁集成候选冻结 B120

申请状态 `PRE_DEVICE_CREATION_ISOLATION_GATE_INTEGRATION_CANDIDATE`（候选冻结 ≠ 正式合入批准，合入由所有者/GPT 单独决定）。

## 候选包内容
1. 唯一 Device 创建调用点：src/rhi/vulkan_backend.cpp:1265（B119 审计，B120 guard 复核 formal_sites=1）。
2. 统一门禁：枚举后、创建前 evaluate_isolation_gate（:1061）；无效模式值 vkCreateInstance 前 fail-closed。
3. 四入口 editor/game/viewer/world_viewer 默认 Isolated 经 Device::create。
4. 语义：Isolated 要求 candidates=1；显式 default（desc 或 WF_VULKAN_ISOLATION_MODE=default）放行多候选并明示 DEFAULT_MODE_EXPLICITLY_SELECTED；Unspecified 明示 ISOLATION_NOT_ACTIVE。
5. 双候选拒绝 attempts=0 ready=0 exit1；校验器缺失/异常不构成绕过（门禁进程内）。
6. Debug/Release 双配置验证（B119 + B120 复跑 viewer 三场景）。
7. 28 项矩阵 B118 28/28、B119 复核 fails=0。
8. 并发：B117 60/59/1、B118 61/60/1、B119/B120 各 20 planned/20 started/15 init_ok/5 rejected/0 terminated，孤儿 none。
9. 日志/退出码：gate 行 state/reason/candidates/vkdevice_create_attempts；拒绝 exit1。
10. 防回归：tools/vkcreatedevice_callsite_guard.py，负测 rogue 直调/裸别名/字符串查找/PFN 均 exit1 指名位置；首跑错误标签字面量误报保留（guard_first_run.log）后修正。
11. 回滚：revert B118 提交 33e5cf3，或运行时显式 default；旧二进制以 revision 行识别（viewer 输出 revision=），构建失败不运行旧产物（矩阵脚本以 build 目录产物为准）。
12. guard 自身失败/不可用：exit1=违规阻断、exit2=工具错误不得包装成功；建议 CI 中 guard 非零即阻断。

## 已知限制（NOT VERIFIED / OPEN）
- guard 覆盖限制：宏 token-pasting（vkCreate##Device）与运行时拼接字符串不可检出，B120 C4 负测实证 undetected。
- win32_acceptance Unspecified OPEN；tools 两诊断探针直调登记（diagnostic_sites=2，非正式入口）。
- RelWithDebInfo/MinSizeRel/Windows/macOS/LTO、真实 GPU/多适配器、CROSS_BOOT 均未验/OPEN。
