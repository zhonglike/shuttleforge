# miniaudio D3 + stb_vorbis 独立验证记录（M7 第五批次）

- 日期：2026-12-12
- 裁决依据：WF-M7-BATCH4-REVIEW-001（miniaudio D3
  准入、stb_vorbis 独立验证排期；均不合入主线、
  不进 Shipping、Null 后端保留）
- 证据：`docs/evidence/m7_batch5/miniaudio_d3.txt`、
  `docs/evidence/m7_batch5/stb_vorbis.txt`
- 原型：`tools/audio_prototype/miniaudio_d3.c` +
  `build_d3.sh`；`stb_vorbis_probe.c` +
  `build_stb_vorbis.sh`（钉版下载 + SHA-256 校验，
  引擎构建不引用）

## miniaudio D3（0.11.26，commit 877ea4a7）

VM 环境：ALSA/PulseAudio 库存在，**无 /dev/snd**，
真实设备播放 **NOT VERIFIED**。每后端独立进程
（崩溃隔离）：

| 后端 | context | 枚举 | 默认设备 |
|---|---|---|---|
| ALSA | OK | playback=1 capture=1 | init 失败 -401（无声卡，具名失败不崩） |
| PulseAudio | -203 具名失败 | — | — |
| JACK | -203 具名失败（无 server） | — | — |
| Null | OK | 1/1 | start/stop OK，5760 帧 |

- 格式矩阵（null）：f32/s16/s24 × 1/2/6 声道 ×
  44.1/48/96 kHz = 27/27 start-stop OK。
- 资源释放：50 次 device init/start/uninit 循环 OK。
- 原型缺陷记录：首版回调按固定 2 声道 f32 memset，
  格式矩阵下堆损坏崩溃；已改按设备实际
  format/channels 计算 bytes/frame 后全过。属原型
  代码缺陷，非 miniaudio 缺陷，如实登记。
- D3 剩余：真实设备初始化/播放/停止/设备丢失恢复
  须有声卡环境（windows-test-host 或真机），本批未验证；
  D4 混音、D5 稳定性、D6 准入未启动。

## stb_vorbis 独立验证（v1.25，commit 21866938）

合成 ogg（ffmpeg 正弦，无版权素材）：
- mono 22050 Hz：解码 22050 帧精确；stereo 48000 Hz：
  48000 帧精确。声道/采样率识别正确。
- seek 到中点后继续解码 OK（两文件）。
- 截断 25%：rc=20 具名拒绝不崩；损坏头：rc=30 拒绝。
- 线程边界：4 个独立 handle 并行解码结果一致；
  同 handle 并发为上游文档禁止，未行使，适配层须
  保证单 handle 单线程。
- 释放循环 50 次 OK。
- 状态：独立验证通过（原型层）；进 Shipping 仍须
  D6 式准入复审，本批不申请。
