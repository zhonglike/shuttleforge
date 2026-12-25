# M7 七类设计模板四态可追溯矩阵（B21-05）

- 日期：2026-12-13，基线 HEAD `579aee3`
- 依据：WF-M7-BATCH20-REVIEW-001 B21-05（四态统计
  须可追溯到七个具体模板：逐模板状态记录、证据
  链接、提交 Hash、依赖清单、缺陷清单；共享底座
  可复用，模板自身启动/资源/运行/交付证据不互替；
  局部 VERIFIED 不升格整体）。
- 口径：TESTED ≠ PASS ≠ VERIFIED ≠ DELIVERED，
  无自动升格；每态须有明确范围。汇总维持
  TESTED 56/56、PASS 56/56、VERIFIED 0/7、
  DELIVERED 0/7。本批 [b21] 证据为引擎/载体层
  （共享底座回归、GPU 骨骼原型二阶段），不构成
  任一设计模板逐类交付证据，四态不变。

## 逐模板矩阵

| 设计模板 | 深度 | TESTED | PASS | VERIFIED | DELIVERED |
|---|---|---|---|---|---|
| anime 二次元 | deep | 8/8 | 8/8 | NO | NO |
| modern 现代 | deep | 8/8 | 8/8 | NO | NO |
| sci_fi 科幻 | deep | 8/8 | 8/8 | NO | NO |
| military 军事 | standard | 8/8 | 8/8 | NO | NO |
| horror 恐怖 | standard | 8/8 | 8/8 | NO | NO |
| retro_pixel 复古像素 | standard | 8/8 | 8/8 | NO | NO |
| cinematic_minimal 电影极简 | standard | 8/8 | 8/8 | NO | NO |

## 逐模板证据与缺口

共同证据（七类逐项无抽样）：56 项 = 7 模板 × 8
检查（名称解析往返、Q12 深度档、注册、覆盖报告、
编辑事务、非法编辑具名拒绝、交付门通过、不完整
具名拒绝），`tests/test_framework_batch10.cpp` [b10]
items==56，登记于
`docs/design/M7_DESIGN_TEMPLATE_VERIFICATION.md`
B10-03 节；B11-03/B13-03/B20-05 逐类复核同文件。
共同依赖：template_infra 注册/清单/编辑事务层、
skin_render 皮肤契约（`docs/design/
M7_SKIN_RENDER_CONTRACT.md`，batch12 冻结）。
共同缺口（VERIFIED/DELIVERED 阻断）：逐类皮肤
资产包、逐类可玩/存档运行时交付、逐类 Shipping
构建、真 GPU 渲染证据（GPU NOT VERIFIED）、
09 真硬件 / 10 平台资产音频（DELIVERED 0/4
同源缺口）。

| 设计模板 | 逐类特有证据 | 逐类缺陷/缺口登记 |
|---|---|---|
| anime | B13-02 anime 皮肤清单接入 full_3d 真实路径 TESTED（软件口径，batch13）；皮肤类 1–2 CPU 证据（batch14）为引擎层 | 逐类资产/Shipping/真 GPU 缺；皮肤环境/UI 类未做 |
| modern | builtin modern 为默认/回退皮肤，接入路径 TESTED（batch13 复核） | 同上 |
| sci_fi | 注册/深度/覆盖层证据（[b9]/[b10]） | 未逐类接入验证；同上共同缺口 |
| military | 注册/深度/覆盖层证据（[b9]/[b10]） | 未逐类接入验证；同上 |
| horror | 注册/深度/覆盖层证据（[b9]/[b10]） | 未逐类接入验证；同上 |
| retro_pixel | 注册/深度/覆盖层证据（[b9]/[b10]） | 未逐类接入验证；同上 |
| cinematic_minimal | 注册/深度/覆盖层证据（[b9]/[b10]） | 未逐类接入验证；同上 |

## 载体口径（分开记账，不折算设计模板四态）

- racing / platformer_2d / arpg / full_3d：五闭环
  VERIFIED（batch6/10/11/12 裁决），交付包
  VERIFIED_WITH_LIMITATIONS，DELIVERED 0/4
  （09/10 NOT VERIFIED，batch17/20 裁决）。
- gal_vn / fps_tps / rts_td：逻辑/共享逻辑
  VERIFIED（batch13/14/15 裁决），整体模板不升格。
- 共享底座：暂停/存档/资源/场景/输入/状态契约
  回归 [b16]/[b20]/[b21]；存档尾部垃圾缺陷
  CLOSED（batch20 裁决）；streaming/teleport 历史
  缺陷 CLOSED（batch18/19 裁决），回归保留。
- GPU 骨骼：CPU LBS/动画链 VERIFIED（batch16/17）；
  GPU 原型阶段证据（batch20/21），GPU NOT
  VERIFIED；权重归一债务
  `WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001`
  OPEN（契约侧 B21-03 已固化，真硬件证据缺）。

## 离 VERIFIED / DELIVERED 的缺口（逐模板同构）

VERIFIED 需：逐类皮肤运行时载体接入证据（加载/
切换/回退渲染，软件口径起步）+ 逐类资产清单与
完整性 + 裁决升格。DELIVERED 另需：十项交付清单
逐类齐备，含 09 真硬件、10 平台资产音频独立
证据，逐个申请不打包自判。任一状态变化须新证据
+ 裁决，不得由其他状态或共享底座证据推导。
