# CROSS_BOOT B160 — 冻结保全与 Sci-Fi 闭包补审/military 单元
GPT 裁决 B159 PASS，Sci-Fi 模板单元级 VERIFIED/ACCEPTED/DELIVERED 批准，批准 B160 Sci-Fi 依赖闭包补审+第四模板单元推进。基线 1db068c。零删除。外部线 `EXTERNAL_EVIDENCE_TRACK_FROZEN` 保全：PENDING_EXTERNAL=3、AVAILABLE=0、新增 0、责任方 UNKNOWN、渠道 MISSING、恢复四项均 0；主聊五问决定保全，本批不检查不扫描。探针 00:48:37Z exit0，boot 90531dc4（与 B153–B159 同 boot），system/user ICD VALID、Loader 2/1/1/-9、hook 本 boot 0。同 boot 在位不等于跨 boot 持久性。CROSS_BOOT OPEN+BLOCKED，B/C NOT_READY，R1–R7 冻结 REGISTERED 7/7，`NO_NEW_EXTERNAL_EVIDENCE`。

## 历史与统计保全
`duplicate_rows=0` 仅限登记文本层；证明—实体确认映射 0；DEP-09 直接 1/未确认 2；审计 CLOSED_WITH_UNRESOLVED_ITEMS、证据路径 OBJECT_SIDE_ONLY。原始交接 0/3/3/2/0 分母 8、依赖 2/2·4/4·3/3·4/4 合计 13、朴素合并 21 不采用；确认重复 5、未决 3，分析 16，区间 13–16，总体率 `NOT_DEFINED`。

## B160 要点（详见报告）
Sci-Fi 17 文件逐项审计：与 B159 基线 17/17 逐字一致、checksum 16/16（第 17 为 CHECKSUMS.sha256 1591B 清单自引用排除）、运行依赖闭包逐项补审 11/11 包内（10 资源+入口，名称/路径/SHA/类型/来源/包内登记，构建时 g++ 与运行时 stdlib 区分、逐类资产缺失登记 NOT VERIFIED）、闭包连续 10/10，仓库外复跑 diff=0 与签收哈希一致、失败 PASS、篡改/缺失 exit1，闭包遗漏 0、无需修包。Modern/Anime 复核 17/17 同法通过。三单元三状态各绑定自身身份/版本/证据，不传播模板整体 0/7/载体 0/4。四切片正/逆序 COMBINED_LINK_OK 强符号重复 0 四哈希一致。military 候选单元 17 文件 checksum 16/16 仓库外 diff=0 失败 PASS 篡改/缺失 exit1，申请单元级 VERIFIED/ACCEPTED（及单元 DELIVERED 如允许）待 GPT。09/10 不可豁免，M8 隔离不折算。
