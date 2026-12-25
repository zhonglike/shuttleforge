# A4 / B1 / B3 GPT 裁决登记（2026-12-18）

来源：GPT 窗口 (34) `[internal review link removed]`
对 A4 四载体 Win32 可见窗口送审（rush `a81393b`，报告
`docs/reports/A4_WIN32_CARRIERS_20261218/REPORT.md`）+ B1/B3 闭合条件请示的裁决。
本文件为裁决登记，不代表模板或音频功能已完成；实施证据须另行送审。

## A4 裁决：PASS（限定范围），整体交付门禁不变

- 四载体 Win32 可见窗口验证 4/4 PASS：racing exit0 steps240 speed27.579；
  platformer_2d exit0 won steps251 x37.010；full_3d exit0 won steps291
  collected3/3；arpg exit0 won steps170 kills3。真实 Win32 窗口 1280×720、
  SessionId=2、外部+自截双路截图。
- 登记状态（GPT 定版写法）：
  - `WIN32_VISIBLE_WINDOW_VALIDATION=PASS_4_OF_4`
  - `WIN32_RENDER_BACKEND=GDI_SOFTWARE`
  - `CARRIER_DELIVERY=0_OF_4`
  - `RHI_VERIFICATION=NOT_ESTABLISHED`
  - `FORMAL_ASSET_AUDIO_DELIVERY=NOT_ESTABLISHED`
- 边界：GDI 软件渲染非 Vulkan RHI 验证；exit0/胜利状态非完整游戏功能验收；
  清单10 Win32 子项证据不等于四载体全部平台交付条件；不证明正式资产、
  音频设备输出或真实 GPU；carrier 0/4、template 0/7、READY NONE 不变；
  不闭合 09/10，真实 GPU NOT_VERIFIED 不变。

## B1 模板总体 VERIFIED 闭合条件（GPT 定版）

适用：七模板逐个独立裁决——Modern / Anime / Sci-Fi / Military / Horror /
Retro Pixel / Cinematic Minimal。单元级 17/17 结果保留，但不能推导总体 VERIFIED。

每模板必须同时满足八条件：

1. **身份完整**：名称、版本、目录、依赖、入口明确，不能只验收零散文件。
2. **内容完整**：声明的 UI、场景、配置、资源引用、默认行为均存在；
   缺失项明确登记，不静默跳过。
3. **实例化验证**：从模板创建实际项目，生成结果不是仅能被测试脚本读取。
4. **运行验证**：生成项目可构建、启动、进入目标场景、完成基本流程。
5. **一致性验证**：默认配置、资源引用、编辑器显示、运行结果一致。
6. **回归验证**：原有 17 项单元测试全 PASS，并增加整体实例化+运行测试；
   单元测试不得替代集成测试。
7. **证据可复核**：报告、原始日志、模板版本、提交 SHA256、测试环境、
   失败记录完整。
8. **独立判定**：七模板逐个裁决；全部满足才允许汇总 `TEMPLATE_VERIFIED=7/7`；
   部分成功报精确分子/分母，不跨模板替代。

VERIFIED ≠ DELIVERED：VERIFIED=模板经完整验证；DELIVERED 还需正式交付包与
对应交付门禁。七模板全 VERIFIED 不自动 DELIVERED=7/7；单元 PASS 不推总体
VERIFIED。

## B3 miniaudio D6 准入条件（GPT 定版，两层）

防混淆：接入项目 / 能枚举设备 / 能播放声音是三个阶段，不是一个 PASS。

### D6-DEV（隔离实现与离线测试准入）

- miniaudio 来源、版本固定，许可证审查完成并登记。
- 后端选择与平台支持范围明确。
- 初始化、关闭、资源释放接口有明确契约；资源所有权/生命周期规则登记。
- 音频线程与游戏主线程职责分离。
- 设备不可用、初始化失败、缓冲区失败有错误路径。
- 离线测试与可复现测试记录齐备。
- 不宣称未支持的物理设备能力。

D6-DEV 只授权隔离实现与离线验证。

### D6-DEVICE（真实音频设备集成验证准入）

- 真实物理设备成功枚举，设备身份可复核。
- 默认设备及显式设备选择经验证。
- 实际 PCM 音频输出成功。
- 采样率、声道数、格式、缓冲区配置有记录。
- 播放、停止、重复初始化、关闭均通过测试。
- 设备拔插、失效、恢复及错误处理经验证。
- 真实设备测试日志完整、测试可复现。
- 软件/mock/Null/虚拟后端不能证明物理设备输出。

### D6 退出验收与状态分离

分别报告：依赖与许可证合规、后端初始化、设备枚举与选择、实际音频输出、
生命周期与资源清理、错误处理与设备恢复、回归与稳定性、所有者试听裁决。
初始化成功或枚举成功不能单独成立 D6 PASS。**试听裁决归所有者本人**，
exit0 不能替代听感验收。

状态分离、互不推导：`D6_DEV_ADMITTED` / `D6_DEVICE_ADMITTED` /
`D6_IMPLEMENTED` / `D6_VERIFIED` / `AUDIO_DEVICE_VERIFIED` /
`OWNER_LISTENING_APPROVED`。

## 治理边界

本定版只定义验收要求，不宣称任何模板 VERIFIED/DELIVERED、不宣称 D6 已实现
或通过、不闭合 M7 平台/GPU 门、不闭合音频设备或试听要求、不授权系统级变更
或花钱。A4 后状态：Win32 可见窗口 4/4 PASS；载体交付 0/4；模板总体
VERIFIED 0/7、DELIVERED 0/7；正式资产 0/4；音频设备未通过真实设备证据；
真实 GPU NOT_VERIFIED；READY NONE。
