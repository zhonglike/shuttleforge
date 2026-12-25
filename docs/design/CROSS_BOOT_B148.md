# CROSS_BOOT B148 — 外部证据事项冻结与所有者决策登记

GPT 裁决 B147 PASS WITH CONDITIONS 批准 B148
冻结决策。基线 06efc66。零删除、只读不提权、
不装服务、不改启动/ICD、不真实重启、不自行
外发、不恢复客体扫描。探针 23:53:45Z exit0，
同 boot 7bc7da80，Loader 2/1/1/-9，hook 0。
同 boot 在位不等于跨 boot 持久性。
`EXTERNAL_EVIDENCE_TRACK_FROZEN`，
`NO_NEW_EXTERNAL_EVIDENCE`。

## 三项外部请求冻结台账（逐项独立）
- REQ-EXT-01 ↔ DUP-01：需 R1 provisioning
  写入日志摘录 + GPT 计数单位裁决；依据
  B145 PENDING_EXTERNAL+IDENTITY_UNRESOLVED；
  责任方 UNKNOWN；响应渠道 MISSING；阻塞
  R1 未发送无渠道、GPT 裁决未收到；恢复
  最小条件见下四项。
- REQ-EXT-02 ↔ DUP-05：需 R4 宿主持久层
  文档或 R6 授权重启对照；依据同上；责任
  方 UNKNOWN；渠道 MISSING；阻塞 R4 未发送
  无渠道、R6 未呈送未授权。
- REQ-EXT-03 ↔ DUP-06：需 R4 DEP-09 范围
  定义或 GPT 范围裁决；依据同上；责任方
  UNKNOWN；渠道 MISSING；阻塞 R4 未发送无
  渠道、GPT 裁决未收到。
计数 PENDING_EXTERNAL=3、AVAILABLE=0、新增
证据 0、RESPONSE_CHANNEL=MISSING 3 项。
不补造责任方、邮箱、网址、联系人或期限。

## 主动调查冻结范围
冻结仅针对无响应渠道的三项外部请求：停止
重复主动调查、不恢复客体扫描、不重复检查
无新增信息历史材料、不换查询方式或批次
编号制造进展；历史请求/证据/状态记录保留，
零删除零覆盖。不影响其他已授权引擎开发。

## 所有者决策登记（经主聊，五问/项）
三项各登记：①是否指定外部证据责任方；
②是否提供合法可访问响应渠道；③是否授权
继续联系或获取材料；④是否继续保留请求；
⑤是否终止请求。均 pending 经主聊汇总。
执行者只登记不替所有者终止/授权/扩大范围/
放弃证据；无明确决定保持冻结。

## 恢复条件（四项全满足才恢复对应请求）
①外部责任方明确或有可核验提供主体；
②合法响应渠道明确且可访问；③获取行为
获所需授权；④证据需求与原始未决项明确
对应。当前四项均 0。恢复后仅定向接收与
核验，不恢复无边界扫描。

## 历史审计保全
`duplicate_rows=0` 仅限登记文本层；证明—实体
确认映射 0，证明 1/实体登记 1 不折算；DEP-09
直接 1 有条件确认、未确认 2 不升级不排除
不扩围。审计 CLOSED_WITH_UNRESOLVED_ITEMS、
证据路径 OBJECT_SIDE_ONLY、CROSS_BOOT OPEN。
冻结不标记已解决/已排除/不存在。

## 统计与状态保全
原始交接 0/3/3/2/0 分母 8、依赖 2/2·4/4·3/3·
4/4 合计 13、朴素合并 21 不采用；确认重复 5、
未决 3，分析 16，区间 13–16 条件性下限，核对
四式全 True，总体率 `NOT_DEFINED`。CROSS_BOOT
OPEN+BLOCKED，B/C NOT_READY，R1–R7 冻结
REGISTERED 7/7 其余均 0。源 md5 与 B147
一致（B129/130/131/133/135），B147 设计
md5 已登记。
