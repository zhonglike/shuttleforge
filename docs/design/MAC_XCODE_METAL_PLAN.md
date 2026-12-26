# Mac 端联动：Xcode 工程/调试 + Metal 渲染计划

2026-12-26 23:09 所有者指令（中转群原话）：「不急，习惯了，
拖的又不是一天两天，顺便加个 mac 端可联动 xcode 和那个渲染」。
本文件把 Mac 端联动 Xcode（工程生成/调试联动）与 Mac 渲染
（Metal 路径）纳入引擎计划并排期。节奏不急、按刀推进，
不抢 M7 门与编辑器真窗验收的优先级。

**口径不变**：本 VM 无 Mac、无 Metal 编译器、无苹果 GPU；
下列一切 Mac 侧事项在所有者 Mac 真机跑通前一律
NOT_VERIFIED。真实 GPU NOT_VERIFIED，carrier 0/4、
template 0/7、READY NONE，M7 交付门不因本计划变动。
A3 未授权不做。

## 现状衔接（已落地、未真机验）

- `docs/design/METAL_COMPATIBILITY.md`：双轨路线定版——
  短期 MoltenVK 转译、长期原生 Metal 后端；MSL 代码生成、
  能力结构、像素格式映射、纹理烹饪计划在
  `include/weftforge/render/metal_compat.h`，MSL 未经
  Metal 工具链编译。
- `include/weftforge/render/metal_surface91.h`（第九十一刀）：
  CAMetalLayer surface 决策层，APPLE 守卫
  `vkCreateMetalSurfaceEXT` 路径，具名拒绝，Mac 运行
  NOT_VERIFIED。
- `include/weftforge/render/cocoa_rhi92.h`（第九十二刀）：
  Cocoa swapchain 接线到 metal_surface91 决策层，Mac
  真机 NOT_VERIFIED。
- 编辑器 Cocoa 窗口层：`editor_cocoa_window89.h` /
  `editor_cocoa_wiring90.h`，键映射编译 NOT_VERIFIED。
- `native/macos-beach-loop/`：原生 Swift+MetalKit 海滩
  循环应用（build.command 双击编译），等所有者 Mac 首编
  回数，是第一份苹果实机证据的入口。
- CMake 已是构建真相源（Ninja/Make/MSVC 三路在用）；
  Xcode 工程尚未生成过。

## 目标形态

1. **Xcode 联动**：一条命令从 CMake 生成 Xcode 工程
   （`cmake -G Xcode`），所有者能在 Xcode 里打开引擎+
   编辑器 target、编译、断点调试、看 Metal 帧捕获；
   工程文件是生成物不入库，CMakeLists 保持唯一真相源。
2. **Mac 渲染**：编辑器与游戏在 Mac 上经 MoltenVK 先跑
   通 Vulkan 路径（surface91/cocoa_rhi92 接线真机验），
   之后原生 Metal 后端逐步吃独有能力（argument buffer、
   tile shading），与 METAL_COMPATIBILITY.md 双轨一致。
3. **调试联动**：Xcode 断点/LLDB 与编辑器日志、AICL
   console、Sequencer 播放状态互不冒充；Metal 帧捕获
   （GPU Frame Capture）作为渲染证据通道，截图/帧率
   回数进报告，不口头报绿。

## 排期（按刀，不急）

- **X1 工程生成**：CMake Xcode generator 适配——
  APPLE 守卫的 bundle 属性（Info.plist、签名 ad-hoc、
  deployment target 钉版）、scheme 命名（editor/game/
  tests）、生成脚本 `tools/mac-xcode/gen_xcode_project.sh`
  （第九十五刀 X1 已落地，Mac 上跑，VM 只做脚本静态校验；
  见 `tools/mac-xcode/README.md`）。验收：所有者 Mac 生成+
  打开+编译 editor target 回数。NOT_VERIFIED 至回数。
- **X2 调试联动**：LLDB 格式化脚本（ECS handle、Vec3、
  字符串视图 pretty-printer）、断点预置说明、编辑器
  `--x11/--win32/--cocoa` 工作目录约定在 Xcode scheme
  参数里预填。验收：Mac 上断点命中 editor 主循环截图。
  （第九十六刀 X2 已落地，文档/脚本层：
  `tools/mac-xcode/lldb/`——`weftforge_lldb.py` 格式化器
  17 项（类型/字段对源码 grep 核对；仓库无自研字符串视图
  类型、`std::string_view` 靠 libc++ 内置格式化器，不写
  假 printer）、`wf-breakpoints` 断点预置（core 主循环组
  + refusals 具名拒绝组，符号逐项核对）、
  `weftforge.lldbinit` / `breakpoints.lldb`、scheme 启动
  参数定版表（editor `--cocoa ... --frames 1000000`，手动
  预填、烘进 CMake 留后续刀）与崩溃日志符号化流程
  （.ips/.crash、dSYM 生成留存、UUID 匹配校验、
  symbolicatecrash/atos/LLDB 三路）见该目录 README；
  静态校验 `verify_lldb_x2.py` 111 项过，VM 无 lldb
  二进制、`lldb --batch` 试加载 SKIP 明写。Mac 真机
  断点命中/格式化显示/符号化 NOT_VERIFIED 至验收回数。）
- **X3 MoltenVK 真机**：依赖登记（版本/SHA/许可证进
  DEPENDENCIES.md 后才引入）、surface91/cocoa_rhi92
  真机创建 surface+swapchain+present 一帧，帧捕获留档。
  验收：Mac 实机帧+日志，真实 GPU 口径届时按证据改。
- **X4 原生 Metal 后端起步**：RHI 后端骨架（device/
  queue/command buffer/pipeline cache），MSL 离线编译
  `.metallib` 进包，beach-loop 预设在引擎内复现对照。
  验收：同场景 Vulkan(MoltenVK) vs Metal 帧差报告。
- **X5 打包**：.app bundle 组装、ad-hoc 签名、公证
  路径评估（需所有者 Apple ID，凭据归所有者，不代办）。
  （第九十九刀 X5 已落地脚本层：`tools/mac-xcode/package/`
  ——`package_app.sh` 把已构建 editor/game `.app` 或裸可执行
  文件组装为标准 bundle（Contents/MacOS、Info.plist 由 X1
  共用模板展开、bundle id 与 CMake 逐字一致、deployment
  13.0、Contents/Resources 资源清单逐项核对缺失具名拒绝、
  无正式图标明标 placeholder formal_assets=0）、ad-hoc
  签名 `codesign --force --deep --sign -` + `--verify
  --deep --strict` + `spctl` 评估（明写 ad-hoc 过不了
  Gatekeeper 公证、右键打开/所有者自用口径）、
  `--notarize-plan` 只打印 Developer ID + notarytool 公证
  清单、绝不索取不存储凭据；具名拒绝齐全、永不删文件、
  输出已存在未加 `--force` 拒绝；`--check`/`--dry-run`
  Linux 静态自检，静态校验 `verify_package_x5.py`。
  验收：所有者 Mac 打包 editor.app 回数（codesign verify
  输出 + 双击打开截图）。Mac 真机组装/签名/打开/公证
  全部 NOT_VERIFIED 至回数。）

每步独立成刀、可跳步暂停；X1 不依赖 X3，X3 不依赖 X2。
所有者 Mac 首编 beach-loop 回数后，X1/X3 排期可提前。

## 红线

- Xcode 工程文件（.xcodeproj）生成物不入库、不手改；
  改构建只改 CMake。
- 不引入未登记依赖；MoltenVK 引入前先登记来源/版本/
  SHA/许可证。
- Mac 证据只认真机回数（编译日志/截图/帧捕获/帧率），
  VM 静态校验不冒充 Mac 运行。
- 签名/公证/Apple ID 凭据归所有者，Muse 不代办不索取。
- 公开材料不写所有者物理位置；本计划同步公开仓时同规。
