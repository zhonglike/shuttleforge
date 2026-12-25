# M7 B49 CTest 分段检查点恢复契约（P1，预登记冻结）

冻结于 B49 执行前。分段组装不等于单次连续
19/19；18/19 不得写成 19/19；run3b 等历史
身份不得改名逃避。

## 冻结身份
- 提交：A 提交 fa1c7f5（基线 d2035b5）。
- 构建目录 build-b42，Release/Ninja，-j2。
- 测试清单：ctest -N 共 19 项（unit、stress、
  repeat_stability、其余 16 项），清单原文入
  证据 ctest_manifest.txt 头部。
- 二进制 sha256 入证据；组装期间产品/测试
  代码不改，改则组装作废重冻。

## 分组与身份
- 组：unit / stress / rest16 / repeat_run1 /
  repeat_run2 / repeat_run3。repeat 每轮独立
  身份（repeat_stability.sh runs=1，日志独立）。
- 每组每次尝试独立 attempt 编号与日志文件，
  manifest.tsv 追加记录：组、attempt、开始、
  结束、退出码、结果、日志 sha256、loadavg。
- 心跳 heartbeat.txt 每 60s 更新（组、attempt、
  已运行秒数、loadavg、可用内存）。

## 恢复规则
- 已 PASS 组（同冻结身份）恢复时跳过，不重复
  计数；计数按 19 个测试名去重。
- 有 START 无 END 的组 = INTERRUPTED，不计
  PASS，恢复时以新 attempt 重跑，旧日志保留。
- FAILED 组不跳过、不改名；重跑须新 attempt
  且原失败记录保留在 manifest 与报告中；
  重跑绿不取消原红的历史登记。
- 恢复不丢测试：rest16 以 ctest -E 排除
  unit/stress/repeat，16 项逐项在日志中；
  unit/stress/repeat 各自单独成组，合计
  1+1+1+16=19。
- 不污染身份：attempt 日志互不覆盖
  （append-only manifest + 独立日志名）。

## 判定
- 组装 19/19 仅当 unit、stress、rest16(16/16)、
  repeat_run1/2/3 全部 PASS（同一冻结身份）。
- 任一红/中断未恢复 = 如实登记 X/19 与身份，
  不重试刷绿到改写历史；新 attempt 结果与
  原红并列报告。
- 历史中断与失败（B48 四次重启、run3b 两红）
  继续留档，不因本批结果消除。
