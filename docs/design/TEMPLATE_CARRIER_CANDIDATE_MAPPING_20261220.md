# Template→Carrier 候选映射冻结（2026-12-20，GPT 下一优先级②）

状态：**候选映射 / 工程映射**，GPT 2026-12-20 10:14 裁决批准
定版（窗口 34，见 `docs/reports/GPT_VERDICT_20261220.md` ③）；
**不批准「交付映射」**。本映射冻结供开发验收引用；
`CARRIER_DELIVERED=0/4`、`TEMPLATE_VERIFIED=0/7`、
`TEMPLATE_DELIVERED=0/7`、`READY=NONE`、真实 GPU
`NOT_VERIFIED` 全部不变。依赖占位资产一律标 placeholder，
不得写正式资产已绑定。

来源原件：`docs/design/TEMPLATE_CARRIER_MAPPING_PROPOSED_20261219.md`
（2026-12-19 自审批提案 PROPOSED_NOT_SEALED，登记于
`docs/reports/CARRIER_ADVANCE_20261219.md` 第 4 项）。下表映射
内容与理由逐字沿用原件，未增删改；本文件只做定版状态升级
（提案→候选/工程映射冻结）与 placeholder/正式资产缺口标注。

## 冻结映射（候选/工程映射，非交付映射）

七模板当前 class=full_3d 统一（B1 实例化现状，见
`docs/evidence/b1_instantiation/<template>/template.manifest`
class 行）；冻结不改变实例化 class，改 class 须另行裁决。

| 模板 | 当前 class | 候选目标载体 | 理由（原件） | placeholder / 正式资产缺口 |
|---|---|---|---|---|
| modern | full_3d | full_3d | 通用 3D 基线 | 模板侧 assets.manifest 空清单 placeholder；formal_skin_pack missing；载体侧 formal_art=0 |
| anime | full_3d | arpg | 角色驱动战斗场景 | 同上；另缺 skin_environment_ui_class；载体侧 formal_art=0 |
| sci_fi | full_3d | full_3d | 环境驱动 | 同上；另缺 per_class_integration；载体侧 formal_art=0 |
| military | full_3d | arpg | 单位/战斗 | 同上；另缺 per_class_integration；载体侧 formal_art=0 |
| horror | full_3d | full_3d | 氛围/探索 | 同上；另缺 ambient_audio、per_class_integration；载体侧 formal_art=0 |
| retro_pixel | full_3d | platformer_2d | 2D 像素天然载体 | 同上；另缺 editor_runtime_pixel_consistency、per_class_integration；载体侧 formal_art=0 |
| cinematic_minimal | full_3d | full_3d | 镜头驱动 | 同上；另缺 per_class_integration；载体侧 formal_art=0 |

未映射载体 racing：无对应模板，建议后续模板批次再议，不为凑
映射新开模板（M7 不无限扩面）——沿用原件。racing 载体证据在
`docs/evidence/carrier_advance/racing/`，formal_art=0。

## placeholder / 正式资产缺口（逐项，以原件为准）

- 模板侧：七模板 `assets.manifest.json` 均为
  `{"assets": [], ...}` 空清单（2026-12-20 实查），即占位
  placeholder，无任何正式资产绑定；formal_skin_pack 七模板
  全 missing_named，正式皮肤包 0/7（OV-09）。
- 载体侧：四载体（arpg/full_3d/platformer_2d/racing）各 4 件
  A5 程序化资产（PPM/OBJ/WAV/token，共 16 件）经登记+校验
  PASS，但 formal_art=0，正式资产仍 0/4，清单 10 不豁免
  （`docs/reports/CARRIER_ADVANCE_20261219.md` 第 2 项；
  原始日志 `docs/evidence/carrier_advance/run.log`，
  4/4 PASS + 负对照具名拒绝）。程序化资产为 placeholder 级，
  不得写正式资产已绑定。
- 载体证据目录：`docs/evidence/carrier_advance/<carrier>/`
  每载体 7 文件（project.wfproj + assets.manifest.json +
  scenes/main.wfscene + assets/ 4 件）。
- 共同未验：per_class_win32、real_gpu（七模板 missing_named）；
  真实 GPU NOT_VERIFIED；音频设备 0、D6-DEV 仅开发验证
  （GPT 裁决②）。

## 边界

- 本冻结只锁「候选/工程映射」引用口径，不构成任一模板或载体
  的 VERIFIED/DELIVERED 证据；carrier 0/4、template 0/7 不变。
- 映射变更（改目标载体、改实例化 class、racing 新增模板）
  须重新送 GPT 裁决，不在本冻结授权内。
- 原件提案文件保留不删（零删除），其 PROPOSED_NOT_SEALED
  状态由本文件接续定版。
