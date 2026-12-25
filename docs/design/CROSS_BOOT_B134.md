# CROSS_BOOT B134：依赖统计口径裁决准备

GPT 裁决 B133 PARTIAL PASS 批准 B134。零删除，只读，
不提权、不装服务、不改启动/ICD、不真实重启、不自行
外发。客体重复调查停止保全：单次只读探针保全
22:50:40Z exit0，同 boot 7bc7da80，Loader
2/1/1/-9，hook_runs_this_boot=0。来源 md5 见
evidence/m7_batch134/caliber_audit.log。

## 交接 8 项 0/3/3/2/0 逐类别口径表（B130 原始登记）
对象=外部证据交接项（证据项为单位）；时间范围=
B130 登记时点快照（boot 7bc7da80，2026-12-16
22:23:09Z 探针后）；证据来源=CROSS_BOOT_B130.md
逐项表 + B123–B130 探针/stat；排除=依赖清单独有项
（DEP-01/02/06/11/13）不在本分母；可比性=仅与同
清单同定义快照可比，跨清单不可比（见下）。

| 类别 | 分子 | 分母 | 对象（逐项） | 未定义/不可达处理 |
|---|---|---|---|---|
| AVAILABLE | 0 | 8 | 无（客体内无可交接外部证据） | 0 为实测零，非未定义 |
| MISSING | 3 | 8 | #1 写入记录、#5 持久层证明、#6 镜像预装保证 | 应有而无，不计满足 |
| NOT_ACCESSIBLE | 3 | 8 | #2 触发机制、#3 启动控制者、#4 宿主初始化 | 客体内无接口，不计满足、不推断内容 |
| OWNER_AUTHORIZATION_REQUIRED | 2 | 8 | #7 系统级安装、#8 真实重启 | 未授权不产生证据，不计满足 |
| NOT_APPLICABLE | 0 | 8 | 无登记项落入 | 类别已定义、计数为零，不虚构 |

分子为该类别逐项核对成立项数，分母为清单总项数 8，
五类互斥完备（0+3+3+2+0=8），清单内无重复计数。

## 依赖 13 项口径（B131 原始登记，对照）
对象=依赖项（DEP-01..13 为单位）；时间范围=B131
规范化时点（同 boot，22:29:35Z 复核后）；证据来源=
CROSS_BOOT_B131.md 结构化表。CONFIRMED_SATISFIED
2/2、UNKNOWN 4/4、NOT_ACCESSIBLE 3/3、OWNER_
AUTHORIZATION_REQUIRED 4/4、UNMET 0、NOT_
APPLICABLE 0。注意此分母为类别内登记项数（2/4/3/4），
与交接表分母（总项数 8）定义不同，数字形似不可比。

## A 类别内部满足率
仅同口径可算：同一清单、同一对象单位、同一时间
快照、同一纳入规则下，类别内比率才有定义。交接表
AVAILABLE 0/8=0% 为「可交接证据占比」，非依赖满足率；
依赖表 CONFIRMED 2 项为唯一计满足项，其类别内
2/2=100% 只是「分类核对成立率」，不得读作满足率
100%。UNKNOWN/NOT_ACCESSIBLE/待授权一律不计满足。
UNMET/NOT_APPLICABLE 登记 0 项，分母为零，比率
未定义（NOT_DEFINED），不写 0% 或 100%。

## B 跨类别总体满足率：不可定义（建议裁决）
总体率成立条件：对象、单位、时间范围、纳入规则
四者一致。本案四者皆不一致，逐项证明：
1. 对象不同：交接=证据项，依赖=依赖项；映射仅
   8 项对应，依赖独有 5 项（DEP-01/02 已满足、
   DEP-06 资产、DEP-11 系统写入、DEP-13 GPU），
   交接独有 AVAILABLE/MISSING 分类口径。
2. 单位/分母定义不同：交接分母=总项数 8；依赖
   分母=类别内项数（2/4/3/4），合并需先重定义。
3. 时间范围不同：B130 快照（22:23:09Z）vs B131
   规范化（22:29:35Z），且类边界曾细化（交接#4
   NOT_ACCESSIBLE vs DEP-04 UNKNOWN），同项异类。
4. 纳入规则不同：交接纳入外部证据缺口，依赖纳入
   已满足项与资产/GPU 等非 CROSS_BOOT 依赖。
5. 重复计数：直接合并 8+13=21 中 8 项同源重复，
   分子分母双重计数；去重后 13 项即依赖表本身，
   「总体率」退化为单表比率且仍混入非同类对象。
6. 未定义/不可达：UNKNOWN 4 + NOT_ACCESSIBLE 3
   内容不可达，计入分母会把不可知当未满足、排除
   又抬高比率，两种处理均无裁决依据。
结论建议 GPT 裁决：`OVERALL_SATISFACTION_RATE=
NOT_DEFINED`，保留 `COUNT_DEFINITION_UNRESOLVED`
+ `COUNT_PROVENANCE_INCOMPLETE`，双口径并存、逐表
报告，不合成单一满足率。待 GPT 定义裁决后按定义
重算并保留旧口径对照，本批不擅自采用任一合并式
（如 2/13、0/8 冒充总体满足率）。

## R1–R7 状态冻结（无新证据）
REGISTERED 7/7、SENT 0、RECEIVED 0、APPROVED 0、
EVIDENCE_PROVIDED 0、REJECTED 0、NO_RESPONSE 0
（无发送记录不标）、NOT_APPLICABLE 0。R1–R4
NOT_ACCESSIBLE（4/7，无宿主渠道，未发送）；R5–R7
所有者保留 REGISTERED，未呈送未授权不执行。
本批不自行外发任何请求。

## 外部入口审查
本批审查范围内无新外部源到达/登记：
`NO_NEW_EXTERNAL_EVIDENCE`。仓库自 B133 后无外部
证据新增文件，R1–R7 无回复记录。客体重复调查
停止保全不变。

## 登记与债务保全
CROSS_BOOT OPEN + `BLOCKED_PENDING_EXTERNAL_
CONTROL_PLANE_EVIDENCE`。B `NOT_READY_BLOCKED_BY_
STARTUP_CONTROL_ACCESS`、C `NOT_READY_BLOCKED_BY_
HOST_INFORMATION` 不升级。方案 A 用户级 manifest
现行唯一跨重启自足路径。DELIVERED 0/4，正式资产
0/4，音频证据 0，09 BLOCKED，逐类 Win32 NOT
VERIFIED。O4 16/48 vs 17/48、噪声 4.41 倍、cpu
+0.56% 未排除、1.01 冻结。Snapshot 7.09ms/
EVIDENCE GAP OPEN。
