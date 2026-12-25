# M7 B46 审计集（P0/P1/P3/P4/P5，2026-12-15）

基线 `a40ed14`；依据 WF-M7-BATCH45-REVIEW-001
PARTIAL。阈值全不变；历史红保留；未复现
不构成消除；DELIVERED 0/4；产品代码未改
（新增工具脚本 tools/icd_persist_install.sh）。

## P0 O4 调度敏感调查
B45 repeat 红 O4 1.01852（loadavg 4.50）、
B44 p3 O4 1.01386 为历史类计时红，身份
已捕获、债务 OPEN。本批 [b46] o4shape
诊断 8 reps：ratio_p50 越界 0/8
（0.99756–1.00421，loadavg 约 2.8–3.0）、
paired 越界 0/8。与 B45 o4shape 越界 2/8
（loadavg 约 3.7）对照：越界随负载出现、
低负载不出现，P50 估计量调度敏感形态
再现；门禁估计量未切换、1.01 不变，
诊断不改判历史红，未复现不构成消除。
O3 复测（RETAIN OLD）：自然 d 旧 1.506/
v2 3.098，竞争 d 旧 -0.892/v2 -0.144
（竞争两法均负，如实登记）；未切换。

## P1 ICD 两状态 + 持久性实际修复尝试
两状态拆分登记：
(1) 系统 ICD 重启持久性：OPEN 未关闭
（VM 镜像重置抹除 /usr/share 副本，
B41–B45 多次实证；本批系统副本在位
md5 一致系恢复/镜像现状，不构成持久）。
(2) 恢复自动化：单独登记，脚本
tools/icd_restore.sh + 演练/重启后恢复
证据齐备（B41–B46），不等于 (1) 关闭。
实际修复尝试（本批新增）：用户级 ICD
manifest 安装至 ~/.local/share/vulkan/
icd.d/lvp_icd.json（home 跨 VM 替换
存续），library_path 绝对指向固定前缀
libvulkan_lvp.so，脚本
tools/icd_persist_install.sh 入仓。
隔离验证：遮蔽系统 lvp_icd.json 后，
无 VK_ICD_FILENAMES 枚举 physical
devices=1（仅用户路径），RHI OK；
恢复系统副本后 devices=2。其后 VM 真实
重启（中断本批 CTest repeat，日志保留）：
系统 lvp_icd.json 缺失（present=0，
restore --check-only exit 1 失败关闭），
用户级 manifest 存续 md5 不变，无环境
变量枚举 devices=1 RHI OK——用户级
持久化跨重启实证成立（单次重启样本）。
系统持久性 (1) 仍 OPEN 不关闭；用户级
修复与恢复自动化分别登记，关闭与否
由裁决，不自宣称。

## P2 snapshot
[b46] idle cpu_max 0.52194、竞争
cpu_max 0.57635（cpu_over5=0，
copy_wall max 66.00742 墙钟签名），
memcpy chunks8 cpu_max 1.77250、
churn 2.06034，双未复现 ≥5；三签名
台账维持，债务 OPEN，5 ms 不变。

## P3 七载体 VERIFIED 推进
[b46] 5 用例/30,354 断言全过；[b17]
3/1,594；[streaming]+[capacity] 10/726。
四态 56/56、56/56、0/7、0/7 不变：
本地逻辑证据累积不升格 VERIFIED，
09/10 真机证据仍缺，推进以证据包
形态登记，升格由裁决。

## P4 四载体交付物
交付包 `b46-761db15` build/verify 均
exit 0，manifest sha256 见证据
（9/7/7/7 文件）。09/10 NOT VERIFIED
不得替代，DELIVERED 0/4。

## P5 审计
| 项 | 状态 |
|---|---|
| M7 Core Framework | ✅ PASS/CLOSED（B9） |
| 七载体逻辑/底座 | ✅ 本地证据（四态不变） |
| CTest 19/19 | ✅ 本批组装达成（中断+重跑） |
| O3 估计量 | ✅ RETAIN OLD 定版，审查 CLOSED |
| ICD 系统持久性 | ❌ OPEN（两状态之一） |
| ICD 恢复自动化 | 🔄 证据齐，单独登记 |
| ICD 用户级修复 | 🔄 隔离+单次重启实证，待裁决 |
| snapshot 债务 | ❌ OPEN（三签名） |
| 模板 VERIFIED/DELIVERED | ❌ 0/7、0/7；载体 0/4 |
| 真 GPU/真机/Shipping | ❌ NOT VERIFIED |
| M8 主线并入 | ❌ 原型孤立未批准 |
| M9/M10+ | ❌ 未开始 |
