# Linux 物理设备 FLUSH/FUA 断电测试计划（WF-M6-023）

依据：WF-M6-BATCH6-REVIEW-001（TD-M5-008-01-D 协议层
PASS/CLOSED，对外口径
PROTOCOL_EQUIVALENT_VERIFIED_ON_QEMU_VIRTIO_BLK；物理
设备层 OPEN）。本计划定义关闭物理设备层所需的真实
硬件证据；当前无物理设备可执行，登记阻塞。

## 1. 已有证据与剩余缺口

已有（QEMU virtio-blk + dm-log-writes，第六批）：
245 条目写日志、74 重放点（FLUSH 边界 29 + FUA 边界
35 + 双 mark + final），old 22 / new 20 / reject 28 /
mount-reject 4 / mixed 0；旧/新互斥、单调性、拒绝
路径、回滚谱系、日志完整性均验证。

QEMU 设备模型的边界：virtio-blk flush 转发宿主
fsync；不模拟物理 NVMe/SATA 的 volatile write cache、
FUA 介质语义、设备固件重排、断电瞬时部分扇区写
（torn write）。物理设备层关闭需要真实硬件证据。

## 2. 硬件与环境要求

- 物理机（非虚拟化）Linux，root 可用。
- 目标设备至少一类：NVMe SSD（优先）或 SATA SSD；
  HDD 可作补充。设备须支持 FLUSH 与 FUA（NVMe
  Flush + FUA 写标志；SATA FLUSH CACHE EXT + FUA）。
- 可控断电：智能插座/PDU 远程切断整机电源（非
  优雅关机），或设备级电源切断夹具。
- dm-log-writes 内核模块可用（与 QEMU 轮同一
  harness，`tools/power_loss/`）。
- 目标分区独立（ext4 + xfs 各一轮优先 ext4）。

## 3. 方法

与 QEMU 轮同构，替换设备层：

1. dm-log-writes 挂载目标分区，记录引擎真实保存
   事务（`wf_save_seed` + `wf_save_crash_child`）
   的全部写日志。
2. 重放点枚举：全部 FLUSH 边界 + 全部 FUA 边界 +
   mark 点 + final；每点重放后挂载校验（old/new/
   reject/mixed 分类，清单哈希比对）。
3. **真实断电轮**（QEMU 轮没有的一层）：保存事务
   进行中随机时刻切断整机电源，重启后挂载校验；
   每轮断电点由日志时间戳定位（断电后日志尾部
   截断位置即实际持久化边界）。至少 30 轮断电，
   覆盖内容写阶段与 header rename 邻域。
4. torn-write 检查：断电轮中出现的部分扇区写由
   清单哈希分类捕获（撕裂内容 → mixed 计数，
   预期 0；非零即协议缺陷，停轮修复）。
5. 设备缓存行为记录：`hdparm -W` / NVMe identify
   记录 volatile cache 状态；一轮开启一轮关闭
   （若设备允许）对照。

## 4. 验收门

| 门 | 内容 | 通过标准 |
|---|---|---|
| LP-G1 | dm-log-writes 重放（物理设备） | 全部重放点 mixed = 0；old/new 互斥与单调性成立 |
| LP-G2 | 真实断电 ≥30 轮 | 每轮 ∈ {完整 old, 完整 new, 具名拒绝}，mixed = 0 |
| LP-G3 | FLUSH/FUA 顺序 | 日志边界与协议 fsync 点对齐；无边界暴露未打算持久化的状态 |
| LP-G4 | 拒绝与回滚 | 首次保存未完成断电具名拒绝；old 清单恢复 + 再次保存成功 |
| LP-G5 | 证据完整性 | 日志 SHA-256 客机/宿主一致；断电轮日志尾部截断点可定位 |
| LP-G6 | 双文件系统 | ext4 必过；xfs 同矩阵（资源允许时） |

通过 LP-G1..G5 后，对外口径可升级为
PHYSICAL_POWER_LOSS_VERIFIED（限所测设备类与文件
系统，逐项标注）；未测设备类维持 NOT VERIFIED。

## 5. 当前阻塞登记

- 阻塞：无物理 Linux 设备 + 可控断电环境。VM
  （本机）与 windows-test-host（云虚拟机）均不可执行
  真实断电与物理 FLUSH/FUA 介质语义。
- 解除条件：取得物理机（自有硬件/实验室设备）
  后按 §3 执行；harness 已就绪（QEMU 轮验证过
  工具链），预计执行成本为硬件准备 + 1–2 天轮次。
- 在解除前：TD-M5-008-01-D 物理设备层维持 OPEN，
  对外口径维持 PROTOCOL_EQUIVALENT_VERIFIED_ON_
  QEMU_VIRTIO_BLK，不得写 PHYSICAL_POWER_LOSS_
  VERIFIED。
