# MoltenVK 依赖登记与获取门（X3）

Shuttleforge 第九十七刀 B 组，计划见
`docs/design/MAC_XCODE_METAL_PLAN.md` 的 X3，登记见
`docs/DEPENDENCIES.md` 的 X3 节，路线见
`docs/design/METAL_COMPATIBILITY.md`：MoltenVK 是
Vulkan→Metal 转译层，**短期过渡**——现有 Vulkan 路径
不改代码先在 Mac 上跑起来拿实机证据；**长期是原生
Metal RHI 后端（X4）**，MoltenVK 届时保留为对照/兜底。

**口径**：本刀只登记方案、钉版本、写查找逻辑与获取
脚本静态校验。**未下载、未链接、未运行**——VM 无
Mac / Metal 工具链，Mac 真机一切行为在所有者 Mac
跑通回数前一律 **NOT_VERIFIED**。零预算：不自动下载
大依赖，真实下载须所有者点头。

## 登记摘要（以 DEPENDENCIES.md 为准）

| 项 | 值 |
|---|---|
| 来源 | KhronosGroup/MoltenVK（GitHub 官方仓库与 release） |
| 钉版 | **v1.2.11**（登记为准；未下载校验，Mac 获取时先核对该 release 与资产名真实存在，若已更新/不存在，先改登记再获取） |
| SHA-256 | **待获取时记录**——未下载就没有 SHA，不编造；下载后把 tarball 与 dylib 的 SHA-256 回填 DEPENDENCIES.md 才算引入 |
| 许可证 | Apache-2.0（获取时以包内 LICENSE 原文复核） |
| 主推获取 | 官方 release tarball（版本可钉、可记 SHA），经本目录脚本的批准门下载 |
| 备选 | Homebrew `brew install molten-vk`（快，但版本可能漂移偏离钉版，须记录实际版本）；源码构建（KhronosGroup/MoltenVK 仓库，`fetchDependencies` + `make macos` 一类流程，重，最后手段） |
| 配套 | Vulkan 头文件/loader 仍由 `find_package(Vulkan)` 提供（LunarG Vulkan SDK 或 Homebrew `vulkan-headers`/`vulkan-loader`）；MoltenVK 不替代头文件来源，包内布局获取时核对 |

## 用法

```sh
# 静态探查（默认，任何系统可跑，下载零字节）：
# 逐个候选路径报 absent，或 WF_MVK_FOUND + 大小/SHA-256
tools/mac-xcode/moltenvk/check_moltenvk.sh --check

# Mac 构建脚本真需要时：缺失即具名失败退出
tools/mac-xcode/moltenvk/check_moltenvk.sh --check --require

# 真实下载（仅 macOS，且必须所有者先点头）：
# 无 --owner-approved 一律具名拒绝 WF_MVK_E_NO_OWNER_APPROVAL
tools/mac-xcode/moltenvk/check_moltenvk.sh --fetch --owner-approved
```

下载落点默认 `third_party/moltenvk-local/`（已进
`.gitignore`，**永不入库**；`WF_MOLTENVK_HOME` 可改）。
脚本永不删文件；下载/解包失败具名报错
（`WF_MVK_E_DOWNLOAD_FAILED` / `WF_MVK_E_EXTRACT_FAILED`），
不静默降级、不猜 SHA。

候选探查路径与 CMake 查找 HINTS 一致：
`$WF_MOLTENVK_ROOT`、本地 vendor 目录、Homebrew
（`/opt/homebrew/opt/molten-vk`、`/usr/local/opt/molten-vk`）、
`~/VulkanSDK/macOS`。

## CMake 接入（默认关）

```sh
cmake -DWF_ENABLE_MOLTENVK=ON \
      -DWF_MOLTENVK_ROOT=<MoltenVK 安装前缀>   # 可选，探查路径已含 Homebrew/vendor
```

- `WF_ENABLE_MOLTENVK` 默认 **OFF**；非 APPLE 平台
  构建零影响（误开只具名 WARNING 并忽略）。
- APPLE + ON 时 `find_library(MoltenVK)` 查找；找到才
  建 imported target `wf_moltenvk` 链接
  `weftforge_graphics` 并定义 `WF_HAVE_MOLTENVK=1`，
  STATUS 打印实际路径。
- 找不到具名 WARNING `WF_MOLTENVK_NOT_FOUND` 并保持
  未启用——**不假装启用、不自动下载**；CMake 里没有
  FetchContent 拉取 MoltenVK 的路径，零预算下任何
  自动下载都须所有者点头另行立项。
- `find_package(Vulkan REQUIRED)` 语义不变：Mac 上
  仍需 Vulkan 头文件/loader（SDK 或 Homebrew），
  MoltenVK 是其下方的 Metal 转译实现。

## 静态校验

```sh
bash -n tools/mac-xcode/moltenvk/check_moltenvk.sh
python3 tools/mac-xcode/moltenvk/verify_moltenvk_x3.py
```

校验内容：脚本语法、`--check` 只探查不下载、
`--fetch` 无批准具名拒绝、CMake 选项默认 OFF 且无
FetchContent、登记含钉版/许可证/待记录 SHA/
NOT_VERIFIED、vendor 目录被 gitignore。静态校验
不冒充 Mac 运行。

## NOT_VERIFIED 清单（本刀）

- v1.2.11 release 与资产名在 GitHub 的实际存在性
  （未联网下载核对，获取时第一步核）；
- tarball/dylib 的 SHA-256（待获取时记录）；
- Mac 上下载、解包、包内布局（dylib/头文件/ICD json）；
- CMake 在 APPLE 上找到并链接 MoltenVK、Xcode 工程
  内链接与签名（X1/X5 衔接）；
- surface/swapchain/present 真机一帧与帧捕获
  （X3 验收本体，未做）；
- 与原生 Metal 后端（X4）的帧差对照。

验收（X3）：所有者点头后在 Mac 获取钉版、回填
SHA、CMake 链接跑通 surface 一帧回数。此前以上
全部 NOT_VERIFIED；carrier 0/4、template 0/7、
READY NONE、真实 GPU NOT_VERIFIED 口径不变。
