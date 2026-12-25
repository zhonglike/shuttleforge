# Shuttleforge-cut-1224bC

> ## 【临时阉割版 Temporary cut-down build】
>
> 功能大幅裁剪、**未开发完成**、**不是引擎主体**，随时停更、被引擎主体取代。
> Heavily cut-down, **unfinished**, **not the main engine**; may stop updating
> at any time and be superseded by the main engine.

版本 v1.0.3 源码快照（2026-12-25）。原生 C++17 + OpenGL 3.3 桌面 /
OpenGL ES 3.0 移动，四平台入口 Windows / macOS / Android / iOS，非网页运行时。
与仓库根目录的引擎主体（C++20 + Vulkan 优先）是两个东西，仅共享
math/rng/time 小模块（`engine/src/shuttleforge/`）；本目录不是 Vulkan，
macOS/iOS 走 OpenGL 兼容层。

## 真实状态 / Honest status

- 主体 `engine/src/engine.cpp` 约 4958 行单文件 + 平台入口与 audio/net/scripting/gl 小模块。
- 多个功能为半成品或未做：联机公网未验证（代码内服务器地址已替换为
  `127.0.0.1` 占位，需自备服务器）、更新系统未真发布、真机触控/试听未验、
  M1 性能未实测、视觉非写实。不得宣称完成或写实。
- 游戏资产（约 155MB）**不随本目录公开**，仅保留源码与资产许可清单
  `ASSETS_LICENSES.md`；无资产时场景不完整。
- 字体图集为 MiSans 子集烘焙（Font by MiSans，免费商用，见
  `engine/src/font_atlas2.h` 头注）。

## 构建 / Build

见 `engine/build_linux.sh`、`engine/build_mac.command`、`engine/build_win.sh`、
`engine/android/build_apk.sh` 与 `engine/xcode/`。资产需另行准备到
`engine/assets/`（models/*.cfm、tex/*.raw、audio/*.wav）。

## 许可证 / License

与主仓相同：MITNC-1.1（见仓库根 `LICENSE`），source-available，非 OSI
开源协议，不对 Anthropic/Claude 等 Excluded Parties 授予权利。第三方资产
许可见 `ASSETS_LICENSES.md`。
