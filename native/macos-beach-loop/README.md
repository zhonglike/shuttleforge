# BeachLoop — 原生 macOS Metal 观海循环

**原生 Metal 应用**：Swift + AppKit + MetalKit，场景着色器是
**MSL（Metal Shading Language）**，启动时由 Metal 框架编译。
不是网页、不是浏览器、没有任何 web 层依赖；无网络请求、无凭据。

16 秒无缝循环观海：海浪按随机取值范围上冲沙滩、沙子被打湿再慢慢干、
体积云抬高、太阳在云层下方逆光照向镜头、沙粒逐粒着色、实心礁石。
全屏按屏幕原生分辨率渲染（2880×1800 Retina 面板即 2880×1800）。

## 三步打开

1. 双击 **`build.command`**（第一次会打开终端自动编译打包，约几十秒）。
2. 编译成功后自动打开 **BeachLoop.app** 并进入全屏；之后直接双击
   BeachLoop.app 即可，不用再编译。
3. 按 **Esc** 退出。

需要 Xcode 或 Command Line Tools（提供 swiftc）。脚本找不到 swiftc
时会停下并给出安装命令，错误信息保留在终端窗口里可截图发回。

## 按键

| 键 | 作用 |
|---|---|
| Esc | 退出应用 |
| 空格 | 暂停 / 继续 |
| R | 录制完整一圈 16 秒视频（离线逐帧 2880×1800、30fps、H.264 MP4） |
| Q | 画质档切换：顶级（云步进 64 / 光步进 10）↔ 均衡（32 / 6） |
| H | 隐藏 / 显示左上角状态小字（纯净画面） |
| F | 全屏切换 |

录制文件存到 `~/Desktop/muse/shuttleforge/BeachLoop-2880x1800-16s-时间戳.mp4`，
录完自动在 Finder 里定位。录制是离线逐帧渲染，不受实时帧率影响，
480 帧逐帧渲完为止，进度显示在左上角。

实时播放默认顶级画质。若帧率不足，应用会自动降低内部渲染分辨率
（窗口仍全屏），左上角小字**明示实际渲染分辨率与 FPS**，不静默降质。

## 目录

```
macos-beach-loop/
├── build.command        双击构建脚本
├── Info.plist           应用包信息
├── README.md
└── Sources/
    ├── main.swift       Swift + AppKit + MetalKit 应用（含录制）
    └── Shader.metal     MSL 场景着色器（Metal 框架运行时编译）
```

构建产物 `BeachLoop.app/` 在同目录生成，不入仓库。

## 说明

- 场景参数移植自 Shuttleforge 观海视频 v2 定版（浪随机上冲幅值表、
  沙湿干时间常数、云层高度、太阳角度等一致）。
- 流体是 swash 参数模型，不是 Navier-Stokes 全流体模拟。
- 宣传口径：引擎渲染画面，不是实机游戏录像。
- HTML / 浏览器版页面保留在 `docs/reports/beach-video-20261225/`
  作为备选，本原生应用不依赖它。
