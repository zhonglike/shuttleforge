# B9-02 17 类运行时载体状态与路线

- 依据：WF-M7-BATCH8-REVIEW-001；矩阵
  `docs/design/M7_TEMPLATE_MATRIX.md`（batch8）。
- 状态词：VERIFIED / PARTIAL / NO_RUNTIME_CARRIER /
  DEFERRED。深度模板优先（Q1 deep 六类先行）。

| # | 类 | 深度 | 载体状态 | 路线（下一步载体工作） |
|---|---|---|---|---|
| 0 | gal_vn | deep | NO_RUNTIME_CARRIER | VN 运行时（脚本/立绘/存档绑定）；设计模板 anime 对接 |
| 1 | fps_tps | deep | NO_RUNTIME_CARRIER | 角色控制器+武器/命中载体（复用 BODY/物理） |
| 2 | arpg | deep | PARTIAL（RPG 模块相邻未绑定） | 绑定 RPG 模块+实时战斗层，优先于新建 |
| 3 | rts_td | deep | NO_RUNTIME_CARRIER | 单位/寻路/波次载体（复用导航/租约） |
| 4 | racing | standard | VERIFIED（Q6） | 仅补逐类 Shipping/真硬件基线 |
| 5 | survival_horror | standard | NO_RUNTIME_CARRIER | 氛围/资源/敌人载体（LIGHT FX 复用） |
| 6 | stealth_puzzle | standard | NO_RUNTIME_CARRIER | 感知/机关载体 |
| 7 | mmorpg_open_world_rpg | standard | PARTIAL（单机+回环 PASS，真实联网 NOT VERIFIED） | 真实联网独立立项，不混入模板门 |
| 8 | simulation_city_builder | standard | DEFERRED（城市为未来游戏项目边界） | 引擎侧仅能力承接，不建城市载体 |
| 9 | sandbox_voxel | standard | NO_RUNTIME_CARRIER | 体素编辑/物理载体（hull 底座复用） |
| 10 | card_turn_based_tactical | standard | NO_RUNTIME_CARRIER | 牌局/回合状态机载体 |
| 11 | sports_flight_drone | standard | NO_RUNTIME_CARRIER | 飞行载体（租约无人机优先级已备） |
| 12 | platformer_2d | deep | PARTIAL→载体建成（B10-01 五闭环 TESTED，待裁决升格） | 逐类 Shipping 包/真硬件基线仍 NOT VERIFIED |
| 13 | top_down_2d | standard | NO_RUNTIME_CARRIER | 复用 physics2d 平面载体扩展 |
| 14 | two_point_five_d | standard | NO_RUNTIME_CARRIER | 2.5D 渲染/碰撞映射载体 |
| 15 | full_3d | deep | PARTIAL（引擎 3D 底座 VERIFIED，模板载体未绑定） | 模板载体绑定底座（场景/角色/存档） |
| 16 | hybrid_2d3d | standard | NO_RUNTIME_CARRIER | 2D/3D 混合管线载体 |

## 汇总与排期建议（请裁决）

- VERIFIED 1/17（racing）；PARTIAL 4/17
  （arpg/mmorpg/platformer_2d/full_3d）；
  NO_RUNTIME_CARRIER 11/17；DEFERRED 1/17。
- 深度优先序：platformer_2d（补存档）→ arpg
  （绑定）→ full_3d（绑定）→ gal_vn → fps_tps →
  rts_td；standard 类随后，city 维持 DEFERRED。
- 每类关闭仍须五环全证据（可玩/可改/存档/
  构建/证据），不降门；TEMPLATE DELIVERY GATE
  在逐类关闭前保持 OPEN。

## B10-01 更新（2026-12-12）

platformer_2d 真实运行时载体建成
（`src/framework/platformer2d.cpp`）：可玩/可改/存档/
构建登记/证据五闭环 [b10] 实证（见 batch10 报告）。
状态升格待 GPT 裁决，本文件不自行改判 VERIFIED；
逐类 Shipping 包与真硬件基线仍 NOT VERIFIED。
下一优先 arpg（绑定 RPG 模块）。
