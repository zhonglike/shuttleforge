# READY_PARTIAL 四载体缺项矩阵 B150
| 项 | racing | full_3d | platformer_2d | arpg |
|---|---|---|---|---|
| 干净目录独立构建/运行 | B150 独立单元 exit0 steps=240 speed=27.579 diff=0 | B149 exit0 入口链接级保全 | B149 exit0 入口链接级保全 | B149 exit0 入口链接级保全 |
| 失败路径 | B150 dt/油门/转向/坏调校具名拒绝 PASS | 未逐类 | 未逐类 | 未逐类 |
| 篡改/缺失负向 | B150 checksum FAILED exit1、缺 racing.cpp 编译 exit1 | 同包树 verify | 同包树 verify | 同包树 verify |
| 正式资产加载解析 | BLOCKED 样本PENDING | BLOCKED | BLOCKED | BLOCKED |
| 资源生命周期 | PARTIAL 原生配对50/50合成PASS,真实资产未验 | PARTIAL | PARTIAL | PARTIAL |
| 音频真实输出 | NOT VERIFIED 证据0 | NOT VERIFIED | NOT VERIFIED | NOT VERIFIED |
| 09 真实GPU | BLOCKED 待授权 | BLOCKED | BLOCKED | BLOCKED |
| 逐类 Win32 | NOT VERIFIED | NOT VERIFIED | NOT VERIFIED | NOT VERIFIED |
| 交付包依赖闭包 | PARTIAL b150 verify OK 10/4 + 独立单元13文件 | PARTIAL 10/4 | PARTIAL 12/6 | PARTIAL 14/8 |
| 原始门槛满足 | 否 DELIVERED 0/4 | 否 | 否 | 否 |
切片 WF-M7-SLICE-RACING-001 独立交付单元验收通过，申请切片级验收；09/10 不可豁免，不升格载体 DELIVERED。READY_PARTIAL 不等于 VERIFIED/DELIVERED。
