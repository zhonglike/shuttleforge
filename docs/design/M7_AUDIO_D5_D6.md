# miniaudio D5 真设备验证 + D6 准入包（B10-06）

- 依据：WF-M7-BATCH9-DECISION-001 B10-06；D1–D4 见
  `M7_AUDIO_BACKEND_D1_D2.md` / `M7_AUDIO_D3_STB_VORBIS.md`。
- 状态：**评估中，未采用**。不进主线、不替换 Null
  后端、不进 Shipping 默认路径。

## D5（本批执行，事件触发条件已满足）

windows-test-host 交互会话恢复（session 2 Active）触发 D5：

- 探针：`tools/audio_prototype/miniaudio_d3.c` 增
  wasapi/dsound/winmm 分支 + 设备名打印；mingw-w64
  交叉编译，钉版头文件 SHA-256 先行校验；隔离运行，
  引擎构建不引用。运行后 windows-test-host 探针文件与计划
  任务已清理。
- SSH 会话（session 0）：wasapi/winmm 枚举 0 设备，
  默认设备具名失败（-1/-200），无崩溃——会话隔离
  形态如实登记。
- 交互会话（schtasks /it）：WASAPI 枚举到默认播放
  端点「远程音频」（RDP 虚拟端点），
  device_init/start/stop 全成功，500 ms 回调
  23520 帧。
- 证据：`docs/evidence/m7_batch10/miniaudio_d5.txt`。

### D5 口径（不外推）

- VERIFIED 范围：WASAPI 设备路径在 RDP 虚拟端点上
  枚举/初始化/启动/回调/停止。
- NOT VERIFIED：物理音频硬件、可听输出（无人耳
  试听）、macOS/Android/iOS/Web 后端、长时稳定性、
  设备热插拔/默认设备切换。

## D6 准入包（草案，待裁决；本批不申请采用）

采用前须齐备，逐项状态：

| 项 | 状态 |
|---|---|
| D1 登记（版本/哈希/许可证 MIT-0） | 完成 |
| D2 隔离原型 | 完成 |
| D3 后端验证（VM 无硬件具名失败） | PARTIAL（环境） |
| D4 Null 软件混音契约 | PASS/CLOSED（batch6） |
| D5 真设备（WASAPI 虚拟端点） | 本批完成（范围如上） |
| 物理硬件 + 试听 | NOT VERIFIED（事件触发：所有者硬件） |
| vendoring + DEPENDENCIES.md 转正 | 未做（裁决后） |
| 适配层集成（AudioBackend 接口实现） | 未做（裁决后，隔离分支先行） |
| Shipping 准入 | 未申请 |

建议：D6 采用裁决待物理硬件证据或 GPT 明确接受
虚拟端点口径后再提；在此之前维持评估状态。
