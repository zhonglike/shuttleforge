# Mac / Xcode 工程生成（X1）

Shuttleforge 第九十五刀 B 组，计划见
`docs/design/MAC_XCODE_METAL_PLAN.md` 的 X1。
一条命令从 CMake 生成 Xcode 工程，在 Xcode 里打开
编辑器 / 游戏 / 测试 target 编译、断点调试。

**口径**：生成与编译只能在 Mac 真机上验。VM 无
Mac / Xcode / Metal 编译器，本目录一切 Mac 侧行为在
所有者 Mac 跑通回数前一律 **NOT_VERIFIED**；脚本的
`--check` / `--dry-run` 只是静态自检，不冒充 Mac 运行。

## 用法（Mac 上）

```sh
# 仓库根目录执行：生成 build-xcode/weftforge.xcodeproj
tools/mac-xcode/gen_xcode_project.sh

# 生成并直接打开 Xcode
tools/mac-xcode/gen_xcode_project.sh --open

# Intel 或 universal binary
tools/mac-xcode/gen_xcode_project.sh --arch x86_64
tools/mac-xcode/gen_xcode_project.sh --arch 'arm64;x86_64'

# 透传额外 cmake 参数（追加在最后，可覆盖默认值）
tools/mac-xcode/gen_xcode_project.sh -- -DWF_WERROR=OFF
```

前置：Xcode（完整安装，非仅 Command Line Tools，
脚本用 `xcodebuild -version` 校验）+ CMake ≥ 3.24。
缺失或版本不够时脚本具名报错
（`WF_XCODE_E_NO_XCODEBUILD` / `WF_XCODE_E_NO_CMAKE` /
`WF_XCODE_E_CMAKE_TOO_OLD` 等），不静默降级。

非 macOS 主机上直接运行会具名拒绝
（`WF_XCODE_E_NOT_DARWIN`）；静态自检模式任何系统可跑：

```sh
tools/mac-xcode/gen_xcode_project.sh --check    # 布局/target/.gitignore 校验 + 打印计划命令
tools/mac-xcode/gen_xcode_project.sh --dry-run  # 只打印将执行的 cmake 命令
tools/mac-xcode/gen_xcode_project.sh --help
```

脚本幂等：重跑即在同一生成目录重新 configure。
若生成目录曾被别的 generator 配置过，cmake 会报错，
脚本具名提示（`WF_XCODE_E_GENERATE_FAILED`）——
删生成目录重来由人手动做，脚本永不删文件。

## 生成物位置

- 默认 `<仓库>/build-xcode/weftforge.xcodeproj`
  （`--build-dir DIR` 或环境变量 `WF_XCODE_BUILD_DIR`
  可改到仓库外）。
- `build-xcode/`、`*.xcodeproj/`、`*.xcworkspace/`、
  `xcuserdata/` 等已进 `.gitignore`。
- deployment target 钉版 macOS **13.0**
  （`--deployment-target` / `WF_MACOS_DEPLOYMENT_TARGET`
  可覆盖），与 `native/macos-beach-loop` 一致
  （其 `LSMinimumSystemVersion` 与 `-target
  arm64-apple-macosx13.0`）。
- 架构默认 `arm64`（`--arch` /
  `WF_OSX_ARCHITECTURES` 可覆盖）。

## Scheme 命名

CMake 生成的 scheme 以 target 名命名，三个 shared
scheme 由 CMakeLists.txt APPLE 段（X1）的
`XCODE_GENERATE_SCHEME` target 属性逐个开启；
全局 `CMAKE_XCODE_GENERATE_SCHEME` 故意保持 OFF，
否则数百个 demo/test target 会各生成一个 scheme
淹没 Xcode。脚本生成后逐个校验 scheme 文件存在，
缺失具名报错 `WF_XCODE_E_SCHEME_MISSING`。

| 用途 | CMake target | scheme 名 | 形态 |
|---|---|---|---|
| editor | `weftforge_editor_app` | `weftforge_editor_app` | `.app` bundle |
| game | `weftforge_game` | `weftforge_game` | `.app` bundle |
| tests | `weftforge_tests` | `weftforge_tests` | 命令行可执行文件（非 bundle） |

scheme 工作目录预填为仓库根目录
（`XCODE_SCHEME_WORKING_DIRECTORY`），编辑器相对路径
资源与 `--work-dir` 约定从仓库根出发。

## Bundle 与签名（CMake APPLE 段，X1）

editor / game 在 APPLE 下设 `MACOSX_BUNDLE`，共用
本目录 `Info.plist.in` 模板（CMake 生成时按 target
替换 `MACOSX_BUNDLE_*` 变量；模板是源码，bundle 内
展开的 `Info.plist` 是生成物）。bundle id 分别为
`tech.zhonglike.shuttleforge.editor` /
`tech.zhonglike.shuttleforge.game`。

签名只做 ad-hoc（`CODE_SIGN_STYLE=Manual`、
`CODE_SIGN_IDENTITY="-"`、`DEVELOPMENT_TEAM` 为空），
本地构建不被 Gatekeeper 拦、不索取任何凭据。
正式签名 / 公证（X5）需所有者 Apple ID，凭据归
所有者，Muse 不代办不索取。

注意：bundle 化后 `$<TARGET_FILE:weftforge_game>`
等指向 `.app` 内部二进制；`shipping_package` 等
打包路径在 Mac 上的行为未经验证，属 X5 范围。

## 调试联动（X2，第九十六刀已落地文档/脚本层）

入口：[`lldb/README.md`](lldb/README.md)。含 LLDB
pretty-printer（`lldb/weftforge_lldb.py`，ECS handle、
Vec3 等 17 项，类型/字段对源码核对；仓库无自研字符串
视图类型，`std::string_view` 靠 libc++ 内置格式化器）、
断点预置（`wf-breakpoints` core/refusals 两组 +
`lldb/breakpoints.lldb`）、scheme 启动参数定版表
（editor `--cocoa --width 1920 --height 1080
--frames 1000000`，Xcode 里手动预填）、LLDB init 加载
与 `target.load-cwd-lldbinit` 安全说明、崩溃日志
符号化流程（.ips/.crash + dSYM + UUID 校验）。
静态校验 `python3 tools/mac-xcode/lldb/verify_lldb_x2.py`。
Mac 真机断点命中 editor 主循环仍 NOT_VERIFIED（X2 验收），
不冒充调试联动已通。X4 原生 Metal 后端、X5 打包
公证见计划文件，互不阻塞。

## MoltenVK 依赖登记（X3，第九十七刀已落地登记/脚本层）

入口：[`moltenvk/README.md`](moltenvk/README.md)。
KhronosGroup/MoltenVK 钉版 v1.2.11 登记进
`docs/DEPENDENCIES.md`（Apache-2.0、SHA 待获取时
记录不编造、官方 release 主推 / Homebrew 备选 /
源码构建最后手段）；CMake `WF_ENABLE_MOLTENVK`
默认 OFF、APPLE 本地查找、找不到具名 WARNING、
不自动下载无 FetchContent；获取脚本
`moltenvk/check_moltenvk.sh` 默认 `--check` 只探查，
真实下载须 `--fetch --owner-approved` 所有者点头。
静态校验 `python3 tools/mac-xcode/moltenvk/verify_moltenvk_x3.py`。
未下载、未链接、未运行，Mac 真机 NOT_VERIFIED
（X3 验收：点头获取+回填 SHA+surface 一帧回数）；
MoltenVK 是短期过渡，长期原生 Metal 后端（X4）。

## .app 打包（X5，第九十九刀已落地脚本层）

入口：[`package/README.md`](package/README.md)。
`package/package_app.sh` 把已构建 editor/game `.app` 或裸
可执行文件组装为标准 bundle（Info.plist 由本目录共用模板
展开、bundle id 与 CMake 一致、deployment 13.0、Resources
资源清单逐项核对、无正式图标明标 placeholder
formal_assets=0），ad-hoc 签名 + `codesign --verify` +
`spctl` 评估（ad-hoc 过不了 Gatekeeper 公证，右键打开/
所有者自用），`--notarize-plan` 只打印 Developer ID +
notarytool 公证清单、凭据归所有者绝不索取。静态校验
`python3 tools/mac-xcode/package/verify_package_x5.py`。
Mac 真机组装/签名/双击打开 NOT_VERIFIED（X5 验收：打包
editor.app 回 codesign verify 输出 + 打开截图）。

## 红线

- `.xcodeproj` 是生成物：**不入库、不手改**。
  改构建只改 CMakeLists.txt，然后重跑脚本。
- CMake 是构建真相源；本目录脚本只是生成入口，
  不另立构建逻辑。
- 签名 / 公证 / Apple ID 凭据归所有者。
- Mac 证据只认真机回数（编译日志 / 截图 / 帧捕获 /
  帧率）；静态校验不冒充 Mac 运行。
- 公开材料不写所有者物理位置。

## NOT_VERIFIED 清单（本刀）

- Mac 上实际生成 `.xcodeproj`、shared scheme 落盘位置；
- Xcode 打开工程、editor / game / tests 编译与运行；
- `.app` bundle 组装、Info.plist 展开、ad-hoc 签名；
- Cocoa 窗口 / CAMetalLayer / Metal 渲染（X3/X4）；
- LLDB 断点调试联动真机命中（X2 脚本/文档已落地，
  见 `lldb/README.md` 的 NOT_VERIFIED 清单）。

验收（X1）：所有者 Mac 生成 + 打开 + 编译 editor
target 回数。此前以上全部 NOT_VERIFIED。
