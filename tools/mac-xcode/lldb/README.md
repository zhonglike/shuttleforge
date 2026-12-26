# Mac / Xcode 调试联动（X2）：LLDB 格式化、断点预置、scheme 配置、崩溃符号化

Shuttleforge 第九十六刀 B 组，计划见
`docs/design/MAC_XCODE_METAL_PLAN.md` 的 X2。X1 已把 Xcode
工程生成与 scheme 工作目录备好（`../README.md`）；本目录补
调试侧：LLDB pretty-printer、断点预置、scheme 启动参数约定、
崩溃日志符号化流程。

**口径**：本目录一切 Mac 侧行为（Xcode 里加载 LLDB init、
断点命中编辑器主循环、变量格式化显示、崩溃日志符号化）在
所有者 Mac 真机跑通回数前一律 **NOT_VERIFIED**。VM 只能跑
静态校验（`verify_lldb_x2.py`：py_compile、类型/字段/符号
对源码 grep 复核、假 SBValue 摘要单测）；VM 无 lldb 二进制，
`lldb --batch` 试加载在 VM 上是 SKIP 明写，不冒充已加载。
真实 GPU NOT_VERIFIED，carrier 0/4、template 0/7、
READY NONE、formal 0 不变。A3 未授权不做。

## 文件

| 文件 | 用途 |
|---|---|
| `weftforge_lldb.py` | LLDB Python 模块：type summary 格式化器（category `weftforge`）+ `wf-breakpoints` / `wf-formatters` 命令 |
| `weftforge.lldbinit` | LLDB init：导入模块 + 关 sharedlibrary 停靠噪声；显式 source，不靠自动加载 |
| `breakpoints.lldb` | 纯 LLDB 命令版断点预置（未导入 Python 模块时用），与 `wf-breakpoints` 同表 |
| `verify_lldb_x2.py` | 静态校验器，任何系统可跑：`python3 tools/mac-xcode/lldb/verify_lldb_x2.py` |
| 本文件 | scheme 调试配置 + 崩溃符号化流程 |

## Xcode scheme 调试配置

前置：先按 X1 生成工程
（`tools/mac-xcode/gen_xcode_project.sh --open`），三个
shared scheme 为 `weftforge_editor_app` / `weftforge_game` /
`weftforge_tests`，工作目录已由 CMake
`XCODE_SCHEME_WORKING_DIRECTORY` 预填为**仓库根目录**——
编辑器相对路径资源、`--work-dir .` / `--source-dir .` 默认值
都从仓库根出发，不要改成 build 目录或 .app 目录。

启动参数 X1 故意未预填（CMake 注释明写 launch arguments
属 X2）；本刀只动 `tools/mac-xcode/` 与计划文档、不改
CMakeLists，所以参数在 Xcode 里手动预填一次
（Edit Scheme → Run → Arguments → Arguments Passed On
Launch），下表是定版值。注意：scheme 是 CMake 生成物，
重跑生成脚本可能覆盖手动改动，覆盖后照表重填；把参数
烘进 CMake（`XCODE_SCHEME_ARGUMENTS`）留作后续刀，不在本刀
文件范围冒充已烘。

| scheme | 启动参数（逐行或空格分隔） | 说明 |
|---|---|---|
| `weftforge_editor_app` | `--cocoa --width 1920 --height 1080 --frames 1000000` | Mac 真窗路径。`--frames` 必须给大：`apps/editor/main.cpp` 只 pump `--frames` 帧（默认 6）就退出，不给大值窗口一闪而过、断点来不及看；关窗或 quit 仍可提前结束。与验收脚本 `build_run_macos.sh` 可见窗口径一致 |
| `weftforge_editor_app`（headless 对照） | `--frames 6` | 不带后端旗标即 headless；与真窗结果分开标注，不冒充 Cocoa |
| `weftforge_game` | （无） | game 只有 `--x11/--win32` 旗标、无 `--cocoa`（`apps/game/main.cpp`）；Mac 上默认 headless 后端，别给它填 `--cocoa` |
| `weftforge_tests` | （无） | 工作目录仓库根即可；单测过滤参数按需临时加，不预填 |

后端旗标互斥是具名拒绝、不是静默回退：`--cocoa` 与
`--win32/--x11` 同给报 `CocoaBackendConflict`，非 APPLE
构建给 `--cocoa` 报 `CocoaBackendRequiresApple`
（`include/weftforge/platform/window.h`）。Mac 上只填
`--cocoa` 一个；`--x11/--win32` 是其它平台的约定，写进
Mac scheme 只会触发拒绝路径——那正是下面 refusals 断点组
要看的，但不要当正常配置。

Run 配置其它项：Build Configuration 用 Debug（断点与变量
才有完整调试信息）；Debugger 选 LLDB（默认）；LLDB Init
File 指向本目录 `weftforge.lldbinit`（见下节）。

## LLDB init 加载方式与安全说明

三选一，推荐第 1 种：

1. **Xcode scheme**：Edit Scheme → Run → LLDB Init File
   填 `<仓库>/tools/mac-xcode/lldb/weftforge.lldbinit`。
   init 里的相对 import 假设 cwd = 仓库根，正是 scheme
   工作目录预填值。
2. **LLDB 控制台手动**（cwd = 仓库根时）：
   `command source tools/mac-xcode/lldb/weftforge.lldbinit`
   或直接
   `command script import tools/mac-xcode/lldb/weftforge_lldb.py`。
3. **`~/.lldbinit` 全局**（每会话都加载，绝对路径）：
   `command script import /path/to/repo/tools/mac-xcode/lldb/weftforge_lldb.py`

安全红线：**不要**为了让 cwd 下的 `.lldbinit` 自动执行而
设 `settings set target.load-cwd-lldbinit true`。LLDB 默认
false 是防「clone 一个仓库、cd 进去调试就被执行任意
Python」；本目录的 init 文件也故意不翻这个设置。显式
source / scheme 指定 init 文件已经够用，自动加载的便利
不值这个风险。

加载成功控制台打印一行
`weftforge_lldb: N formatters (category weftforge), ...`；
`wf-formatters` 列全部格式化器，`type category list` 可核
`weftforge` category 已 enable。

## Pretty-printer 清单（类型/字段与源码逐项核对）

全部是 LLDB Python summary 函数
（`type summary add -F`），字段名 grep 核对过下表头文件，
校验器每次重跑都复核，引擎改名会让校验变红而不是让
格式化器静默烂掉。

| 类型 | 显示形 | 源码 |
|---|---|---|
| `wf::Vec2` / `wf::Vec3` / `wf::Vec4` / `wf::Quat` | `Vec3(1.5, -2, 0)` 等 | `core/math.h`（x/y/z/w float） |
| `wf::Transform` | `Transform(position=Vec3(..), rotation=Quat(..), scale=Vec3(..))` | `core/math.h`（position/rotation/scale） |
| `wf::editor_ext::Vec3`（double）、`wf::adnl::Vec3` | `Vec3(..)` | `editor/editor_core_ext.h`、`runtime/adnl_bridge.h` |
| `wf::net::Vec3f` / `wf::net::Quatf` | `Vec3f(..)` / `Quat(..)` | `net/replication.h` |
| `wf::ecs::Entity`（ECS generational handle） | `Entity(index=7, generation=3)`；index=UINT32_MAX 显示 `Entity(invalid, ...)` | `framework/ecs.h`（index/generation，kNullEntity） |
| `wf::ecs::RemovedRecord` | `RemovedRecord(entity=.., component=.., tick=..)` | `framework/ecs.h` |
| `wf::framework::EntityId` | `EntityId(index=.., generation=..)` | `framework/logic.h` |
| `wf::Handle<T>`（任意 T，regex 注册） | `Handle(index=.., generation=..)` | `core/resource_handle.h` |
| `wf::assets::ResourceHandle` / `WeakResourceHandle` | 同上；weak 附 `id="..."` | `assets/resource_manager.h`（weak 多 `std::string id`） |
| `wf::JobHandle` | `JobHandle(id=42)`，id=0 显示 invalid | `core/job_system.h` |
| `wf::physics::ShapeHandle` | `ShapeHandle(version=2 hash=abcdef01...)` | `physics/physics_types.h`（content_hash[32]/version） |

**如实缺口（不写假 printer）**：

- **字符串视图**：仓库没有自研 string-view 类型，全树直接
  用 `std::string_view`（`core/config.h`、
  `render/debug_draw.h` 等）。libc++ 自带 LLDB 格式化器已
  覆盖它；按 libc++ 内部布局手写一个只会随标准库版本
  烂掉，故不注册、不冒充。
- `wf::rhi::*Handle`（Buffer/Image/Swapchain/Pipeline/
  DescriptorSet）是 `uint64_t` 别名（`rhi/rhi.h`，
  `kInvalidHandle == 0`），LLDB 本就打印整数，给别名挂
  summary 会误伤所有 uint64_t，不挂。

## 断点预置

导入模块后在 LLDB 控制台：

```
wf-breakpoints            # core 组（默认）
wf-breakpoints refusals   # 具名拒绝路径组
wf-breakpoints all
```

未导入模块时等价物：`command source tools/mac-xcode/lldb/breakpoints.lldb`
（纯 `breakpoint set --name`，与上同表、校验器核同步）。

core 组（符号均 grep 核对过源码）：`main`
（`apps/editor/main.cpp`，one-shot）、
`wf::editor::EditorApp::init` / `::frame` / `::render_ui`
（`src/editor/editor_app.cpp`）、`wf::create_window`
（`src/platform/window_headless.cpp`）。
`EditorApp::frame` 是主循环、每帧命中，`wf-breakpoints`
把它建为**禁用**，要用时 `breakpoint enable <id>`——X2
验收就是 Mac 上这个断点命中主循环的截图；纯 .lldb 版
无便携的「禁用刚建的那个」写法，故建为启用、注释明写
命中后自行 disable。

refusals 组（具名拒绝路径）：`wf::decide_window_factory`、
`wf::select_window_backend`（`platform/window.h`，含
`CocoaBackendConflict` / `CocoaBackendRequiresApple` /
`CocoaBackendNotRegistered` 决策）、
`wf::editor::cocoa90::select_editor_backend`
（`editor/editor_cocoa_wiring90.h`）、
`wf::editor::cocoa90::register_cocoa_window_bridge`
（`src/editor/cocoa_window.mm`，APPLE-only，非 Mac 构建
0 locations 属预期）、`wf::rhi::Device::create`、
`wf::rhi::VulkanDevice::create_swapchain`
（`src/rhi/vulkan_backend.cpp`，`CocoaMetalSurfaceNotWired`
拒绝在此函数内，X3 接线前 Mac 跑 `--cocoa` 预期停在这里
或以该名退出——记 BLOCKED，不记通过）。

header-inline 的三个符号（decide/select 两个）编译器未必
发 out-of-line 副本，LLDB 可能报 0 locations；
`wf-breakpoints` 逐条打印 locations 数与原因，不静默吞。

## 崩溃日志符号化流程（.ips / .crash + dSYM）

全流程 Mac 侧，NOT_VERIFIED 至真机走通一次。原则：符号化
只认与崩溃二进制 **UUID 完全一致** 的 dSYM；UUID 对不上
的符号化结果是假的，宁可留地址。

### 1. 先保证有 dSYM 并留存

- Xcode Debug 配置默认 Debug Information Format = DWARF
  （调试信息散在 .o 里、无独立 dSYM，崩溃后换机器/清
  build 目录即丢）。要留存的构建（Release /
  RelWithDebInfo 或任何要发出去跑的包）把 Build Settings →
  Debug Information Format 设为 **DWARF with dSYM File**；
  或对已有二进制手动生成：
  `dsymutil <binary> -o <binary>.dSYM`（strip 之前做，
  strip 后再 dsymutil 只剩空壳）。
- 每次留存构建把 **二进制 + .dSYM + git revision** 一起
  归档（编辑器启动行打印 `version=/revision=`，崩溃时
  先对这个）。dSYM 丢了且 build 目录已清 = 该崩溃不可
  符号化，如实记，不拿相近构建的 dSYM 凑。

### 2. 拿崩溃日志

- 本机：`~/Library/Logs/DiagnosticReports/` 下
  `<进程名>-<日期>.ips`（macOS 12+；更老是 `.crash` 文本），
  或 Console.app → Crash Reports。
- `.ips` 结构：首行 JSON 头（app 名/版本/bundle id），
  其后 JSON 正文（exception、faultingThread、threads 的
  frames 含 imageIndex/imageOffset、usedImages 含每个
  镜像的 uuid/path）。`.crash` 是纯文本，含 Binary Images
  段（每镜像 load 地址 + UUID）。

### 3. UUID 匹配校验（符号化前必做）

```sh
# 崩溃日志里 usedImages / Binary Images 段记下 editor 镜像 UUID
dwarfdump --uuid <binary>          # 二进制每架构一行 UUID
dwarfdump --uuid <binary>.dSYM     # 必须与日志中 UUID 逐字一致
# 按 UUID 反查本机 dSYM（Spotlight 索引过的）：
mdfind "com_apple_xcode_dsym_uuids == <UUID>"
```

三处（日志 / 二进制 / dSYM）UUID 一致才继续；不一致就停，
回第 1 步找对构建的归档。

### 4. 符号化（三条路，任选其一并留档命令与输出）

a) **symbolicatecrash**（整份日志一次符号化，首选）：

```sh
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
# 路径随 Xcode 版本变，先定位：
find /Applications/Xcode.app -name symbolicatecrash 2>/dev/null
<symbolicatecrash 路径> -o symbolicated.crash <原始>.ips
# dSYM 靠 Spotlight 按 UUID 找；找不到时把 .dSYM 放到
# 与 .ips 同目录再跑。
```

b) **atos**（只查某几帧）：

```sh
# .crash 文本：地址与 load 地址都在日志里
atos -arch arm64 \
  -o <binary>.dSYM/Contents/Resources/DWARF/<binary 名> \
  -l <Binary Images 段的 load 地址> <帧地址> [<帧地址>...]
# .ips：帧给 imageOffset；arm64 PIE 的 __TEXT 基址为 0 时
# 可用 -l 0 以 offset 直接查，先拿一帧已知函数验证再批量信
atos -arch arm64 -o <dSYM 内 DWARF 文件> -l 0 <imageOffset>
```

c) **LLDB**（手头有二进制+dSYM 时交互查）：

```
target create <binary>
target modules add <binary>.dSYM
image lookup --address <地址>   # 或 image lookup -v -a <地址>
```

### 5. 留档

符号化输出与原始 .ips/.crash、所用 dSYM 的 UUID、
git revision 一起存进当次报告；报告里写清哪条路
（a/b/c）与 UUID 核对结果。未符号化的帧（系统库无 dSYM）
保留地址原样，不猜函数名。

## 静态校验（VM 可跑）

```sh
python3 -m py_compile tools/mac-xcode/lldb/weftforge_lldb.py
python3 tools/mac-xcode/lldb/verify_lldb_x2.py
```

校验器逐项：py_compile；每个格式化器类型声明与字段名对
所引头文件 grep；每个断点符号对所引源码 grep 且
`breakpoints.lldb` 同步；摘要函数对假 SBValue 的行为
（含 invalid handle、不可读子字段降级）；init/README
引用路径存在且 init 不翻 load-cwd-lldbinit；有 `lldb`
二进制时真跑 `lldb --batch` 导入，无则明写 SKIP。

## NOT_VERIFIED 清单（本刀）

- Xcode scheme 里填启动参数/LLDB Init File 后真跑；
- LLDB 在 Mac 上 import 模块、格式化器在变量视图的实际
  显示（尤其 `wf::Handle<T>` regex 与 weak handle 的
  std::string 子摘要）；
- 断点命中 editor 主循环（X2 验收截图）、refusals 组
  inline 符号的 locations 数；
- .ips/.crash 实际符号化（symbolicatecrash/atos/LLDB
  三路）与 dSYM 生成留存；
- `--cocoa` 真窗本身（X3 前预期 `CocoaMetalSurfaceNotWired`
  具名拒绝，见上）。

验收（X2）：所有者 Mac 上 scheme 填好参数、断点命中
editor 主循环截图回数。此前以上全部 NOT_VERIFIED。
