# CROSS_BOOT B159 — 冻结保全与 Anime 清单审计/sci_fi 单元
GPT 裁决 B158 PASS WITH CONDITIONS，Anime 模板单元级 VERIFIED/ACCEPTED/DELIVERED 批准，条件为 B159 补齐第 17 文件排除规则审计，批准 B159。基线 eebc9fc。零删除。外部线 `EXTERNAL_EVIDENCE_TRACK_FROZEN` 保全：PENDING_EXTERNAL=3、AVAILABLE=0、新增 0、责任方 UNKNOWN、渠道 MISSING、恢复四项均 0；主聊五问决定保全，本批不检查不扫描。探针 00:43:16Z exit0，boot 90531dc4（与 B153–B158 同 boot），system/user ICD VALID、Loader 2/1/1/-9、hook 本 boot 0。同 boot 在位不等于跨 boot 持久性。CROSS_BOOT OPEN+BLOCKED，B/C NOT_READY，R1–R7 冻结 REGISTERED 7/7，`NO_NEW_EXTERNAL_EVIDENCE`。

## 历史与统计保全
`duplicate_rows=0` 仅限登记文本层；证明—实体确认映射 0；DEP-09 直接 1/未确认 2；审计 CLOSED_WITH_UNRESOLVED_ITEMS、证据路径 OBJECT_SIDE_ONLY。原始交接 0/3/3/2/0 分母 8、依赖 2/2·4/4·3/3·4/4 合计 13、朴素合并 21 不采用；确认重复 5、未决 3，分析 16，区间 13–16，总体率 `NOT_DEFINED`。

## B159 要点（详见报告）
Anime 17 文件逐项审计：与 B158 基线 17/17 逐字一致、checksum 16/16（第 17 为 CHECKSUMS.sha256 1591B 清单自引用排除，逐项登记非套用 Modern 规则）、运行依赖 11/11、闭包连续 10/10，仓库外复跑 diff=0 与签收哈希一致、失败 PASS、篡改/缺失 exit1，B158 条件闭环。Modern 复核 17/17 同法通过。两单元三状态各绑定自身身份/版本/证据，不传播模板整体 0/7/载体 0/4。四切片正/逆序 COMBINED_LINK_OK 强符号重复 0 四哈希一致。sci_fi 候选单元 17 文件 checksum 16/16 仓库外 diff=0 失败 PASS 篡改/缺失 exit1，申请单元级 VERIFIED/ACCEPTED（及单元 DELIVERED 如允许）待 GPT。09/10 不可豁免，M8 隔离不折算。
