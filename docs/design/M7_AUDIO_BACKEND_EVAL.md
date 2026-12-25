# M7 音频后端选型依赖登记（WF-M7-005 / Q14）

- 日期：2026-12-12（M7 第三批次）
- 口径：Q14 裁决（WF-M7-BATCH1-REVIEW-001）——播放/混音/总线/
  空间化基础/流式音乐纳入最小集；**后端选型走依赖登记单独
  送审**。本文是登记送审材料，**未引入任何依赖**；接口先行
  （`include/weftforge/framework/audio.h`，IAudioBackend 边界 +
  软件混音核心 + NullAudioBackend 头less 验证）。真实设备播放
  NOT VERIFIED，待后端登记裁决后实施并在硬件上验证。
- 登记纪律（ADR-0004）：官方发行包、source/version/SHA-256/
  license/platform 齐全后才采用，适配层隔离。下表 SHA-256
  一律标「采用时钉版下载后实测」，不预填未验证哈希。

## 候选对比

| 候选 | Source | Version（采用时钉版） | SHA-256 | License | Platforms | 评估 |
|---|---|---|---|---|---|---|
| miniaudio | github.com/mackron/miniaudio | 0.11.x 线 | 采用时实测 | MIT-0（public domain 双选） | Win/Linux/macOS/Android/iOS/Web | 单头文件、零依赖、自带解码（wav/flac/mp3）与节点图混音；与引擎「依赖极少」路线最合。**推荐首选** |
| SoLoud | github.com/jarikomppa/soloud | 20200207 线（上游低频维护） | 采用时实测 | zlib/libpng | Win/Linux/macOS/Android | 游戏向 API 成熟；维护活跃度低、流式与空间化需自补。备选 |
| SDL3 audio 子系统 | github.com/libsdl-org/SDL | 3.x 线 | 采用时实测 | zlib | 全平台 | 只取 audio 子系统仍引入大依赖面；引擎已有自研平台层，收益低。不推荐 |
| OpenAL Soft | github.com/kcat/openal-soft | 1.24.x 线 | 采用时实测 | LGPL-2.1-or-later | Win/Linux/macOS/Android | 空间化强；LGPL 动态链接义务 + 部署复杂度。不推荐为默认 |
| FMOD / Wwise | 厂商闭源 SDK | — | — | 商业许可（收入门槛条款） | 全平台 | 闭源 + 商业条款与零预算/开源分发路线冲突。**排除** |
| 自研 WASAPI/ALSA/CoreAudio 直连 | OS API | — | — | OS 条款 | 逐平台 | 零依赖但三平台设备层工作量大、流式解码仍需自研。仅作长期选项登记 |

## 推荐与送审请求

推荐 **miniaudio**（MIT-0、单头文件、适配层 `MiniaudioBackend :
IAudioBackend`，解码器按需裁剪）。请裁决：(1) 是否批准
miniaudio 进入采用流程（钉版官方 release、下载实测 SHA-256、
写入 DEPENDENCIES.md 后实施）；(2) 流式音乐解码格式范围
（ogg vorbis 需 stb_vorbis，public domain，是否一并登记）。

裁决前不下载、不 vendoring、不链接任何候选。
