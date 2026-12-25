# CROSS_BOOT B165 — 冻结保全与七模板运行时/故障隔离审计
GPT 裁决 B164 PASS（七单元 7/7、组合链接/跨模板通过、计数纠正 10 项），批准 B165 七模板运行时验证与四载体独立门禁补证。基线 f9ae841。零删除。外部线 `EXTERNAL_EVIDENCE_TRACK_FROZEN` 保全：PENDING_EXTERNAL=3、AVAILABLE=0、新增 0、责任方 UNKNOWN、渠道 MISSING、恢复四项均 0；主聊五问决定保全，本批不检查不扫描。探针 01:17:04Z exit0，boot 90531dc4（与 B153–B164 同 boot），system/user ICD VALID、Loader 2/1/1/-9、hook 本 boot 0。同 boot 在位不等于跨 boot 持久性。CROSS_BOOT OPEN+BLOCKED，B/C NOT_READY，R1–R7 冻结 REGISTERED 7/7，`NO_NEW_EXTERNAL_EVIDENCE`。

## 历史与统计保全
`duplicate_rows=0` 仅限登记文本层；证明—实体确认映射 0；DEP-09 直接 1/未确认 2；审计 CLOSED_WITH_UNRESOLVED_ITEMS、证据路径 OBJECT_SIDE_ONLY。原始交接 0/3/3/2/0 分母 8、依赖 2/2·4/4·3/3·4/4 合计 13、朴素合并 21 不采用；确认重复 5、未决 3，分析 16，区间 13–16，总体率 `NOT_DEFINED`。

## B165 要点（详见报告）
七单元冻结复核各与 B164 基线 17/17 逐字一致、checksum 16/16（第 17 清单自引用）、闭包 11/11、仓库外 diff=0 与签收哈希一致、失败 PASS、篡改/缺失 exit1。七模板组合运行时两跑 RUNTIME7_OK bad=0：启动→注册 7→逐个 apply+渲染七哈希与签收一致 generation 1→7→错误传播（门拒绝 7 带 code/message、未知 NotFound/ParseError）→故障矩阵六场景（加载失败隔离/资源缺失拒绝+回退/接口失败拒绝/重复加载 dup 拒绝 7+重 apply 计数/重复卸载 fallback x2 计数/中途退出新会话隔离）→退出释放 generation=10 released=10，确定性 diff=0（thread id 归一）。资产/音频接口检查 AUDIO_IFACE_OK（合成 clip+Null 后端，设备输出 NOT VERIFIED），GLB 样本头校验+截断/缺失具名拒绝，正式资产仍 0/4。整体前置 OV-06/OV-08 范围扩至运行时/故障，计数 VERIFIED=7/OPEN=2/BLOCKED=1 合计 10 不变，`TEMPLATE_OVERALL_VERIFICATION_NOT_GRANTED`，模板整体 0/7。四切片正/逆序 COMBINED_LINK_OK 强符号重复 0。载体门禁矩阵 B165 复核无载体满足全部原始门禁，载体 DELIVERED 0/4。09/10 不可豁免，M8 隔离不折算。
