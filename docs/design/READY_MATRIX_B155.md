# READY_PARTIAL 四载体缺项矩阵 B155
| 项 | racing | full_3d | platformer_2d | arpg |
|---|---|---|---|---|
| 干净目录独立构建/运行 | B150 独立单元 exit0，B151 切片级 DELIVERED 签收 | B154 独立单元 exit0，B154 切片级 DELIVERED 签收 | B152 独立单元 exit0，B153 切片级 DELIVERED 签收 | B155 独立单元 exit0 phase=won steps=170 kills=3 diff=0 真实 API |
| 失败路径 | B150 具名拒绝 PASS | B154 具名拒绝 PASS | B152/B153 具名拒绝 PASS | B155 move 超限/坏关卡/坏敌人/坏编辑/坏存档具名拒绝 PASS |
| 篡改/缺失负向 | B150/B151 exit1/12/12 | B154 exit1，13 文件第 13 清单自引用 | B152/B153 exit1，15 文件第 15 清单自引用 | B155 checksum FAILED exit1、缺 arpg.cpp 编译+校验 exit1，17 文件第 17 清单自引用 |
| 正式资产加载解析 | BLOCKED 样本PENDING | BLOCKED | BLOCKED | BLOCKED |
| 资源生命周期 | PARTIAL 原生配对50/50合成PASS,真实资产未验 | PARTIAL | PARTIAL | PARTIAL |
| 音频真实输出 | NOT VERIFIED 证据0 | NOT VERIFIED | NOT VERIFIED | NOT VERIFIED |
| 09 真实GPU | BLOCKED 待授权 | BLOCKED | BLOCKED | BLOCKED |
| 逐类 Win32 | NOT VERIFIED | NOT VERIFIED | NOT VERIFIED | NOT VERIFIED |
| 交付包依赖闭包 | PARTIAL b155 verify OK 10/4 + 切片单元完整性闭包 | PARTIAL 10/4 + 独立单元13文件 checksum12/12 | PARTIAL 12/6 + 独立单元15文件 checksum14/14 | PARTIAL 14/8 + 独立单元17文件 checksum16/16 |
| 原始门槛满足 | 否 DELIVERED 0/4（切片级1项已签收） | 否 DELIVERED 0/4（切片级1项已签收） | 否 DELIVERED 0/4（切片级1项已签收） | 否 DELIVERED 0/4（切片级签收申请中） |
切片 WF-M7-SLICE-ARPG-001 申请切片级 DELIVERED 签收，不升格载体。READY_PARTIAL 不等于 VERIFIED/DELIVERED。
