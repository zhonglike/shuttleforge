# Shuttleforge AICL 脚本支持规格（2026-12-25）

所有者定版：引擎兼容语言含自研 **AICL**（`.aijs` / `.aicl` 完全同格式，
C++20 运行时，三 AI 后端、强度 LOW–MAX 默认 HIGH、默认离线、密钥仅内存）。
AICL 与引擎同为所有者项目，但两仓独立发布线，引擎不 vendor AICL 源码
直至依赖登记完成。

## 可嵌入性盘点（2026-12-25 实查 AICL 仓 0.2.8）

| 项 | 结论 |
|---|---|
| Library API | 有：`src/aicl.hpp` 暴露 `lex/parse/semanticCheck/compile/runChunk/callValue/installStdlib/makeGlobals`，`Runtime` 结构体含 `networkOn=false`（默认离线）、`intensity="HIGH"`、`apiKey` 仅内存 |
| 解释器入口 | `runChunk(chunk, globals, args)`；`main.cpp` 的 loadSource 即 lex→parse→compile 三步，桥接可复刻 |
| 宿主函数注册 | 有：`Globals.vars[name] = Value::builtinFn(BuiltinFn{name, fn})`，stdlib 同机制 |
| CMake library 目标 | **无**：只有 `aicl` 可执行目标；嵌入需把 `src/{util,lexer,parser,compiler,vm,stdlib,ai}.cpp`（除 main）编入宿主，或 AICL 仓加 library 目标 |
| VM 步数/燃料限额 | **无**：vm.cpp 无 step/fuel/timeout 计数（仅调用深度 500）；死循环脚本宿主侧只能靠超时线程/进程隔离，A1 须补 |
| 全局状态 | `thread_local Runtime* g_rt`，多实例同线程串行可用，并行多世界 NOT_VERIFIED |
| 文件/网络权限 | NETWORK 权限门默认关；文件读写在 stdlib 内，引擎沙箱须在 A1 收紧（路径白名单） |

## 分级

- **A0 适配层（本批，VERIFIED 逻辑层）**：`include/weftforge/framework/aicl_host.h`
  - 脚本校验：`.aicl`/`.aijs` 双扩展名接受，其他具名拒绝
    （`AICL_BAD_EXTENSION/EMPTY_SOURCE/SOURCE_TOO_LARGE/BINARY_SOURCE`）
  - 宿主绑定表（点名 → AICL 全局名）：`engine.log→ENGINE_LOG`、
    `entity.spawn→ENTITY_SPAWN`、`entity.destroy→ENTITY_DESTROY`、
    `entity.alive→ENTITY_ALIVE`、`transform.set→TRANSFORM_SET`、
    `transform.get→TRANSFORM_GET`、`ai.think→AI_THINK`；映射 ECS 软件层
    （generational Entity 打包为 INT 句柄、stale 具名拒绝）与日志脱敏
  - AI 通道隔离：`AiPolicy` 默认离线，ASK/THINK/AIAPI 脚本在执行前
    具名拒绝 `AICL_AI_ONLINE_DENIED`；强度默认 HIGH（LOW/MEDIUM/HIGH/MAX，
    ULTRA→MAX）；**引擎侧不存密钥**（结构体无 key 字段），日志与错误
    消息经 `redact_secrets` 把 `sk-…` 打码
  - 沙箱限额：宿主调用预算/源码大小/内存记账/超时具名终止
    （`AICL_SANDBOX_*`）；注意 VM 字节码步数不限额（上表缺口），
    本层计量的是宿主调用，不是 VM 步数，不冒充
  - 解释器边界 `IAiclInterpreter`：未注册时 `run_script` 具名拒绝
    `AICL_INTERPRETER_MISSING`，绝不假跑
  - 测试 `tests/test_aicl_host.cpp` 5 例 48 断言单 TU 全过，已登记 CMake；
    全量构建待内存门
- **A1 真嵌入（2026-12-25 入仓完成，VERIFIED 单 TU 实跑）**：
  - 依赖登记：AICL 0.2.8（commit e85b127）vendor 入 `third_party/aicl/`
    （头文件 + 除 main 外 7 源文件 + LICENSE + 来源/SHA 注记 README）；
    许可证 **MIT**（AICL 尚未迁 MITNC，迁移在其发布线暂缓，如实登记
    `docs/DEPENDENCIES.md`）。选 vendor 而非 FetchContent 本地路径：
    干净检出（含公开仓）可复现、无需兄弟仓/网络、字节级 SHA 钉版；
    AICL 上游无 CMake library 目标，FetchContent 仍需本地源清单。
  - 桥接 `src/framework/aicl_runtime.cpp` 实现 `IAiclInterpreter`
    （`make_aicl_interpreter(script_dir)`），CMake 选项
    `WF_ENABLE_AICL` **默认 ON**（所有者自研语言、零外部依赖、一等
    脚本语言；OFF 整体裁剪运行时+桥接），目标 `weftforge_aicl`，
    vendored 源不带项目警告（第三方规则）。
  - 安全收紧：①超时隔离——每跑独立 worker 线程，超时置 VM 取消
    标志（vendored 补丁：每 1024 指令检查、E_TIMEOUT 不可被脚本
    TRY/CATCH 吞），500ms 宽限后仍卡（阻塞 builtin）则分离线程
    具名 `AICL_SANDBOX_TIMEOUT`，引擎线程永不被脚本挂住；②文件
    白名单——read/write/append/read_data/write_data/file_exists
    覆盖为脚本目录树内版本，`../`/绝对路径外/符号链接逃逸具名
    `AICL_SANDBOX_PATH_DENIED`，IMPORT 经 `Runtime.fileRoot` 同限；
    ③危险 builtin 具名拒绝：exit/env/input/parallel_map/
    __parallel_for/ai_ask/aiapi/sleep（`AICL_SANDBOX_DENIED`）；
    ④多世界限制：AICL `thread_local Runtime* g_rt`，一线程一
    解释器，平行多世界须各自解释器+HostBindings 且宿主绑定非
    线程安全由调用方串行化，平行多世界 NOT_VERIFIED。
  - vendored 补丁仅 `aicl.hpp`/`vm.cpp` 两文件（`WF-A1 patch`
    标记，上下游 SHA 对照表在 `third_party/aicl/README.md`），
    其余 6 源文件与上游逐字节一致。
  - 测试 `tests/test_aicl_runtime.cpp` 5 例（e2e spawn/transform/
    log x 1.5→4.5、THINK 离线拒绝+ai_ask 绕过拒绝、死循环
    TRY/CATCH 包裹仍超时具名终止且引擎续用、文件白名单
    内通外拒+IMPORT 外拒+exit 拒绝、坏参/stale 具名传播）已登记
    CMake（WF_ENABLE_AICL 时入 weftforge_tests/CTest）。内存紧
    本批证据：逐 TU -O0 编译 7 vendored + 桥接（-Wall -Wextra
    零警告）+ 等价 harness 实跑 **15/15 PASS
    `AICL_A1_HARNESS_OK`** + 测试 TU 单独编译过；Catch 全量套件
    待内存门，不冒充全量绿。
- **A2 热重载（2026-12-25 入仓完成，VERIFIED 单 TU 实跑）**：
  `framework/aicl_hot_reload.h` 内容 hash 检出（touch 不重载、
  mtime 回旧照检），候选新解释器+HostBindings 重注册试跑成功
  才替换、坏脚本回滚旧版具名 outcome，`EntityStatePolicy`
  PreserveEntities（默认，旧句柄有效位置连续）/ResetEntities
  （旧句柄具名 stale）二选一；真 .aicl 改文件移动方向改变
  端到端，测试 6 例 182 断言连跑两遍全过。限制具名：失败
  候选销毁实体新句柄重建计 unrestored、poll 非 OS watcher、
  全局不跨跑保留；OS 监视/编辑器控制台/平行多 world
  NOT_VERIFIED。
- **A3 AI 生成游戏逻辑管线（PLANNED）**：ASK/THINK 在线通道经所有者
  授权开启后，AI 生成 `.aicl` 逻辑 → 校验（semanticCheck + 沙箱试跑）
  → 入场景；密钥仅运行时内存、强度默认 HIGH、生成物 provenance 登记。

## 诚实口径

- A0 适配层逻辑 VERIFIED（单 TU 测试）；A1 真嵌入+A2 热重载入仓 VERIFIED（单 TU 实跑，Catch 全量待内存门）。
  引擎内 AICL 脚本执行已支持（WF_ENABLE_AICL 默认 ON）；在线
  ASK/THINK 通道仍默认离线具名拒绝，开启须所有者授权（A3）。
- 公开仓同步等下一批发布，不单独推送。
- carrier 0/4、template 0/7、READY NONE、真实 GPU NOT_VERIFIED 不变。
