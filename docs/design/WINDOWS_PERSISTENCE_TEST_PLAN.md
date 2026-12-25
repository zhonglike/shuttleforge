# Windows 持久化与恢复测试计划（WF-M6-023）

依据：WF-M6-BATCH6-REVIEW-001（TD-M5-008-01-D 物理设备
层 OPEN，Windows/macOS 设备层 NOT VERIFIED）。本计划
定义 Windows 侧持久化证据的取得路径；执行在 windows-test-host
（Windows Server 2025）交互会话，证据拷回 VM 归档。
真实断电在虚拟化节点上不可执行，始终 NOT VERIFIED。

## 1. 现状与缺口

- 引擎保存事务（WFPH v1 + ADR-0006 单原子 header
  提交）在 Linux 已验证：协议层方法 C（扇区前缀枚举）
  + QEMU virtio-blk dm-log-writes 等效环境
  （PROTOCOL_EQUIVALENT_VERIFIED_ON_QEMU_VIRTIO_BLK）。
- Windows 侧已有：进程级崩溃注入（suicide + parent-
  kill，TD-M5-008-02 限定范围 PASS）；文件系统层
  `sync_directory` + `MoveFileExW` 原子替换
  （WIN-R6-DEFECT-003 已修复并 Windows 验证）。
- 缺口：NTFS 语义下 FlushFileBuffers 顺序、原子替换
  在并发读/进程强杀下的 old/new 互斥、目录元数据
  持久化顺序，均未在 Windows 上以保存事务为对象
  系统验证；真实断电 NOT VERIFIED（虚拟化节点无
  物理断电手段）。

## 2. 测试对象与方法

对象：引擎真实保存事务（`wf_save_seed` 种子保存 +
`wf_save_crash_child` 新保存，与 Linux 方法 C 同一
二进制逻辑，Windows 构建）。

方法分层（与 Linux 三层口径对齐）：

| 层 | 方法 | 可执行性 |
|---|---|---|
| W-P1 进程强杀 | 在每个提交节点注入 TerminateProcess（既有 crash child 节点表），重启后校验 old/new 互斥与具名拒绝 | windows-test-host 可执行 |
| W-P2 顺序审计 | 审计保存路径的 FlushFileBuffers 调用点与顺序（内容文件 → header 临时文件 → MoveFileExW(MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH) → 目录句柄 FlushFileBuffers），以代码审计 + 运行时日志双证 | 可执行 |
| W-P3 并发读一致性 | 保存进行中并发打开/读取 header 与内容文件，读者只能看到完整 old 或完整 new（哈希校验），不得看到撕裂内容 | 可执行 |
| W-P4 NTFS 卷影/重放等效 | 无 dm-log-writes 等效物；以 W-P1 节点注入覆盖协议边界，设备写重排由 NTFS 日志保证语义引用（微软文档），标注为引用而非实测 | 部分（引用） |
| W-P5 真实断电 | 物理断电后重启校验 | **不可执行**（云虚拟机无断电控制；NOT VERIFIED 登记） |

## 3. 验收门

| 门 | 内容 | 通过标准 |
|---|---|---|
| WP-G1 | 每个提交节点强杀后重启 | 恢复结果 ∈ {完整 old, 完整 new, 具名拒绝}，mixed = 0；每个在场文件哈希与 old 或 new 清单精确匹配 |
| WP-G2 | 单调性 | 不出现 old-after-new（header rename 边界单调） |
| WP-G3 | 顺序审计 | FlushFileBuffers 调用序列与协议 fsync 点一一对应（日志证据）；无未持久化状态被 rename 暴露 |
| WP-G4 | 并发读 | ≥1000 次并发读样本全部命中完整 old/new 清单，撕裂 = 0 |
| WP-G5 | 拒绝路径 | 首次保存未完成/最终镜像损坏（header 扇区清零演练）具名拒绝，错误码与 Linux 一致 |
| WP-G6 | 回滚谱系 | 强杀后以 old 清单恢复成功，恢复后再次保存成功 |
| WP-G7 | 双配置 | Debug/Release 各完整一轮 WP-G1..G6，日志与产物哈希归档 |

## 4. 执行步骤（windows-test-host）

1. 构建 Debug/Release（与阶段⑥同一构建轮次复用
   产物，绑定同一 Git 提交）。
2. 交互会话运行 crash-child 节点注入矩阵（节点表
   与 Linux 方法 C 相同：内容写、header 临时写、
   rename 前后、目录同步前后）。
3. 每节点：强杀 → 新进程校验（清单哈希比对）→
   记录分类（old/new/reject/mixed）。
4. 并发读压力：保存循环 + 读者进程哈希校验，
   样本数与撕裂计数落盘。
5. 损坏演练：header 首扇区清零 → 具名拒绝记录。
6. 证据归档 `docs/evidence/platform/windows/
   persistence/`（OS/工具链/CMake 参数/产物哈希/
   完整日志），windows-test-host 工作目录清理。

## 5. 声明边界

- 本计划执行后可宣称的上限：Windows 进程强杀恢复
  + NTFS 原子替换语义在保存事务对象上验证
  （WINDOWS_PROCESS_KILL_RECOVERY_VERIFIED）。
- 真实断电、设备写缓存行为（volatile cache）、
  NTFS 日志重放细节：NOT VERIFIED，不得以 W-P1
  结果外推。
- macOS：无节点，NOT VERIFIED 维持。
- 对外口径维持 PROTOCOL_EQUIVALENT_VERIFIED_ON_
  QEMU_VIRTIO_BLK（Linux）+ 本计划结果分开陈述，
  不合并为 PHYSICAL_POWER_LOSS_VERIFIED。

## 6. 阻塞登记

- W-P5 真实断电：阻塞于物理硬件（无可断电的
  Windows 物理机）。解除条件：物理 Windows 设备
  + 可控断电（智能插座/PDU）+ 本计划 WP-G1 矩阵
  以断电替代强杀重跑。
