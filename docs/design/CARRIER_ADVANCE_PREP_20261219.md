# Carrier 推进准备（2026-12-19，自审批；GPT 恢复后送审）

口径不变：CARRIER_DELIVERED=0/4，READY=NONE，REAL_GPU=NOT_VERIFIED，
清单 09/10 不可豁免/模拟/文档替代（B95）。本文只做准备与排序，
不宣称任何载体推进到 DELIVERED。

## 四载体现状（引用既有证据，不重刷）

| 载体 | 切片 | Win32 可见窗口 | 持久化 | 程序化资产(A5) | 音频 |
|---|---|---|---|---|---|
| racing | DELIVERED(B151) | PASS 限定(A4) | WFRC v1 | 4 件台账 | Null 接口 |
| platformer_2d | DELIVERED(B153) | PASS 限定(A4) | WFP2 v1 | 4 件台账 | Null 接口 |
| full_3d | DELIVERED(B154) | PASS 限定(A4) | WF3D v1 | 4 件台账 | Null 接口 |
| arpg | DELIVERED(B155) | PASS 限定(A4) | WFAR v1 | 4 件台账 | Null 接口 |

清单 01–08 有证据；09 真实 GPU、10 正式资产/音频+Win32 中
Win32 子项已 PASS 限定，正式资产 0/4、音频设备 0 仍 OPEN。

## 可立即推进（轻量、内存门内）

1. **载体项目引擎三件套**：复用 B1 cond4 模式
   （`tools/b1_cond4_runner.cpp`），为四载体各生成
   project.wfproj + assets.manifest.json + 入口场景
   （载体锚点对象+CameraRig），open_project 启动/进场景/
   save-reopen 逐载体验证。预计单 TU 编译、秒级运行。
2. **A5 程序化资产运行时导入**：16 件资产（PPM/OBJ/WAV/token）
   经 AssetManifest.register_file 登记进载体项目并
   verify_asset 校验，把"台账存在"推进到"引擎可导入"；
   仍标注程序化、非正式美术。
3. **A6 Null 音频载体接线复验**：[a6] 已登记，待低争抢窗口
   与全量 CTest 一并跑；D6-DEV 隔离实现等 GPT 裁决（B3 计划已备）。
4. **模板→载体映射登记**：七模板当前 class=full_3d 统一；
   逐模板目标载体/场景映射表待 GPT 定版，不自封。

## 阻塞（不自审批）

- 09 真实 GPU：魔搭 AMD 探针（C1），额度协调走主聊。
- 10 正式资产/音频品质：所有者判定/试听（C4）。
- B1 条件 8 独立判定、B3 D6-DEV 准入：GPT 恢复后送审。
- repeat_stability 全量重跑：低争抢窗口（A9 PARTIAL 不变）。
