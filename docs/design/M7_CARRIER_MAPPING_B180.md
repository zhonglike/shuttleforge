# M7 切片→载体映射矩阵 B180

B180（GPT B179 PASS WITH CONDITIONS 批准）：两未解析名额证据可达性审计——B179-SCOPE-UNRESOLVED-01/02 均 UNRESOLVED，最早记录仅 B176 propagation_audit 范围文字+计数 60/144、无文件清单，git B176→HEAD docs 重命名/删除均 NONE、manifest grep 仅 scope 行、零提及池 581 文件候选对 168490 不唯一，证据缺口=B176 清单从未落仓，FILE_SCOPE NOT_VERIFIED 不闭环；三 INCONCLUSIVE 独立登记均维持 INCONCLUSIVE（STATE+TASK_QUEUE/project_state 候选/纯计数误报，替代测试零提及池枚举已执行）；58 针对性抽查 10 对象异常 0；双向防回归七输入 7/7、守卫复跑 28/28；144 索引来源映射 58 文件重复 0；两错误 CORRECTED 防回归 0；ORIGINAL 0/3、IDENTITY_VERIFIED 11/11、CONTINUITY NOT_VERIFIED、REFUTED_DIRECT gap 101.110077781s、birth span 0.716ms。以下为 B179 版内容保全，计数不变。
B179（GPT B178 PASS WITH CONDITIONS 批准）：两未解析名额独立追溯——B179-SCOPE-UNRESOLVED-01/02 均 UNRESOLVED（B176 无文件清单、路径/标识/校验均无证据，零提及纳入/纯计数误报/重复基线不可区分），FILE_SCOPE NOT_VERIFIED 不闭环；双向映射 58/58 当前可追溯、基线去向 58 映射+2 UNRESOLVED、异常一多/多一/无来源/文件名匹配均 0；154/65 为假设下提及/文件总数非独立假设计数（REFUTED 4/INCONCLUSIVE 3/NOT_TESTED 1/NOT_VERIFIED 1）；144 索引重复 0 未映射 0（命名 58 内）；守卫 28/28（B178 25 案复跑+3 边界，60/58 与缺一负向拒绝）；两错误 CORRECTED 防回归无回归；ORIGINAL 0/3、IDENTITY_VERIFIED 11/11、CONTINUITY NOT_VERIFIED、REFUTED_DIRECT gap 101.110077781s、birth span 0.716ms。以下为 B178 版内容保全，计数不变。
B178（GPT B177 PASS WITH CONDITIONS 批准）：58/60 范围差异追溯——命名范围 58 文件逐项可追溯、144 提及复现、2 名额 UNRESOLVED（零提及纳入与纯计数误报不可区分，B176 无文件清单），FILE_SCOPE NOT_VERIFIED 不强行改写 60；两同源错误 CORRECTED 保留、守卫复核 25/25（B177 22 案+范围负向 60/58 拒绝）；ORIGINAL 0/3、IDENTITY_VERIFIED 11/11、CONTINUITY NOT_VERIFIED、REFUTED_DIRECT gap 101.110077781s、birth span 0.716ms。以下为 B177 版内容保全，计数不变。
五层区分：切片已交付 / 载体功能已实现 / 载体证据已覆盖 / 载体已正式验收 / 载体已正式 DELIVERED。前四层逐行登记，第五层四载体全 NO（09/10 不可豁免）。B156–B177 正/逆序组合运行证据（包 b177-3fe84d9），静态链接≠完整运行时兼容，范围限默认关卡/软件 CPU。逐载体门禁缺口见 M7_CARRIER_GATE_MATRIX_B177.md。

| 切片 ID | 载体 ID | 对应功能 | 证据 | 实际测试范围 | 未覆盖能力 | 映射状态 |
|---|---|---|---|---|---|---|
| WF-M7-SLICE-RACING-001 | racing | 车辆物理步进/调校/存档 | B149–B151，B156–B177 合并运行 speed=27.579，dt=0 拒绝隔离 bad=0 | 默认调校 240 步、失败具名拒绝、仓库外独立+正逆序组合运行 | 渲染/音频/真 GPU/逐类 Win32/正式资产 | 切片 DELIVERED；载体五闭环 VERIFIED（Q6）；载体 DELIVERED NO |
| WF-M7-SLICE-PLATFORMER2D-001 | platformer_2d | 2D 平台会话/关卡编辑/存档 | B152/B153，B156–B177 won steps=251 hash 与签收一致，move=2 拒绝隔离 | 默认关卡通关、坏关卡/坏编辑/坏存档拒绝、正逆序组合运行 | 同上 | 切片 DELIVERED；载体 VERIFIED（batch10）；载体 DELIVERED NO |
| WF-M7-SLICE-FULL3D-001 | full_3d | 全 3D 场景会话/信标收集/存档 | B154，B156–B177 won steps=291 collected=3/3 hash 一致 | 默认关卡通关、move/look 超限等拒绝、正逆序组合运行 | 渲染质量/音频/网络/真 GPU/资产 | 切片 DELIVERED；载体 VERIFIED（batch12）；载体 DELIVERED NO |
| WF-M7-SLICE-ARPG-001 | arpg | ARPG 会话/敌人 AI/任务/存档（+rpg+logic） | B155，B156–B177 won steps=170 kills=3 hash 一致 | 默认关卡清任务、坏敌人/坏编辑/坏存档拒绝、正逆序组合运行 | 渲染/音频/网络/真 GPU/资产 | 切片 DELIVERED；载体 VERIFIED（batch11）；载体 DELIVERED NO |

映射为 1:1（每切片对应单一载体核心会话），无跨载体证据借用；共享底座仅 result.h/result.cpp（B155–B177 哈希一致）。gal_vn/fps_tps/rts_td 逻辑层 VERIFIED 无切片，不在本矩阵升格。七设计模板与载体正交（皮肤/设计层）；七模板单元已单元级 DELIVERED 7/7（GPT B157–B163 PASS），均不折算载体四态，七模板整体 VERIFIED/DELIVERED 仍 0/7。
