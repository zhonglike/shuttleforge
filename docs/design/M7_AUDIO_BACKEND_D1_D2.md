# M7 音频后端依赖评估 D1 登记 + D2 原型记录

- 日期：2026-12-12（M7 第四批次）
- 裁决依据：WF-M7-BATCH3-REVIEW-001 —— miniaudio 批准
  进入依赖评估 **D1–D6**；**不批准直接合入主线、
  不批准替换 Null 后端**；版本精确固定 + SHA-256 +
  许可证登记。stb_vorbis 独立登记原型评估。
- 本批完成：D1 登记（本文）+ D2 最小隔离原型
  （`tools/audio_prototype/`，不进引擎构建、不进
  Shipping 默认路径，NullAudioBackend 保留为默认）。

## D1. miniaudio 登记

| 字段 | 值 |
|---|---|
| 上游 | https://github.com/mackron/miniaudio |
| 版本（精确固定） | **0.11.26**（官方 release，2026-10-31） |
| Tag commit | `877ea4a7c2601c7b0f2a44e83dfac42e6470fea6` |
| 文件 | `miniaudio.h`（单头文件，4,161,918 B） |
| SHA-256（实测） | `6b376c7fbb1352ba1e0e432ab66069b335ea9405e45cb6c30b97ef0f3c9c3e0e` |
| 许可证 | MIT-0 / public domain 双选（文件头声明 "Choice of public domain or MIT-0"） |
| 平台 | Windows / Linux / macOS / Android / iOS / Web |
| 下载方式 | 终端 CLI curl 自 raw.githubusercontent.com 钉版 commit，哈希实测如上 |
| 状态 | **评估中（D1–D6），未采用、未 vendoring 进仓库、未链接** |

## D1'. stb_vorbis 独立登记

| 字段 | 值 |
|---|---|
| 上游 | https://github.com/nothings/stb（`stb_vorbis.c`） |
| 版本 | **v1.25**（文件头声明） |
| 钉版 commit | `21866938dc8288aec83f31bb02e655a0d3847cd7`（master，2026-12-11） |
| 文件 | `stb_vorbis.c`（199,371 B） |
| SHA-256（实测） | `97a8febc738e6a29fafc8d8bc557c7f17ad3db7ba6544485f59395cc6008b764` |
| 许可证 | Public domain / MIT 双选（stb 标准条款，文件尾） |
| 已知限制 | floor 0 不支持（2004 年前旧文件）；流不可拼接；样本位置 32 位 |
| 状态 | **独立登记，原型评估待 D3 后排期；未采用** |

## D2. 最小隔离原型（已执行）

- 位置：`tools/audio_prototype/miniaudio_prototype.c` +
  `build_prototype.sh`（下载钉版头文件 → SHA-256 校验
  → 隔离目录编译运行；引擎构建不引用）。
- 内容：null backend 设备（无硬件）播放回调计数 +
  内存 WAV（440 Hz 合成）`ma_decoder` 解码 f32。
- 实测输出（2026-12-12，VM Linux x86_64）：

```
miniaudio.h: OK
miniaudio version: 0.11.26
null-backend frames rendered: 6720
decoder: channels=1 sampleRate=48000 frames_read=4800 peak=0.488
PROTOTYPE_OK
```

- 边界：null backend 只证明设备/配置/回调/解码路径；
  **真实设备播放 NOT VERIFIED**（无声卡环境）；
  Windows/macOS 后端 NOT VERIFIED。

## 后续（D3–D6，待裁决排期）

- D3：适配层设计（`MiniaudioBackend : IAudioBackend`，
  解码器裁剪、线程模型、欠载记账对接 ui/audio 账本）。
- D4：隔离分支集成 + 契约测试（Null 后端行为一致性）。
- D5：真实设备验证（windows-test-host/所有者硬件，事件触发）。
- D6：采用裁决后才 vendoring + DEPENDENCIES.md 转正 +
  Shipping 默认路径决策（独立裁决）。
