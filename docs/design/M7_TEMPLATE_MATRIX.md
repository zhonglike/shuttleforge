# M7 17 类模板矩阵（B8-03 逐类登记）

- 依据：WF-M7-BATCH7-REVIEW-001 B8-03；深度 Q1 裁决
  （deep = GAL / FPS-TPS / RTS-TD / ARPG / 2D Platformer /
  Full 3D，其余 standard，basic 须显式声明）。
- 状态词：IMPLEMENTED / TESTED / VERIFIED /
  NOT VERIFIED / BLOCKED / DEFERRED。五环 =
  可玩/可改/存档/构建/证据。
- 诚实口径：仅 Racing / MMORPG-OpenWorld RPG /
  2D Platformer 有真实运行时模块载体；其余 14 类只有
  注册/清单/编辑事务层证据（batch8 逐类编辑覆盖），
  可玩闭环 NOT VERIFIED，不得宣称模板验收完成。
- 构建证据（全类共享）：Shipping 打包+audit
  （batch7 L4，限骨架）；逐类 Shipping 包未逐类构建，
  登记 NOT VERIFIED。
- 证据环（全类共享）：HQ lavapipe 截图 batch8
  （功能证据，非真 GPU）；真实硬件 L0–L2 基线
  NOT VERIFIED（隔离登记，见 batch8 报告）。

| # | 类 | 深度 | 可玩 | 可改 | 存档 | 构建 | 证据 | 模块 | 测试编号 | 未验证项 |
|---|---|---|---|---|---|---|---|---|---|---|
| 0 | gal_vn | deep | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时 VN 载体、逐类五环 |
| 1 | fps_tps | deep | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体、逐类五环 |
| 2 | arpg | deep | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra（RPG 模块相邻未绑定） | b8 loop2 | ARPG 载体绑定、逐类五环 |
| 3 | rts_td | deep | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体、逐类五环 |
| 4 | racing | standard | VERIFIED（Q6，batch6） | VERIFIED（调校 UI） | TESTED（setup 往返） | TESTED（骨架 L4） | PARTIAL（HQ 共享） | racing/tuning_ui | b8 loop1/loop2, batch6/7 | Win32、逐类 Shipping、真硬件基线 |
| 5 | survival_horror | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体 |
| 6 | stealth_puzzle | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体 |
| 7 | mmorpg_open_world_rpg | standard | TESTED（单机闭环+回环契约，batch6 PASS；真实联网 NOT VERIFIED） | TESTED（奖励编辑行为变化） | TESTED（往返+损坏拒绝） | TESTED（骨架 L4） | PARTIAL（HQ 共享） | rpg | b8 loop1/loop2, batch6/7 | 真实联网、逐类 Shipping、真硬件基线 |
| 8 | simulation_city_builder | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体（城市为未来游戏项目边界） |
| 9 | sandbox_voxel | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体 |
| 10 | card_turn_based_tactical | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体 |
| 11 | sports_flight_drone | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体 |
| 12 | platformer_2d | deep | TESTED（batch8 可玩路径 Won/Lost/重开） | TESTED（重力编辑行为变化+编辑事务） | NOT VERIFIED（2D 存档未绑定） | TESTED（骨架 L4） | PARTIAL（HQ 共享） | physics2d | b8 loop1/loop2 | 2D 存档、逐类 Shipping、真硬件基线 |
| 13 | top_down_2d | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体 |
| 14 | two_point_five_d | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体 |
| 15 | full_3d | deep | NOT VERIFIED（引擎 3D 底座 VERIFIED，模板载体未绑定） | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra + 引擎底座 | b8 loop2 | 模板载体绑定、逐类五环 |
| 16 | hybrid_2d3d | standard | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | NOT VERIFIED（逐类） | PARTIAL 共享 | contract/template_infra | b8 loop2 | 运行时载体 |

## 结论登记

- 逐类五环全 VERIFIED：0/17。载体类 3/17 部分环
  TESTED/VERIFIED；14/17 仅编辑事务层 TESTED。
- M7 关闭门缺口即本矩阵 NOT VERIFIED 项；推进方式
  请 GPT 裁决（逐类载体排期或关闭门口径调整），
  本批不自行降低口径。

## 更新登记（batch10–12，裁决口径）

- platformer_2d：RUNTIME_CARRIER_VERIFIED /
  FIVE_LOOP_EVIDENCE_PASS（WF-M7-BATCH10-DECISION-001；
  Shipping/真硬件 NOT VERIFIED）。上表 batch8 行保留
  为历史登记。
- arpg：RUNTIME_CARRIER_VERIFIED /
  FIVE_LOOP_EVIDENCE_PASS（WF-M7-BATCH11-DECISION-001；
  逐类 Shipping/渲染/音频/联网/真硬件 NOT VERIFIED）。
- full_3d：RUNTIME_CARRIER_VERIFIED /
  FIVE_LOOP_EVIDENCE_PASS（WF-M7-BATCH12-DECISION-001；
  逐类 Shipping/渲染/音频/联网/真硬件 NOT VERIFIED）。
- gal_vn：逻辑能力 VERIFIED（WF-M7-BATCH13-REVIEW-001，
  限五闭环逻辑范围；整体模板不升格，四态 0/7 不变；
  节点渲染/交互呈现 batch14 B14-05 软件口径补证中）。
- fps_tps：逻辑能力 VERIFIED（WF-M7-BATCH14-REVIEW-001，
  限五闭环逻辑范围；整体模板不升格，四态 0/7 不变；
  逐类 Shipping/渲染/音频/联网/真硬件 NOT VERIFIED）。
- gal_vn 呈现：局部 VERIFIED（batch14 软件口径）。
- rts_td：共享逻辑 VERIFIED（WF-M7-BATCH15-REVIEW-001，
  限 RTS/TD 共享基础设施五闭环逻辑；整体模板不升格，
  四态 0/7 不变；寻路摊销 OPEN，B16-01 优先）。
- 载体 VERIFIED 类：racing / platformer_2d / arpg /
  full_3d（4/17，限五闭环范围）；其余类状态同上表，
  TEMPLATE DELIVERY GATE OPEN。
- batch16 裁决（WF-M7-BATCH16-REVIEW-001）：寻路核心
  债务 CLOSED（扩展性 OPEN，B17-03）；CPU LBS
  VERIFIED（GPU 蒙皮 NOT VERIFIED，B17-02 链路补证）；
  共享底座 VERIFIED（已覆盖契约范围）；DELIVERED
  0/4 不升格，十项交付清单逐个申请（B17-01），
  四态 56/56、56/56、0/7、0/7 不变。
- batch20 核对（WF-M7-BATCH19-REVIEW-001 B20-05）：
  七类设计模板四态 56/56、56/56、0/7、0/7 不变；
  四载体 DELIVERED 0/4（09/10 NOT VERIFIED）；
  共享底座回归与交付包重建不升格整体模板。
- batch21 核对（WF-M7-BATCH20-REVIEW-001 B21-05）：
  七类设计模板四态可追溯矩阵
  `M7_TEMPLATE_STATE_MATRIX_B21.md` 落盘，汇总
  56/56、56/56、0/7、0/7 不变；载体 DELIVERED
  0/4（09/10 缺口）不变。
