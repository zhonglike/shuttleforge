# Shuttleforge

> ## ⚠️ 未开发完成 / Work in progress — not production-ready
>
> 本仓库是开发中的原生 AI 游戏引擎源码快照，**尚未开发完成，不可用于生产**。
> 未完成的部分（实验性音频适配器、内部证据/报告、正式美术与音频资产、模板交付载体等）
> **未公开**，保留在本地继续开发。公开内容为大部分引擎源码，供学习与评估。
>
> This repository is a source snapshot of a native AI game engine **still under
> development. It is not finished and not production-ready.** Unfinished parts
> (experimental audio adapter, internal evidence/reports, formal art/audio
> assets, template delivery carriers) are **not included** and remain in local
> development. Most of the engine source is published here for study/evaluation.

原生 AI 游戏引擎：C++20 核心、Vulkan 优先渲染、原生编辑器，运行时不含网页技术。
原名 WEFTFORGE，2026-12-17 更名为 Shuttleforge（源码内 `weftforge` 命名空间为历史名称）。
Native AI game engine: C++20 core, Vulkan-first rendering, native editor, no web
technology in the game runtime. Formerly WEFTFORGE, renamed Shuttleforge on
2026-12-17 (the `weftforge` namespace in code is the historical name).

## 真实状态 / Honest status (2026-12-25)

| 里程碑 Milestone | 状态 Status |
|---|---|
| M0–M6 基础/内核/图形/编辑器/世界/物理/环境 | ✅ 已完成 (core closed) |
| M7 模板交付门 Template delivery gate | 🔄 **未关闭** — carrier 0/4, template 0/7, READY NONE |
| M8 天空/海洋/体积云 Sky, ocean, volumetric clouds | 🔄 推进中 in progress |
| M9 捕获/编码 Capture & encode | 🔄 推进中 in progress |
| M10+ Sequencer/过场 | 🔄 推进中 in progress |
| M11+ 展示场景 Showcase scenes | 🔄 推进中，正式资产未完成 formal assets pending |
| 真实 GPU 验证 Real-GPU verification | ❌ **待验证** — 目前证据为 CPU 软件渲染与 llvmpipe/lavapipe 软件设备 |

只有通过测试的功能才标记 VERIFIED；软件渲染图是引擎渲染图，**不是实机游戏截图**。
Only test-backed features are VERIFIED. Software-rendered images are engine
renders, **not gameplay screenshots**.

## 构建 / Build (Ubuntu)

要求 Requirements: CMake ≥ 3.24, Ninja, GCC 13+ (C++20), Python 3；Vulkan 头文件/加载器
与 X11 为可选系统依赖（见 `docs/DEPENDENCIES.md`）。

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
./build/weftforge_smoke --ticks 5 --config config/weftforge.default.cfg
```

macOS 原生 Metal 海滩循环演示在 `native/macos-beach-loop/`（双击 `build.command`）。
The native macOS Metal beach-loop demo lives in `native/macos-beach-loop/`
(double-click `build.command`).

## 结构 / Layout

```text
include/   公共头文件 public headers
src/       引擎实现 engine implementation
apps/      原生入口（编辑器/游戏/查看器/smoke）native entry points
tests/     自动化测试 automated tests (Catch2/CTest)
tools/     生成器与审计工具 generators & audit tools
shaders/   着色器 shaders
assets/    程序化占位资产与测试模型 procedural assets & test model
native/    macOS Metal 演示 native macOS demo
docs/      架构/设计/依赖台账 architecture, design, dependency ledger
```

## 临时阉割版 / Temporary cut-down build

`editions/shuttleforge-cut-1224bC/` 内含【临时阉割版 Temporary cut-down
build】：功能大幅裁剪、未开发完成、不是引擎主体，随时停更被主体取代。
详见该目录 README。

`editions/shuttleforge-cut-1224bC/` contains a temporary cut-down build:
heavily cut-down, unfinished, not the main engine, and may stop updating
at any time and be superseded by the main engine. See its README.

## 未公开部分 / Not included

实验性未完成模块、内部测试证据与报告大媒体、正式美术/音频资产、模板交付载体、
以及独立的音乐实验室项目，均不在本仓库内。
Experimental unfinished modules, internal test evidence/report media, formal
art/audio assets, template delivery carriers, and the separate audio-lab (separate, not included)
project are not part of this repository.

## 许可证 / License

**MITNC-1.1**（MIT + NO CLAUDE，见 `LICENSE`）：source-available，**不是 OSI 开源协议**；
不对 Anthropic/Claude 等 Excluded Parties 授予任何权利（见 LICENSE 第 2 节）。
第三方组件保持各自协议，见 `NOTICE` 与 `docs/DEPENDENCIES.md`。

Licensed under **MITNC-1.1** (MIT + NO CLAUDE, see `LICENSE`): source-available,
**not an OSI open-source license**; no rights are granted to Anthropic/Claude or
other Excluded Parties (LICENSE Section 2). Third-party components keep their
own licenses — see `NOTICE` and `docs/DEPENDENCIES.md`.
