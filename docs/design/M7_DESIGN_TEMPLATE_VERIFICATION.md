# B9-03 七类设计模板深度交付核验

- 依据：Q12（7 类全交付，二次元/现代/科幻深，
  军事/恐怖/复古像素/电影极简标准）；batch9
  测试 [b9] 2 用例/56 断言。
- 核验维度：运行时/可玩/可改/存档/构建/证据。
- 诚实口径：设计模板当前为注册/深度/覆盖层
  对象（template_infra），无独立 UI 皮肤运行时
  载体；下表 NOT VERIFIED 项不以注册证据冒充。

| 设计模板 | 深度 | 运行时 | 可玩 | 可改 | 存档 | 构建 | 证据 |
|---|---|---|---|---|---|---|---|
| anime 二次元 | deep | TESTED（注册/解析/覆盖） | NOT VERIFIED | TESTED（编辑事务） | NOT VERIFIED | TESTED（骨架 L4 共享） | PARTIAL（HQ 共享） |
| modern 现代 | deep | TESTED | NOT VERIFIED | TESTED | NOT VERIFIED | TESTED（共享） | PARTIAL |
| sci_fi 科幻 | deep | TESTED | NOT VERIFIED | TESTED | NOT VERIFIED | TESTED（共享） | PARTIAL |
| military 军事 | standard | TESTED | NOT VERIFIED | TESTED | NOT VERIFIED | TESTED（共享） | PARTIAL |
| horror 恐怖 | standard | TESTED | NOT VERIFIED | TESTED | NOT VERIFIED | TESTED（共享） | PARTIAL |
| retro_pixel 复古像素 | standard | TESTED | NOT VERIFIED | TESTED | NOT VERIFIED | TESTED（共享） | PARTIAL |
| cinematic_minimal 电影极简 | standard | TESTED | NOT VERIFIED | TESTED | NOT VERIFIED | TESTED（共享） | PARTIAL |

## 本批实证（[b9]）

- 七类逐类：名称解析往返、Q12 深度档、注册、
  交付门（五环齐备时）通过、覆盖报告逐类出现。
- 未知设计模板具名拒绝（无回退默认）。
- 五环不齐（仅 editable 形状）交付门具名拒绝，
  缺环逐项点名（playable/save 等）。

## 缺口与路线

- UI 皮肤运行时载体（材质/字体/布局按设计模板
  切换并渲染证据）未建：WF-M7-010 剩余项，
  与 009 四材质证据对接后逐类补渲染截图。
- 深度三类优先补运行时载体；标准四类随后。
- 在此之前设计模板状态 = IMPLEMENTED（注册层）
  / 运行时交付 NOT VERIFIED。

## B10-03 56 项矩阵（2026-12-12）

56 项 = 7 模板 × 8 检查，逐项断言无抽样
（tests/test_framework_batch10.cpp [b10]，items==56）：

| # | 检查 | 证据形态 |
|---|---|---|
| 1 | 名称解析往返 | parse(to_string(d))==d 逐类 |
| 2 | Q12 深度档 | 深三类/标准四类逐类 |
| 3 | 注册 | TemplateRegistry 注册成功、无重复 |
| 4 | 覆盖报告 | coverage_text 逐类出现 |
| 5 | 编辑事务 | manifest 文本编辑→解析→字段生效 |
| 6 | 非法编辑具名拒绝 | 坏 class 拒绝 + 注册表不变（不半提交） |
| 7 | 交付门通过 | 五环齐备 check_deliverable 通过 |
| 8 | 不完整具名拒绝 | 缺环点名 playable |

七类 × 八项全过。**不在 56 项内**：皮肤运行时载体
（加载/切换/回退渲染）仍 NOT VERIFIED；设计模板
可玩/存档运行时交付仍 NOT VERIFIED。56 项通过
不等于设计模板交付完成。

## B11-03 56 项设计结论与证据复核（2026-12-12）

口径（WF-M7-BATCH10-DECISION-001）：矩阵完整性 PASS ≠ 设计交付。
下表逐项结论：检查项本身 TESTED 通过；设计/运行时交付结论单列，
缺陷不以检查通过掩盖。证据：tests/test_framework_batch10.cpp [b10]
56 项逐项断言（items==56）+ 本批复核。

| 设计模板 | 深度 | 1 名称往返 | 2 Q12 深度 | 3 注册 | 4 覆盖报告 | 5 编辑事务 | 6 非法拒绝不半提交 | 7 交付门通过(五环齐备) | 8 不完整具名拒绝 | 设计交付结论 | 缺陷/缺口 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| anime 二次元 | deep | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | PARTIAL（注册/编辑层） | 皮肤运行时载体 NOT VERIFIED；可玩/存档运行时交付 NOT VERIFIED；逐类渲染证据缺 |
| modern 现代 | deep | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | PARTIAL（注册/编辑层） | 皮肤运行时载体 NOT VERIFIED；可玩/存档运行时交付 NOT VERIFIED；逐类渲染证据缺 |
| sci_fi 科幻 | deep | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | PARTIAL（注册/编辑层） | 皮肤运行时载体 NOT VERIFIED；可玩/存档运行时交付 NOT VERIFIED；逐类渲染证据缺 |
| military 军事 | standard | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | PARTIAL（注册/编辑层） | 皮肤运行时载体 NOT VERIFIED；可玩/存档运行时交付 NOT VERIFIED；逐类渲染证据缺 |
| horror 恐怖 | standard | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | PARTIAL（注册/编辑层） | 皮肤运行时载体 NOT VERIFIED；可玩/存档运行时交付 NOT VERIFIED；逐类渲染证据缺 |
| retro_pixel 复古像素 | standard | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | PARTIAL（注册/编辑层） | 皮肤运行时载体 NOT VERIFIED；可玩/存档运行时交付 NOT VERIFIED；逐类渲染证据缺 |
| cinematic_minimal 电影极简 | standard | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | TESTED | PARTIAL（注册/编辑层） | 皮肤运行时载体 NOT VERIFIED；可玩/存档运行时交付 NOT VERIFIED；逐类渲染证据缺 |

复核结论：56/56 检查项 TESTED 通过（无漏项、无抽样）；七类设计
交付结论均为 PARTIAL——注册/深度/覆盖/编辑事务层成立，运行时
皮肤载体（B11-04 设计+隔离原型）与逐类可玩/存档/渲染证据未
交付前，设计模板整体不得宣称交付完成。深度三类优先补运行时
载体与渲染证据，标准四类随后；深度等级不降。

## B12-03 四态分开登记（2026-12-12）

依据 WF-M7-BATCH11-DECISION-001：56/56 TESTED 与
交付 PARTIAL 分开记账。本节把四个状态词拆开，
禁止互相冒充：

- **TESTED**：检查项已在自动化测试中执行并带断言
  （执行事实；TESTED 的检查可以失败）。
- **PASS**：检查结果满足其判据（结果事实；
  PASS 不等于交付）。
- **VERIFIED**：该范围经 GPT 裁决确认的五闭环/
  载体级证据（裁决事实；无裁决不得自称）。
- **DELIVERED**：运行时载体 + 逐类 Shipping/渲染
  证据齐备并可交付用户（交付事实）。

| 设计模板 | 深度 | TESTED | PASS | VERIFIED（交付范围） | DELIVERED |
|---|---|---|---|---|---|
| anime 二次元 | deep | 8/8 | 8/8 | NO | NO |
| modern 现代 | deep | 8/8 | 8/8 | NO | NO |
| sci_fi 科幻 | deep | 8/8 | 8/8 | NO | NO |
| military 军事 | standard | 8/8 | 8/8 | NO | NO |
| horror 恐怖 | standard | 8/8 | 8/8 | NO | NO |
| retro_pixel 复古像素 | standard | 8/8 | 8/8 | NO | NO |
| cinematic_minimal 电影极简 | standard | 8/8 | 8/8 | NO | NO |

汇总：TESTED 56/56；PASS 56/56（矩阵完整性 PASS
经 WF-M7-BATCH10-DECISION-001 裁决）；VERIFIED
0/7（交付范围；注册/编辑层 TESTED 不升格）；
DELIVERED 0/7。设计交付结论维持 PARTIAL，缺口：
皮肤运行时载体（B12-04 接口契约准备中）、逐类
可玩/存档运行时、逐类渲染证据。任一状态变化须
有对应新证据 + 裁决，不得由其他状态推导。

## B13-03 四态逐类复核（2026-12-12）

依据 WF-M7-BATCH12-DECISION-001：四态为正式口径，
本批逐类复核（证据 [b13] 第六用例 + B13-02 皮肤
接入证据）。皮肤接入 full_3d 真实路径（软件渲染
口径）是集成证据，不改变任何设计模板的
VERIFIED/DELIVERED 状态——逐类皮肤资产、逐类
Shipping 与真 GPU 渲染证据仍缺。

| 设计模板 | 深度 | TESTED | PASS | VERIFIED（交付范围） | DELIVERED | 复核注记 |
|---|---|---|---|---|---|---|
| anime 二次元 | deep | 8/8 | 8/8 | NO | NO | B13-02 anime 皮肤清单接入 full_3d 路径 TESTED（软件口径）；逐类资产/Shipping 缺 |
| modern 现代 | deep | 8/8 | 8/8 | NO | NO | builtin modern 为默认/回退皮肤，接入路径 TESTED；同上 |
| sci_fi 科幻 | deep | 8/8 | 8/8 | NO | NO | 未逐类接入验证 |
| military 军事 | standard | 8/8 | 8/8 | NO | NO | 未逐类接入验证 |
| horror 恐怖 | standard | 8/8 | 8/8 | NO | NO | 未逐类接入验证 |
| retro_pixel 复古像素 | standard | 8/8 | 8/8 | NO | NO | 未逐类接入验证 |
| cinematic_minimal 电影极简 | standard | 8/8 | 8/8 | NO | NO | 未逐类接入验证 |

汇总不变：TESTED 56/56；PASS 56/56；VERIFIED
0/7；DELIVERED 0/7。设计交付结论维持 PARTIAL。

## B20-05 四态台账核对（2026-12-13）

依据 WF-M7-BATCH19-REVIEW-001 B20-05：逐类核对
TESTED/PASS/VERIFIED/DELIVERED，局部 VERIFIED 不
升格整体。本批新增证据（共享底座跨模板回归 [b20]、
四载体交付包重建、GPU 骨骼受控原型）均为引擎/
载体层证据，不构成任一设计模板的逐类交付证据：
逐类皮肤资产、逐类 Shipping、真 GPU 渲染仍缺。

| 设计模板 | TESTED | PASS | VERIFIED（交付范围） | DELIVERED |
|---|---|---|---|---|
| anime 二次元 | 8/8 | 8/8 | NO | NO |
| modern 现代 | 8/8 | 8/8 | NO | NO |
| sci_fi 科幻 | 8/8 | 8/8 | NO | NO |
| military 军事 | 8/8 | 8/8 | NO | NO |
| horror 恐怖 | 8/8 | 8/8 | NO | NO |
| retro_pixel 复古像素 | 8/8 | 8/8 | NO | NO |
| cinematic_minimal 电影极简 | 8/8 | 8/8 | NO | NO |

汇总不变：TESTED 56/56；PASS 56/56；VERIFIED 0/7；
DELIVERED 0/7。载体口径分开记账：racing/
platformer_2d/arpg/full_3d 五闭环 VERIFIED、
DELIVERED 0/4（09/10 缺口）；gal_vn/fps_tps/rts_td
逻辑/共享逻辑 VERIFIED，整体模板不升格。

## B21-05 四态可追溯矩阵（2026-12-13）

依据 WF-M7-BATCH20-REVIEW-001 B21-05：逐模板
可追溯矩阵落盘
`docs/design/M7_TEMPLATE_STATE_MATRIX_B21.md`
（逐模板状态/证据链接/依赖/缺陷缺口/离 VERIFIED
与 DELIVERED 缺口；载体口径分开记账）。本批
[b21] 证据为引擎/载体层，不构成逐类交付证据。
汇总不变：TESTED 56/56；PASS 56/56；VERIFIED
0/7；DELIVERED 0/7。
