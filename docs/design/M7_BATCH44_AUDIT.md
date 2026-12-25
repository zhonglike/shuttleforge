# M7 B44 审计集（P0/P3/P4/P5，2026-12-15）

基线 `5f85f98`；依据 WF-M7-BATCH43-REVIEW-001
PARTIAL，O3 RETAIN OLD、切换审查 CLOSED，
1.01 不变。阈值全不变；历史红保留；未复现
不构成消除；DELIVERED 0/4；产品代码未改。

## P0 12 类红灯整改登记

整改口径：逐类登记已实施的治理/自动化/
归因措施与剩余缺口；无一类宣称消除，
稳定性以本批完整 CTest 组装 + repeat 为据
（见 B44 报告 §3），单批全绿不关闭债务。

| 红灯类 | 已实施整改 | 状态 |
|---|---|---|
| hull ratio>1.00 | 身份捕获、隔离复跑、重启对照（B37–B42） | OPEN |
| hull guardband | 同上，历史值保留 | OPEN |
| hull nonsphere>3.0 | 同上 | OPEN |
| hull cancel p95>50 | 同上 | OPEN |
| O4 ratio>1.01 | 估计量治理、逐批身份捕获 | OPEN |
| p3 O4>1.01 | 同上 | OPEN |
| O3 旧法>1.01 | RETAIN OLD 定版、切换审查关闭、红不改判 | OPEN（口径定版） |
| snapshot cpu/max_copy>5 | 三签名分离、memcpy 隔离、墙钟/CPU 双记 | OPEN |
| ICD presence | 恢复脚本+自动化门禁+重复演练（P1） | OPEN（自动化形态） |
| physics panel>50ms | 身份捕获、repeat 对照 | OPEN |
| device creation chain | 并发上限登记（≤16 本 VM）、阶梯复测 | OPEN |
| CTest 组装 | 本批完整组装+repeat 真跑 | 见报告 |

## P3 七载体独立验证证据

[b44] 七载体拒绝后合法/pause 等价/骨骼
stale/double-free 全过（5 用例/36,800 断言）；
[b17] 四载体 smoke 独立行（racing 240 步、
其余 120 步，hash 见证据）；[streaming]+
[capacity] 10/726。四态 56/56、56/56、0/7、
0/7 不变，不升格。

## P4 四载体交付物

交付包 `b44-afdec39` 重建于
`/tmp/wf-b44-delivery/`（不入仓），build/verify
均 exit 0，manifest sha256 见
`docs/evidence/m7_batch44/delivery_packages.txt`
（racing/platformer_2d/arpg/full_3d 四包，
7/7/9/7 文件）。十项清单 01–08 已证据，
09 真硬件/10 平台资产音频 NOT VERIFIED
不得替代，DELIVERED 0/4 不变。

## P5 M7 交付审计

| 项 | 状态 |
|---|---|
| M7 Core Framework | ✅ PASS/CLOSED（B9） |
| 七载体逻辑/底座 | ✅ 本地证据（四态不变） |
| CTest 19/19 | 🔄 B42 达成，本批完整组装复核 |
| O3 估计量 | ✅ RETAIN OLD 定版，切换审查 CLOSED |
| ICD 恢复自动化 | 🔄 门禁+重复演练，持久性未修复 |
| snapshot 债务 | ❌ OPEN（三签名） |
| 模板 VERIFIED/DELIVERED | ❌ 0/7、0/7；载体 0/4 |
| 真 GPU/真机/Shipping | ❌ NOT VERIFIED |
| M8 主线并入 | ❌ 原型孤立未批准 |
| M9/M10+ | ❌ 未开始 |
