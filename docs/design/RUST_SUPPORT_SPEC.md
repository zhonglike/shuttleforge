# Shuttleforge Rust 支持规格

状态：**IMPLEMENTING（R0）** / Rust 侧 **NOT_VERIFIED**
登记：2026-12-24，所有者原话「告诉那个主引擎那边支持 rust」。
本文件是形态定版建议与分阶段验收口径；「支持 Rust」在 R2 验收前
不得对外宣称可用，R0 只证明 C ABI 种子接口存在。

## 1. 现状（2026-12-24 实查）

- 引擎本体 C++20，静态库分层（`weftforge_core` 等），公开头在
  `include/weftforge/`，此前**没有任何 `extern "C"` 稳定接口**。
- 插件层 `core/plugin.h`（WF-M1-007）：manifest + semver + API 版本
  检查 + 依赖解析，**静态注册，无动态加载、无热卸载**，注释明说
  ABI 策略未定前不宣称稳定插件 ABI。本规格即该 ABI 策略的 Rust 分支。
- ECS/场景/输入均为 C++ 接口（`scene/scene.h`、framework 各模块、
  输入抽象见 `MOBILE_TOUCH_CONTROLS_SPEC.md`），无语言中立层。
- 构建机（Muse Ubuntu VM）**无 rustc/cargo**（2026-12-24 实查
  `command not found`），且内存紧（Balloon 约 5.4GB）。因此 R0 不写
  Rust 代码、不装工具链（装工具链属环境变更，另行安排），只落
  C ABI 种子并如实记录缺失。

## 2. 形态定版

三层，职责不可混：

```
游戏逻辑 / 模组 (Rust, 开发者写)
        │  安全 API（所有权/借用由类型系统保证）
shuttleforge crate（安全封装，官方维护）
        │  unsafe FFI 调用，panic 隔离边界在此层
shuttleforge-sys crate（bindgen 风格的原始 C 声明，无逻辑）
        │  C ABI（唯一跨语言契约，版本化）
引擎 C ABI 层 wf_c_api.h（C++ 实现，extern "C"）
        │
引擎本体 C++20（core/scene/framework/RHI，不感知 Rust）
```

定版要点：

1. **C ABI 是唯一契约**。Rust 不直接绑 C++ 类/模板/STL；任何新能力
   先在 `wf_c_api.h` 以 C 形态暴露（不透明句柄 `wf_*_handle`、
   POD 结构体、状态码返回），再进 sys crate，再进安全封装。
   这样同一 ABI 将来也能服务其他语言，不为 Rust 开后门。
2. **Rust 定位 = 脚本/模组/插件语言**，不是引擎重写。引擎核心、
   RHI、渲染保持 C++；游戏逻辑、玩法系统、工具、模组可用 Rust 写，
   编译为动态库由引擎加载（R3）或静态链接进游戏可执行文件（R2 先行，
   与现静态插件注册一致）。
3. **安全封装层承担全部 unsafe**。开发者面对的 API 不出现裸指针、
   手动释放、回调生命周期裸奔；句柄用 RAII 包装，字符串用
   `&str`/`String` 进出，错误用 `Result<T, WfError>` 映射状态码。
4. **不引入运行时依赖**：Rust 侧不要求 async runtime、不要求 GC；
   每帧回调是普通函数调用，帧预算与 C++ 逻辑同口径计量。

## 3. 接口映射（分阶段，不一次全开）

| 域 | C ABI 形态 | 阶段 |
|---|---|---|
| 版本/日志 | `wf_c_api_version` / `wf_engine_version*` / `wf_log` | **R0 已落** |
| 数学 POD | `wf_vec3` + dot/length（纯函数，绑定自测用） | **R0 已落** |
| 生命周期 | `wf_engine_create/destroy`、`wf_on_update(dt)` 回调注册 | R1 |
| ECS 查询 | 实体句柄（u64 id+generation）、组件以 POD 批量读写、查询迭代器句柄；不暴露内部存储布局 | R2 |
| 场景 | 场景打开/保存、节点句柄、变换读写（与 `.wfscene` 格式同源） | R2 |
| 输入抽象 | 动作查询（键盘/手柄/触屏统一动作名，与触屏规格同一抽象层） | R2 |
| 事件 | 事件订阅回调（POD 载荷），取消订阅句柄 | R2 |
| 资产 | 句柄式加载/释放，路径 UTF-8，失败状态码具名 | R3 |
| 插件动态加载 | `.so/.dll/.dylib` 加载、manifest 校验（复用 plugin.h 语义）、卸载 | R3 |
| 热重载 | 见 §4 边界 | R4（开发期） |

原则：ECS 组件跨界一律 POD 拷贝或批量视图，不把 C++ 引用/迭代器
借给 Rust 跨帧持有；generation 校验防悬垂句柄，失效返回具名状态码
而非 UB。

## 4. 热重载边界

- 仅开发期（Editor/dev 构建），Shipping 禁用动态加载与热重载。
- 重载单位 = 整个 Rust 逻辑动态库；重载前引擎调用
  `wf_plugin_save_state`（开发者实现，状态序列化为字节块），
  新库加载后 `wf_plugin_restore_state` 回灌；未实现保存的插件
  重载即状态清零，编辑器须明示，不假装无损。
- 旧库卸载前必须注销全部回调/订阅；引擎侧以 generation 计数
  使旧句柄失效。卸载失败（仍有引用）拒绝重载并报错，不强卸。
- 热重载不改变存档/场景格式兼容口径；逻辑版本写入存档头，
  不兼容时具名拒绝加载。

## 5. Panic / 异常隔离（硬规矩）

- Rust 插件 crate 必须 `panic = "unwind"`；`panic = "abort"` 的
  插件拒绝加载（manifest 声明 + 加载时符号自检）。
- 每一个被引擎调用的 Rust 入口（回调、生命周期、事件处理）在
  安全封装层以 `catch_unwind` 包裹：panic 转为状态码
  `WF_ERR_PLUGIN_PANIC` + 日志（含 payload 文本），引擎继续运行，
  该插件标记故障并停用其回调，不连带其他插件。
- C++ 异常永不跨 C ABI：`wf_c_api.cpp` 每个导出函数 try/catch
  兜底转状态码。C ABI 函数不抛、不长跳、不回调未注册函数指针。
- 跨界字符串一律 UTF-8、NUL 结尾、所有权写死在头文件注释：
  引擎返回的 `const char*` 为静态/引擎所有，调用方不得释放；
  调用方传入的指针仅调用期间有效，引擎需要保留时自行拷贝。

## 6. 版本兼容策略

- `WF_C_API_VERSION` 单调递增整数，与引擎 semver 分开：
  只增不改（新增函数/枚举尾部追加）不升版；改签名/改语义/
  删函数必须升版，旧版插件在加载时被具名拒绝。
- 跨界结构体首字段 `uint32_t struct_size`，引擎按 min(传入,
  已知) 读取，允许尾部追加字段而不破旧插件。
- sys crate 版本与 C API 版本绑定发布（`shuttleforge-sys 0.x`
  注明对应 `WF_C_API_VERSION`）；安全封装 semver 独立，
  破坏性 API 变更升 major。
- 插件 manifest 沿用 `plugin.h` 语义：name/version/api_version/
  depends，api_version 即其编译所对的 `WF_C_API_VERSION`。

## 7. 协议（MITNC-1.0 关系）

- 引擎已登记：已发布版本 Apache-2.0 不可撤销，下个对外发布版本起
  MITNC-1.0（`LICENSE-MITNC-1.0.txt`，第三方协议不变）。
  `wf_c_api.h` 与未来官方 crate（sys + 安全封装）随引擎同协议走，
  在其发布版本生效，不单独提前变更。
- **Rust 依赖 crate 一律先登记 `docs/DEPENDENCIES.md`**（名称、
  版本、来源、协议、用途、链接方式）再引入，与现有 C++ 依赖
  同规矩；未登记不得进构建。优先 MIT/Apache-2.0 双许可生态
  惯例 crate；GPL/AGPL 等强 copyleft crate 不得静态链入
  引擎/官方 crate 分发物，如确需使用须隔离进程并单独裁定。
- 开发者自有 Rust 游戏代码协议归开发者，引擎不主张；模组分发
  遵守其所用 crate 与资产各自协议，引擎侧只提供登记工具口径。

## 8. 分阶段与验收

- **R0（本步，IMPLEMENTING）**：`wf_c_api.h` + 最小实现
  （版本/日志/数学 POD）进 `weftforge_core`；单 TU 编译 +
  小驱动运行验证。工具链缺失如实记录，Rust 侧 NOT_VERIFIED。
- **R1**：装 Rust 工具链（版本 pin + 登记 DEPENDENCIES），建
  `experimental/rust/` workspace：`shuttleforge-sys` +
  `shuttleforge` 骨架对接 R0 接口，`cargo test -j1` 全过，
  含 panic 隔离自测（故意 panic 的回调被转状态码、引擎存活）。
- **R2**：生命周期 + ECS 查询 + 场景 + 输入动作 + 事件的 C ABI
  与安全封装；一个 Rust 写的示例玩法逻辑静态链接跑通
  （开场景→查实体→读输入→改变换→存档重开一致）。
- **R3**：动态库插件加载/卸载 + manifest 校验 + 故障插件停用；
  Windows（windows-test-host）与 Ubuntu 双平台各验一次加载失败路径
  （版本不符/panic=abort/缺符号均具名拒绝）。
- **R4**：开发期热重载（状态保存/回灌/回调注销），Editor 内
  改一行 Rust 逻辑重载生效且场景不丢；Shipping 构建确认禁用。

每阶段验收只认实测证据（命令输出/日志/测试计数），不认
「应该能跑」；未验项标 NOT_VERIFIED，不升级 carrier/template/
READY 口径。

## 9. 非目标

- 不用 Rust 重写引擎核心/RHI；不绑 C++ 模板与 STL 容器；
- 不做 Rust 版编辑器；不承诺 crates.io 发布（发布属公开发布，
  保留项，须所有者点头）；
- 不因 Rust 支持改变现有 C++ 游戏逻辑路径，C++ 仍是一等公民。
