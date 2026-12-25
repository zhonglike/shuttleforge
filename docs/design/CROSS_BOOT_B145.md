# CROSS_BOOT B145：未决证据可获取性与审计退出条件

GPT 裁决 B144 PASS WITH CONDITIONS 批准 B145。零删除，
只读，不提权、不装服务、不改启动/ICD、不真实重启、
不自行外发。探针 23:45:02Z exit0，同 boot 7bc7da80，
Loader 2/1/1/-9，hook 0。同 boot 在位不等于跨 boot
持久性。`NO_NEW_EXTERNAL_EVIDENCE`。本批不再重复证明
登记文本层结论，判断剩余未决项是否存在合法、可访问、
可复核的补证路径。`duplicate_rows=0` 证据范围仅为
登记文本层（6 行原文去重），不扩大。

## DUPLICATE 未决项证据路径（五态）
源文件 md5 与 B144 一致（evidence_path_audit.log）。
逐项：
- DUP-01（#1 写入记录 B130:29 MISSING ↔ DEP-03
  每 boot 写入保证 B131:63 UNKNOWN）：身份=记录 vs
  保证单位未定义；缺失=R1 写入日志摘录+计数单位
  裁决；证据位置=宿主 provisioning 日志；权限=宿主
  渠道（R1 未发送）；合法路径存在但未行使。状态
  `EVIDENCE_PENDING_EXTERNAL`+`IDENTITY_UNRESOLVED`。
- DUP-05（#5 持久层证明 B130:33 MISSING ↔ DEP-05
  持久层实体 B131:65 UNKNOWN）：身份=证明 vs 实体；
  缺失=证明文件+实体层路径/迁移目标字段；位置=
  宿主持久层说明/迁移承诺；权限=宿主渠道（R4 未
  发送）或所有者授权重启对照（R6 未呈送）。状态
  `EVIDENCE_PENDING_EXTERNAL`+`IDENTITY_UNRESOLVED`。
- DUP-06（#6 镜像预装 B129:97 ↔ DEP-09 宿主配合
  供给 B131:69 NOT_ACCESSIBLE）：身份=DEP-09 范围
  定义缺失；缺失=范围定义文本；位置=宿主供给保证
  文档；权限=宿主渠道（R4 未发送）。状态
  `EVIDENCE_PENDING_EXTERNAL`+`IDENTITY_UNRESOLVED`。
五态计数：EVIDENCE_AVAILABLE 0、PENDING_EXTERNAL 3、
NOT_ACCESSIBLE 0（位置已知但属待外部提供，非已知
位置不可达的独立情形）、IDENTITY_UNRESOLVED 3
（与 PENDING 同 3 项重叠，不相加）、
NO_VALID_PATH_IDENTIFIED 0——合法路径 R1/R4/R6
存在但未发送/未授权，故不声称无合法路径，更不
写成事实不存在、不视为审计关闭。客体侧路径已
穷尽（OBJECT_SIDE_ONLY），停止无辨识价值扫描。

## 证明—实体三分类补证条件
三分类定义与确认映射 0 保留。每类计数相同：
可识别证明 1、可识别实体 0、确认映射 0、身份
缺失 1、证据不足 1、未完成判断 0。最小补证：
①无身份字段→实体层路径或迁移目标字段；②字段
不可访问→R4 宿主文档只读提供；③证据不足→
证明—实体显式对应声明，或 R6 授权重启前后
md5/路径对照。证明 1、实体登记 1、映射 0 分别
统计不折算，零映射≠零实体。无合法客体侧补证
来源，阻塞原因=宿主侧证据未提供，停止客体扫描。

## DEP-09 三项检查逐项复核
直接 1（#6 预装）有条件确认保全，未确认 2
（DEP-05 upper 迁移、DEP-03 provisioning 保证）。
- 检查 1 重复计数：定义=同对象在直接与未确认
  重复登记；对象=直接 1+DEP-05+DEP-03；预期=
  各独立登记行；实际=各恰 1 行无重叠；结果 0
  含义=登记行内未发现（NOT_FOUND）；再查条件=
  出现新登记行。
- 检查 2 直接/间接混淆：定义=C 类列举被升级为
  直接关系；预期=宿主直接声明文本；实际=仅
  B129:107-108 C 类列举；结果 0 含义=已执行但
  证据不足、未能确认（UNCONFIRMED）；再查条件=
  范围定义文本到达。
- 检查 3 范围扩张：定义=未确认项纳入 DEP-09
  范围；预期=范围定义；实际=定义缺失；结果 0
  含义=纳入决策未执行、被阻塞（NOT_EXECUTED），
  非已排除；再查条件=R4 范围文本。
四区分齐备，不把 0 统一解释为未发现。未确认 2
不升级、不排除、不合并。

## 证据获取决策表与停止条件
| 项 | 来源/责任方 | 状态 | 权限 | 最小补证 | 下一步 |
|---|---|---|---|---|---|
| DUP-01 | 宿主 R1+GPT 单位裁决 | 待外部 | 宿主渠道 | 日志摘录+单位定义 | 等外部 |
| DUP-05 | 宿主 R4 或 R6 重启 | 待外部 | 宿主/所有者 | 路径字段+显式对应 | 等外部 |
| DUP-06 | 宿主 R4 或 GPT 范围裁决 | 待外部 | 宿主渠道 | 范围定义文本 | 等外部 |
停止条件：无新增证据时客体侧扫描停止，不以重复
采样/扫描/重整旧材料制造进展；重开条件=R1/R4
证据到达、GPT 单位/范围裁决、或 R5–R7 所有者
授权。R1–R4 未发送，R5–R7 所有者保留未呈送。
`NO_NEW_EXTERNAL_EVIDENCE`。

## 统计与历史状态保全
原始交接 0/3/3/2/0 分母 8、依赖 2/2·4/4·3/3·4/4
合计 13、朴素合并 21 不采用；确认重复 5、未决 3，
分析 16，区间 13–16 条件性下限，核对四式全
True，总体率 `NOT_DEFINED`。DUPLICATE_AUDIT=
CLOSED_WITH_UNRESOLVED_ITEMS、EVIDENCE_PATH_
EXHAUSTED=OBJECT_SIDE_ONLY、CROSS_BOOT OPEN+
BLOCKED、B/C NOT_READY、R1–R7 冻结 REGISTERED
7/7 其余均 0。Guard VERIFIED（限覆盖）、探针
16/16、条件矩阵 22/22、NOT_LOADED IDENTIFIED。
DELIVERED 0/4，正式资产 0/4，音频 0，09 BLOCKED，
逐类 Win32 NOT VERIFIED。O4 16/48 vs 17/48、
噪声 4.41 倍、cpu +0.56% 未排除、1.01 冻结。
Snapshot 7.09ms/EVIDENCE GAP OPEN。证据路径分类
完成不自动关闭历史债务。
