# M7 四载体独立门禁矩阵 B161
GPT B160 任务书要求逐载体独立审查：身份/对应切片/构建门禁/运行门禁/依赖闭包/平台门禁/失败路径/尚缺证据/当前状态。切片或模板单元 DELIVERED 不替代载体验收；09 真硬件与 10 平台/资产/音频不可豁免、不可模拟。结论：无载体满足全部原始门禁，载体 DELIVERED 0/4。

| 门禁 | racing | platformer_2d | full_3d | arpg |
|---|---|---|---|---|
| 载体身份 | racing（Q6 VERIFIED/CLOSED） | platformer_2d（batch10 VERIFIED） | full_3d（batch12 VERIFIED） | arpg（batch11 VERIFIED，+rpg+logic） |
| 对应切片 | WF-M7-SLICE-RACING-001 DELIVERED（B151） | WF-M7-SLICE-PLATFORMER2D-001 DELIVERED（B153） | WF-M7-SLICE-FULL3D-001 DELIVERED（B154） | WF-M7-SLICE-ARPG-001 DELIVERED（B155） |
| 构建门禁 | 包 b161-9745996 build/verify exit0 10/4，仓库外独立构建 exit0 | 同左 12/6 | 同左 10/4 | 同左 14/8 |
| 运行门禁 | 仓库外 speed=27.579 steps=240；正逆序组合运行一致 | won steps=251 hash 一致 | won steps=291 collected=3/3 hash 一致 | won steps=170 kills=3 hash 一致 |
| 依赖闭包 | 4 资源（result+racing）哈希逐项登记，标准库 only | 6 资源（+physics2d） | 4 资源（result+full3d） | 8 资源（+rpg+logic） |
| 失败路径 | dt/throttle/mass 具名拒绝 PASS，篡改/缺失 exit1 | move/坏关卡/坏编辑/坏存档拒绝 PASS，篡改/缺失 exit1 | move/look 超限/坏关卡/坏编辑/坏存档拒绝 PASS，篡改/缺失 exit1 | move 超限/坏敌人/坏编辑/坏存档拒绝 PASS，篡改/缺失 exit1 |
| 平台门禁 09 真 GPU | NOT VERIFIED BLOCKED 待所有者授权（Iris Xe 计划 B97 未执行） | 同左 | 同左 | 同左 |
| 平台门禁 10 资产 | 正式资产 0/4 台账 PENDING，逐类样本缺 | 同左 | 同左 | 同左 |
| 平台门禁 10 音频 | 音频证据 0，miniaudio D6 未准入 | 同左 | 同左 | 同左 |
| 平台门禁 10 逐类 Win32 | NOT VERIFIED（引擎级 Win32 仅 SwiftShader 范围关闭） | 同左 | 同左 | 同左 |
| 尚缺证据 | 09 真硬件基线、逐类正式资产+许可证、真实音频输出、逐类 Win32 可见窗口 | 同左 | 同左 | 同左 |
| 当前状态 | 载体 VERIFIED（五闭环范围）；DELIVERED NO | 同左 | 同左 | 同左 |

解除顺序（任一载体可独立申请，不要求四载体同时通过）：所有者授权 09 真 GPU 测试 → 逐类正式资产到位并过 READY 链 → 音频准入与真实输出证据 → 逐类 Win32 窗口证据 → 逐载体申请 DELIVERED。以上均属保留项/外部依赖，本批不执行不模拟。
