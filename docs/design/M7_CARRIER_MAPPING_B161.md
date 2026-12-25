# M7 切片→载体映射矩阵 B161
五层区分：切片已交付 / 载体功能已实现 / 载体证据已覆盖 / 载体已正式验收 / 载体已正式 DELIVERED。前四层逐行登记，第五层四载体全 NO（09/10 不可豁免）。B161 复核正/逆序组合运行证据，静态链接≠完整运行时兼容，范围限默认关卡/软件 CPU。逐载体门禁见 M7_CARRIER_GATE_MATRIX_B161.md。

| 切片 ID | 载体 ID | 对应功能 | 证据 | 实际测试范围 | 未覆盖能力 | 映射状态 |
|---|---|---|---|---|---|---|
| WF-M7-SLICE-RACING-001 | racing | 车辆物理步进/调校/存档 | B149–B151，B156–B161 合并运行 speed=27.579，dt=0 拒绝隔离 bad=0 | 默认调校 240 步、失败具名拒绝、仓库外独立+正逆序组合运行 | 渲染/音频/真 GPU/逐类 Win32/正式资产 | 切片 DELIVERED；载体五闭环 VERIFIED（Q6）；载体 DELIVERED NO |
| WF-M7-SLICE-PLATFORMER2D-001 | platformer_2d | 2D 平台会话/关卡编辑/存档 | B152/B153，B156–B161 won steps=251 hash 与签收一致，move=2 拒绝隔离 | 默认关卡通关、坏关卡/坏编辑/坏存档拒绝、正逆序组合运行 | 同上 | 切片 DELIVERED；载体 VERIFIED（batch10）；载体 DELIVERED NO |
| WF-M7-SLICE-FULL3D-001 | full_3d | 全 3D 场景会话/信标收集/存档 | B154，B156–B161 won steps=291 collected=3/3 hash 一致 | 默认关卡通关、move/look 超限等拒绝、正逆序组合运行 | 渲染质量/音频/网络/真 GPU/资产 | 切片 DELIVERED；载体 VERIFIED（batch12）；载体 DELIVERED NO |
| WF-M7-SLICE-ARPG-001 | arpg | ARPG 会话/敌人 AI/任务/存档（+rpg+logic） | B155，B156–B161 won steps=170 kills=3 hash 一致 | 默认关卡清任务、坏敌人/坏编辑/坏存档拒绝、正逆序组合运行 | 渲染/音频/网络/真 GPU/资产 | 切片 DELIVERED；载体 VERIFIED（batch11）；载体 DELIVERED NO |

映射为 1:1（每切片对应单一载体核心会话），无跨载体证据借用；共享底座仅 result.h/result.cpp（B155–B161 哈希一致）。gal_vn/fps_tps/rts_td 逻辑层 VERIFIED 无切片，不在本矩阵升格。七设计模板与载体正交（皮肤/设计层）；Modern/Anime/Sci-Fi/Military 模板单元已单元级 DELIVERED（GPT B157/B158/B159/B160 PASS，Anime 第 17 文件审计 B159 闭环、Sci-Fi 闭包补审 B160 闭环、Military 逐项证据固化 B161）、horror 单元 B161 申请单元级 VERIFIED/ACCEPTED，均不折算载体四态，七模板整体 VERIFIED/DELIVERED 仍 0/7。
