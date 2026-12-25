# WF-M7-001 共享接口契约冻结（M7 第一批次实施）

裁决依据：WF-M6-BATCH9-REVIEW-001（M7 CONDITIONAL PASS 受控实施；
WF-M7-001..017 逐门验收）。状态：IMPLEMENTED + 单元测试（见
tests/test_framework_contract.cpp）；VERIFIED 待 GPT 批次裁决，
本批不自证 PASS。

## 冻结面

五条共享接口 + 模板元数据，版本化契约，协商规则：
同 major 且 provider minor ≥ required minor 才兼容；
major 0 为冻结前草稿空间，永不兼容（具名拒绝，不静默降级）。

| 接口 | manifest 名 | 冻结版本 | 覆盖面 |
|---|---|---|---|
| Assets | `assets` | 1.0 | 资产注册/cook/依赖闭包（asset_foundation） |
| Input | `input` | 1.0 | 输入快照+事件队列+注入（platform/window） |
| Save | `save` | 1.0 | 正式持久化路径（WFPH/世界存档，M5 语义） |
| ObservatoryAccounting | `observatory_accounting` | 1.0 | 观测台账目类别+预算（Q1–Q10 观测台口径继承） |
| TemplateMetadata | `template_metadata` | 1.0 | 模板 manifest schema 本身 |

实现：`include/weftforge/framework/contract.h` +
`src/framework/contract.cpp`（新库 weftforge_framework，仅依赖
core；编辑器/游戏均可链接，无 Win32 可见窗口依赖）。

## 模板元数据

17 类模板类名冻结为 manifest 拼写（gal_vn / fps_tps / arpg /
rts_td / racing / survival_horror / stealth_puzzle /
mmorpg_open_world_rpg / simulation_city_builder / sandbox_voxel /
card_turn_based_tactical / sports_flight_drone / platformer_2d /
top_down_2d / two_point_five_d / full_3d / hybrid_2d_3d）；
改名 = TemplateMetadata major 变更，须裁决。

manifest 字段：name / class / depth_tier / entry_scene /
save_schema_version / requires（逐接口 `接口>=major.minor`，
可重复但每接口至多一条）。未知键、重复键、重复接口要求、
未知类/层级/接口、缺字段、无任何 requires 均为具名 ParseError
拒绝；与引擎冻结版本不兼容为具名 DependencyMissing 拒绝
（消息含要求版本与引擎提供版本）。序列化→再解析往返等价。

## 未裁决口径的可扩展性（Q1–Q14 NOT ADJUDICATED）

- depth_tier（deep/standard/basic）语义依赖 Q1，未裁决前仅为
  可扩展枚举；任何层级不豁免五闭环强制门。
- prefab 组织（Q11）未进 manifest schema；裁决后以 minor
  增补字段，不构成破坏性变更。
- 其余 Q 项（见 docs/design/M7_Q11_Q14_DECISIONS.md 及准入包）
  均未被写成不可逆默认。

## 边界

- 本契约冻结不等于 17 类模板已实现；模板真实工作流逐任务
  推进（WF-M7-00x），每类五闭环留证。
- Plugin Registry / Workshop / Manifest / IPC-MCP-Skill-direct
  真实状态呈现归后续任务；本批无假按钮、无空壳入口。
- 依赖 Win32 可见窗口的 M7 部分标 NOT VERIFIED（阶段⑥
  PARTIAL/OPEN，事件触发补证）。
