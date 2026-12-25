# B3 D6-DEV 隔离实现计划（2026-12-19，准备稿）

依据：`B1_B3_CRITERIA_GPT_20261218.md` B3 节（GPT 定版两层准入）+
`MINIAUDIO_D6_DEV_DOSSIER_20261218.md`（A6 准入材料）。
本文件只是实现准备计划：**GPT 对 D6-DEV 的裁决未下之前，不写适配代码、
不 vendoring、不合并进默认构建、不进 Shipping**。计划本身不构成
`D6_DEV_ADMITTED`，更不推导任何设备/试听状态。

状态口径（不变）：`D6_DEVICE=NOT_ADMITTED`、`AUDIO_DEVICE_VERIFIED=否`、
`OWNER_LISTENING_APPROVED=否`；carrier 0/4、template 0/7、READY NONE、
真实 GPU NOT_VERIFIED 均不受本计划影响。

## 1. 隔离目录与构建隔离（裁决后才建）

| 项 | 计划 |
|---|---|
| 第三方源码 | `third_party/miniaudio/`（单头文件，裁决后才放入；放入时复核版本 0.11.26、commit 877ea4a7、SHA-256 6b376c7f…c3e0e 与 `docs/DEPENDENCIES.md` 登记一致，不一致即停并具名登记） |
| 适配层 | `src/framework/audio_miniaudio/`（`miniaudio_backend.h/.cpp` + 内部 TU `miniaudio_impl.c` 独占 `MINIAUDIO_IMPLEMENTATION`，其余 TU 只见适配层头文件，不 include miniaudio 头） |
| 公共头 | 不新增公共头；适配类只实现既有 `wf::framework::IAudioBackend`（`include/weftforge/framework/audio.h`），框架其余部分零改动 |
| 构建开关 | CMake `option(WF_AUDIO_MINIAUDIO_DEV "..." OFF)` 默认 OFF；OFF 时不编译适配层、不链接任何音频系统库，默认构建与现状逐字节同源 |
| Shipping | `WF_SHIPPING=ON` 时强制该开关 OFF（CMake 层 `FATAL_ERROR` 或强制覆盖并打印具名警告，二选一在实现批定版并加配置期测试）；Shipping 产物审计（shipping_audit）须能证明无 miniaudio 符号/字符串 |
| 原型关系 | 既有 `tools/audio_prototype/`（D2/D3 隔离原型）不迁移、不复用为正式适配层；正式适配从零按本计划写，原型仅作历史证据 |
| 平台范围 | 仅评估范围：Windows WASAPI/DSound/WinMM、Linux ALSA/PulseAudio；macOS/Android/iOS/Web 未评估，构建系统对未评估平台直接具名拒绝启用该开关，不静默降级 |

## 2. 适配层接口（映射既有契约，不扩契约）

适配类 `MiniaudioBackend : public IAudioBackend`，三方法语义与 Null 后端
同契约（[a6] 已验 Null 路径），差异只在设备侧：

- `name()`：返回具名后端标识（含实际选中的 miniaudio backend 名，
  如 `miniaudio/wasapi`；未 open 前返回 `miniaudio (unopened)`），
  不得冒充物理设备已验证。
- `open(AudioFormat)`：
  - 先 `format.validate()`，非法格式具名拒绝（不触设备）。
  - 重复 open（已 open 状态）具名拒绝，与 Null 契约一致。
  - 设备枚举/初始化失败 → 具名 `Status`（带 miniaudio result 码与
    backend 名），对象保持未 open、可重试；不抛异常、不 abort。
  - 采样率/声道与设备实际配置不一致时：要么具名拒绝，要么显式记录
    实际配置并经 `name()`/日志可复核——二选一在实现批定版，
    禁止静默重采样冒充请求格式（与 mixer 采样率不匹配具名拒绝的
    既有口径一致）。
- `submit(const float*, frames)`：未 open / 已 close 后具名拒绝
  （同 Null）；空指针+frames>0 具名拒绝；正常路径只把 PCM 写入
  适配层拥有的 SPSC 环形缓冲，不阻塞等待设备消费；环满时计数
  dropped frames 并具名返回（不静默丢弃、不阻塞主线程）。
- `close()`：幂等；停止设备、释放 miniaudio context/device 句柄、
  清空环形缓冲；close 后可重新 open（重复初始化路径须可测）。
  析构自动 close，RAII 保证句柄不泄漏。

所有权/生命周期（承卷宗登记）：clip 非拥有指针（调用方保活）、
mixer 拥有 bus/voice、适配层独占设备句柄与环形缓冲；适配层不持有
调用方 PCM 指针（submit 即拷贝入环）。

线程职责（承卷宗设计登记，实现批须验）：游戏主线程 `render`+`submit`
填环；miniaudio 数据回调线程只从环消费。回调内禁止：内存分配、
加锁等待、文件/日志 IO、调用 mixer。环为空时回调输出静音并累加
underrun 计数（计数可读、具名上报，不静默）。

错误路径清单（全部具名 `Status` 或计数，禁止静默）：
设备不可用、初始化失败、格式非法、重复 open、close 后 submit、
环满丢帧、underrun、采样率不匹配。设备拔插/失效/恢复属 D6-DEVICE
范围，本计划不实现、不宣称。

## 3. 离线测试清单（无物理设备可跑，裁决后随实现批落地）

新测试文件计划 `tests/test_b3_miniaudio_dev.cpp`，标签 `[b3]`，
仅在 `WF_AUDIO_MINIAUDIO_DEV=ON` 时加入构建；默认构建测试集不变。

1. 契约对齐：open→submit→close 正常序、重复 open 拒绝、close 后
   submit 拒绝、close 幂等、close 后重新 open——与 Null 后端同断言集。
2. 格式校验：非法采样率/声道在触设备前具名拒绝。
3. 无设备环境：VM/无 `/dev/snd` 环境 open 具名失败（承 D3 证据形态），
   失败后对象可重试、析构干净；此例在有设备机器上须以具名跳过
   方式登记，不伪造 PASS。
4. 环形缓冲：submit 超环容量时 dropped 计数精确、返回具名状态、
   不阻塞（超时守卫断言）。
5. underrun 计数：消费快于生产时计数单调递增且可读（离线以
   适配层测试钩子驱动消费，不依赖真实回调时序；钩子仅测试构建可见）。
6. PCM 完整性：已知波形 submit 后经环读回逐样本一致（离线钩子），
   证明适配层不改样本；不宣称设备输出。
7. 生命周期压力：open/close 循环 N 次（N 定版于实现批）无句柄泄漏
   （计数钩子或 ASan 构建复验，二选一登记）。
8. 构建隔离：默认 OFF 构建产物无 miniaudio 符号；`WF_SHIPPING=ON`
   +开关 ON 的配置期行为符合 §1 定版；shipping_audit 复验。
9. 回归：既有 [a6] Null 接线例 + batch3/6/7 audio 例全 PASS；
   全量 CTest 在内存门允许时跑并留原始日志（本计划批 NOT RUN）。

每例留可复现记录：命令、环境（OS/有无音频设备）、原始日志、
提交 SHA。软件/mock/Null/虚拟后端结果只证明离线契约，
不证明物理设备输出（B3 定版）。

## 4. 准入前置与推进门（顺序不可跳）

1. **GPT 裁决**：D6-DEV 准入材料（卷宗）送 GPT 窗口裁决；
   未获 `D6_DEV_ADMITTED` 前，本计划停在纸面——不建目录、
   不放第三方源码、不写适配代码、不加 CMake 开关。
2. 裁决通过后：隔离分支实现 §1–§3，默认 OFF、不进 Shipping；
   合并 main 的前提是开关默认 OFF 且默认构建/测试集零变化有证据。
3. 实现批证据（离线测试原始日志+构建隔离审计）再送 GPT 复核；
   复核通过只登记 `D6_IMPLEMENTED`（隔离/离线范围），
   不自动 `D6_VERIFIED`。
4. **D6-DEVICE 仍 NOT_ADMITTED**：真实设备枚举/选择/PCM 输出/
   拔插恢复/试听，须另行按 B3 D6-DEVICE 八条件申请与验证；
   试听裁决归所有者本人，exit0 不替代。
5. 任一阶段失败：具名登记、停在该门，不以部分成功推导下一层状态
   （`D6_DEV_ADMITTED` / `D6_DEVICE_ADMITTED` / `D6_IMPLEMENTED` /
   `D6_VERIFIED` / `AUDIO_DEVICE_VERIFIED` /
   `OWNER_LISTENING_APPROVED` 六状态分离、互不推导）。

## 5. 本批范围声明

本批仅新增本计划文件：零代码、零构建、零删除。内存门期间
（repeat 分段在跑）不跑重构建；全量 CTest 本批 NOT RUN。
