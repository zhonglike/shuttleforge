# CROSS_BOOT B147 — 外部证据等待状态复核与调查冻结

GPT 裁决 B146 PASS WITH CONDITIONS 批准 B147
轻量维护。基线 f089ef9。只读不提权、不装服务、
不改启动/ICD、不真实重启、不自行外发、不恢复
客体扫描。探针 23:50:33Z exit0，同 boot
7bc7da80，Loader 2/1/1/-9，hook 0。同 boot
在位不等于跨 boot 持久性。
`HOLD_NO_NEW_EVIDENCE`。

## 三项请求状态复核（逐项独立）
- REQ-EXT-01 ↔ DUP-01：ID 一致；正式回应无，
  部分/拒绝/无法/失效均 0；请求仍有效；无可
  核验期限；状态 PENDING_EXTERNAL+
  IDENTITY_UNRESOLVED。
- REQ-EXT-02 ↔ DUP-05：ID 一致；正式回应无，
  部分/拒绝/无法/失效均 0；请求仍有效；无可
  核验期限；状态 PENDING_EXTERNAL+
  IDENTITY_UNRESOLVED。
- REQ-EXT-03 ↔ DUP-06：ID 一致；正式回应无，
  部分/拒绝/无法/失效均 0；请求仍有效；无可
  核验期限；状态 PENDING_EXTERNAL+
  IDENTITY_UNRESOLVED。
计数 PENDING_EXTERNAL=3、AVAILABLE=0、
EXTERNAL_RESPONSE_PARTIAL=0、EXTERNAL_DECLINED
=0、REQUEST_EXPIRED=0、回应 0、新增证据 0。
无回应不解释为拒绝，不自设超时，不伪造催办。

## 有限渠道检查
只查原指定授权来源：REQ-EXT-01/03 宿主控制
平面 R1/R4 未发送、无响应渠道，渠道信息缺失
登记，GPT 单位/范围裁决未收到；REQ-EXT-02
R4 未发送无渠道、R6 所有者保留未呈送未授权。
不恢复客体扫描、不扩大搜索、不访问未授权
外部系统、不重复整理历史材料。

## 接收规则与冻结
本批无材料到达，接收行使 0 次，
`NO_NEW_EXTERNAL_EVIDENCE`，本批以
`HOLD_NO_NEW_EVIDENCE` 状态保全完成。材料
到达时仍按 B146 规则：保留原件、来源/时间/
标识/哈希、请求对应/身份/来源链、直接/间接/
参考区分、核验后才转 AVAILABLE、部分材料
保持部分接收。

## 范围保全
`duplicate_rows=0` 仅限登记文本层；证明—实体
确认映射 0，证明 1/实体登记 1 不折算；DEP-09
直接 1 有条件确认、未确认 2 不升级不排除
不扩围。审计 CLOSED_WITH_UNRESOLVED_ITEMS、
证据路径 OBJECT_SIDE_ONLY、CROSS_BOOT OPEN。

## 等待价值与所有者决策
三项责任方仍为宿主控制平面（不可达）或
宿主/所有者（R6），均无可核验回应期限；
继续等待价值分别为身份/映射/成员判定。
是否继续等待、重新授权或终止请求属所有者
决策（经主聊汇总），无决定不终止、不扩大
授权、不变更范围。R1–R4 未发送，R5–R7
所有者保留未呈送。

## 统计与状态保全
原始交接 0/3/3/2/0 分母 8、依赖 2/2·4/4·3/3·
4/4 合计 13、朴素合并 21 不采用；确认重复 5、
未决 3，分析 16，区间 13–16 条件性下限，核对
四式全 True，总体率 `NOT_DEFINED`。CROSS_BOOT
OPEN+BLOCKED，B/C NOT_READY，R1–R7 冻结
REGISTERED 7/7 其余均 0。源 md5 与 B146
一致（B129/130/131/133/135），B146 设计
md5 已登记。
