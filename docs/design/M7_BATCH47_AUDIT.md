# M7 第四十七批次审计

- P0 O4 历史追踪：B44 repeat run2 p3 O4
  1.01386、B45 repeat run1 O4 1.01852
  （loadavg 4.50）正式红保留；B46 o4shape
  越界 0/8（loadavg 约 2.8–3.0）；B47
  o4shape 越界 0/8 ratio_p50
  1.00082–1.00582（loadavg 约 0.74–0.76）、
  paired 0/8。越界随负载出现、P50 调度
  敏感形态一致；门禁未切换、1.01 不变，
  诊断不改判、未复现不消除历史红。
- P0 CTest 复核：本批重跑除 unit/repeat
  外 17/17 全 Passed（22.93s）；unit 与
  repeat 未在本批重跑（B46 组装 19/19
  中断+重跑口径为上一批记录，本批不
  宣称新的 19/19）。
- P1 ICD 用户级适用范围：隔离 HOME 三例
  失败关闭——manifest 缺失 exit 1、损坏
  exit 1、library_path 错误 exit 1；
  有效安装 exit 0 devices=2 RHI OK；
  真实 HOME check-only exit 0。系统
  持久性 OPEN、用户级修复单独登记，
  不自宣称关闭。
- P2 snapshot：idle cpu_max 0.24804、竞争
  cpu_max 0.58871（cpu_over5=0，copy_wall
  max 3.12893），memcpy chunks8 cpu_max
  0.15839、churn 1.58842，双未复现 ≥5；
  债务 OPEN，5ms 不变。O3 RETAIN OLD
  未切换，1.01 不变。
- P3 七载体：[b47] 5/37,526、[b17]
  3/1,594、[streaming]+[capacity] 10/726
  全过；四态 56/56、56/56、0/7、0/7
  不变，本地证据不升格 VERIFIED。
- P4 交付包 b47-9fd6591 build/verify
  exit 0（manifest 哈希入证据）；
  09/10 NOT VERIFIED，DELIVERED 0/4。
- 赶工隔离准入：分支 wf-m8m9m10-rush
  e86ff4b 三原型测试复核 PASS，顺序
  M8→M9→M10 隔离推进、不并主线；
  Windows SSH 认证未通、未在 Windows
  真跑，不假跑；原型 IMPLEMENTED ≠
  VERIFIED，真实 GPU NOT VERIFIED。
- M7 PARTIAL，TEMPLATE DELIVERY GATE
  OPEN；产品代码未改。
