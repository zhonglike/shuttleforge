# miniaudio D6-DEV 准入材料（A6，2026-12-18）

依据 B3 定版 `B1_B3_CRITERIA_GPT_20261218.md`。本材料只申请
D6-DEV（隔离实现+离线测试）；D6-DEVICE/物理输出/试听均未建立。

| D6-DEV 条件 | 证据 | 状态 |
|---|---|---|
| 来源/版本/许可 | miniaudio 0.11.26，commit 877ea4a7，SHA-256 6b376c7f…c3e0e，MIT-0/public domain，`docs/DEPENDENCIES.md` 已登记；未 vendoring、未进 Shipping | 登记完成 |
| 后端/平台范围 | 评估范围 WASAPI/DSound/WinMM（Windows）、ALSA/PulseAudio（Linux）；macOS/Android/iOS/Web 未评估不宣称 | 范围明确 |
| 初始化/关闭/释放契约 | `IAudioBackend` open/submit/close（`framework/audio.h`）；Null 实现 open 后 submit、close 后具名拒绝（[a6] 测试）；miniaudio 适配层未写，D6-DEV 后隔离分支实现 | 契约在，适配待做 |
| 资源所有权/生命周期 | clip 非拥有指针（调用方保活）、mixer 拥有 bus/voice、backend 拥有设备句柄（适配层义务） | 登记完成 |
| 线程职责 | 游戏主线程 render 填缓冲；设备回调线程只消费（适配层义务：回调内不分配/不加锁等待）；Null 路径单线程 | 设计登记，适配待验 |
| 错误路径 | 设备不可用/初始化失败具名 Status（D3 VM 无硬件具名失败、D5 会话0枚举0具名 -1/-200）；缓冲区 underrun 计数不静默（AudioStreamSource，[a6] 复验）；采样率不匹配具名拒绝 | 离线证据在 |
| 离线测试 | batch3/6/7 audio 例 + [a6] 四载体 Null 接线/underrun（语法检查 OK，全量 CTest 本批 NOT RUN，内存门） | 部分，待全量复验 |
| 不宣称物理能力 | 物理硬件 NOT VERIFIED、可听输出未验、试听归所有者 | 遵守 |

历史证据：D1/D2 接受、D3 PARTIAL（无 /dev/snd）、D4 Null PASS/CLOSED、
D5 windows-test-host WASAPI RDP 虚拟端点 PARTIAL（`M7_AUDIO_D5_D6.md`）。
状态分离：D6_DEV 材料齐备待 GPT 裁决；D6_DEVICE NOT_ADMITTED；
AUDIO_DEVICE_VERIFIED 否；OWNER_LISTENING_APPROVED 否。
