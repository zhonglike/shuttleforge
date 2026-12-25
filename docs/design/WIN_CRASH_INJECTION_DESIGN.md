# TD-M5-008-02 Windows 等价崩溃注入任务设计

状态：**任务设计，待 GPT 评审后实施**（WF-M6-005）。
依据：`docs/reviews/M5_CLOSING_REVIEW.md` §六（TD-M5-008-02
裁决：补建 Windows 等价崩溃注入；完成前 Windows 进程崩溃
old-or-new 语义 NOT VERIFIED；Linux fork/SIGKILL 结果不能
替代 Windows 文件系统/句柄/替换语义验证；断电语义继续
NOT VERIFIED）、`docs/evidence/m5_008p3_notes.md`（S8
方法与节点表）、`apps/save_crash_child/main.cpp`、
`tests/test_physics_persistence_p3.cpp` S8 用例、
`docs/evidence/platform/windows/reports/
win_node_round6_2026-12-10_report.md` §7。
基线：`8294f5a`。范围：Windows 进程崩溃等价注入；
断电语义不在本任务验证范围（TD-M5-008-01 独立，
§9）；macOS 无节点，继续 NOT VERIFIED 携带。

## 1. 现状盘点（真实代码引用）

### 1.1 提交事务与既有注入点

存档提交链（`src/physics/physics_save.cpp` +
`src/world/world_save.cpp`）：逐 chunk 流式写内容文件
（`stream_write_content_named`：64KiB 分片写 `.tmp_<n>`
+ 增量 SHA-256 → `BinaryFileWriter::sync()` → close →
rename 至内容命名 `phys_<cx>_<cz>_<sha8>.wfphys`）→
保留 chunk 校验（重读+SHA-256 复核）→ 描述符表与
物理头文件同法流式写 → 世界 chunk 文件 →
`sync_directory(physics_dir/chunks_dir)` → 单一提交点
`commit_world_save_header`（写 `world.wfsave.json.tmp`
→ sync → close → rename 覆盖 `world.wfsave.json` →
`sync_directory(save_dir)`）→ GC 回收无引用文件
（`collect_unreferenced_save_files`，仅回收 `chunk_`/
`phys_` 前缀文件）。

既有可观测提交点 `PhysicsSaveCommitPoint`
（`include/weftforge/physics/physics_save.h:109-116`）：
`ContentFilesWritten`、`ContentFilesSynced`、
`TempHeaderPersisted`、`HeaderReplaced`、
`DirectoryPersisted`、`OrphanFileCollected`，经
`PhysicsSaveOptions::at_commit_point` 同步回调；
另有 `after_chunk_written`（每 chunk 文件落地后，
writer 线程）。世界侧 `SaveCommitPoint` 三点由
`commit_world_save_header` 的钩子转发映射。

### 1.2 Linux S8 现状

`tests/test_physics_persistence_p3.cpp:404` 用例
`p3 S8 crash injection at every commit node keeps old or
new save`（`[persistence]`，整体 `#if defined(__linux__)`）：
父进程 fork/exec 子进程 `wf_save_crash_child`
（旧档双 chunk 各一落体盒 y=3.0；子进程加载、步进
90 步使盒落地、再存档并在命名节点自杀），断言
`WIFSIGNALED && WTERMSIG == SIGKILL`；父进程重载断言
完整旧档（双盒 y=3.0）或完整新档（双盒 y<1.0）、
永不混合；逐文件复核清单 SHA-256；后续存档成功且
`tmp_leftovers` 为空；`none` 对照干净退出。节点表
（`m5_008p3_notes.md`）：content_write / content_written /
content_synced / temp_header → 旧档；header_replaced /
dir_persisted / gc → 新档。

### 1.3 子进程夹具 Windows 适配现状

`apps/save_crash_child/main.cpp` 已含 `_WIN32` 分支：
`crash_now()` 在 Windows 以
`TerminateProcess(GetCurrentProcess(), 137)` 自杀
（137=128+SIGKILL 约定），`windows.h` 以
WIN32_LEAN_AND_MEAN/NOMINMAX 引入；CMake 无条件构建
`wf_save_crash_child`（`CMakeLists.txt:249-251`）。
round4 曾报该分支 C2065（`win_node_round4…report.md`
修复项 5），round6 Debug+Release 干净构建零警告，
子进程在 Windows 可构建。**缺口不在子进程自杀能力，
在父进程 harness 与节点覆盖**：

1. 父 harness 整体 Linux-only：`run_crash_child` 用
   fork/exec/waitpid（`test_physics_persistence_p3.cpp:
   386-402`），子进程定位用 `readlink("/proc/self/exe")`，
   终止证据用 `WTERMSIG == SIGKILL`。Windows round6
   因此缺 S8 用例（699 vs 701 差 −2 之一，
   round6 报告 §1/§7）。
2. 子进程点位只覆盖既有 6 提交点 + `content_write`
   （首个 chunk 文件落地后），无写前/写中/Flush 后
   替换前/校验中点位（§3 补齐）。
3. 子进程无节点落地证据输出（无 marker/序列报告），
   父进程只能以退出方式推断节点（§4 补齐三层证据）。
4. 无父进程强杀模式（§4.3）。

### 1.4 Windows 文件系统语义现状（与注入相关）

`src/core/filesystem.cpp`：

- `rename_file`（:220）用 `std::filesystem::rename`；
  目标存在时 MSVC STL 实现以 MoveFileEx
  REPLACE_EXISTING 语义替换（实施时须以测试证实，
  §5.2）。生产代码未直调 ReplaceFile/MoveFileEx。
- `BinaryFileWriter::sync()`（:185）：Linux 走
  open+fsync；Windows 仅 `ofstream::flush()`，
  **无 FlushFileBuffers**。`write_atomic_impl` 的
  fsync 与目录 fsync 同为 `#if defined(__linux__)`。
- `sync_directory`（:229）：非 Linux 为 no-op 成功
  （`(void)path`）。WIN-R6-DEFECT-003 已记录：p3
  测试 :1513-1534 断言 `sync_directory` 失败语义
  （真实目录成功、缺失/文件路径失败），Windows
  stub 恒 ok 致隔离 3/3 失败。
- 写后关闭再 rename 的顺序在生产路径成立
  （`stream_write_content_named` 先 sync+close 后
  rename；`commit_world_save_header` 同序），满足
  Windows 不可 rename 已打开文件的约束。
- 临时残留识别：`scan_save_tmp_leftovers`
  （`world_save.cpp:438`）扫描 save/chunks/physics
  三目录的 `.tmp` 后缀与 `.tmp_` 前缀，载入报告
  `tmp_leftovers` 列出、永不采用（既有测试以植入
  `world.wfsave.json.tmp` schema 999 验证）。清理
  现状：GC 只回收 `chunk_`/`phys_` 前缀，**不回收
  临时残留**；残留靠下一次存档同名 temp 覆盖+
  rename 消费（temp_counter 自 0 递增）。若残留
  编号大于后续存档文件数（如 `.tmp_5` 而后续只写
  3 个文件），残留将长期存在（可识别、未清理）。

## 2. 目标与非目标

目标：在 Windows 节点（windows-test-host，交互会话可见窗口，
按既有节点纪律）证明进程崩溃 old-or-new 语义：
任一提交节点崩溃后，存活存档或为完整旧档、或为
完整新档，永不半新半旧；临时残留可识别可清理；
损坏新档被拒绝。关闭 TD-M5-008-02 的 Windows 侧
（关闭仍按 GPT 裁决，本任务产证据包）。

非目标：断电/系统崩溃语义（TD-M5-008-01，§9）；
macOS 语义（无节点，携带）；存档格式变更（零）；
并发双写同一存档目录（引擎存档为单事务/目录，
本设计沿用该假设并明示）。

## 3. 节点覆盖设计（裁决清单 → 实现映射）

裁决 §六要求至少覆盖 11 项。逐项映射到注入点
（新点位以 ★ 标，须新增测试接缝；既有点位引用
§1.1 枚举名）：

| # | 裁决节点 | 注入点 | 存活预期 | 落地签名（§4.2 L3） |
| --- | --- | --- | --- | --- |
| N1 | 临时文件写前终止 | ★ `ContentWritePending`：事务计划完成、writer 线程首个 `stream_write_content_named` 调用前 | 旧档 | 目录与旧档逐文件一致；无 `.tmp_*` |
| N2 | 写入中途终止 | ★ `ContentWriteInProgress`：首个内容文件首个 64KiB 分片 `write()` 返回后（hasher 已更新该分片） | 旧档 | `.tmp_0` 存在（大小 ≤ 首分片，流缓冲未刷部分可为 0 长）；最终内容文件不存在；头仍旧 |
| N3 | Flush 后替换前终止 | ★ `ContentFileFlushed`：首个内容文件 sync+close 完成、rename 前（`stream_write_content_named` 内） | 旧档 | `.tmp_0` 完整大小（= 序列化字节数）；内容命名最终文件不存在；头仍旧 |
| N4 | ReplaceFile/MoveFileEx 替换中途终止 | 头替换以 `TempHeaderPersisted`（替换前）与 `HeaderReplaced`（替换后）双侧夹逼 + 读者竞态测试（§5.2）；内容文件替换以 N3 与 `after_chunk_written` 夹逼 | 旧或新（夹逼两侧分别为旧/新） | 读者竞态：并发读者只见完整旧头或完整新头，永不见缺失/撕裂头 |
| N5 | 替换后目录同步前终止 | `HeaderReplaced`（既有） | 新档 | 头已解析为新清单（physics_file 为新内容名且 SHA 匹配）；`.tmp` 头文件不存在 |
| N6 | 校验写入中途终止 | ★ `KeptChunkValidated`：保留 chunk 校验循环（重读+SHA-256 复核）首个保留 chunk 校验通过后；场景变体见下 | 旧档 | 内容文件已落地（新内容名存在）；头仍旧；无新头引用 |
| N7 | TerminateProcess 强制终止 | 父进程强杀模式（§4.3），在 N2/N5/gc 三代表点执行 | 同对应节点 | marker 序列止于目标点 + 退出码 137（父设定）+ 对应签名 |
| N8 | 崩溃后重启加载 | 父进程 `load_combined`（新 PhysicsWorld）+ 新鲜进程加载臂（子进程 `load_only` 模式打印 old/new 分类后退出 0） | 旧或新完整加载 | 加载成功；分类与节点预期一致 |
| N9 | 旧档完整、新档完整、不得半新半旧 | 全部节点共用断言组（§6） | — | 双盒一致旧（y=3.0±1e-9）或一致新（y<1.0）；`is_old != is_new`；清单逐文件 SHA-256 复核 |
| N10 | 临时残留可识别可清理 | N2/N3/temp_header 节点后断言 `tmp_leftovers` 识别；清理断言见 §5.4 | — | 残留被列出且未被采用（加载分类不受影响）；后续存档后残留清空（含植入 `.tmp_99` 用例） |
| N11 | 损坏新档被拒绝且旧档仍可用 | 两臂拆分（§5.5）：C1 提交前损坏→旧档可用；C2 提交后损坏→整档拒绝 | C1 旧档；C2 拒绝 | C1：头仍旧且旧档完整加载；C2：加载以命名错误整档失败、无部分世界 |

既有点位继续覆盖：`content_written`
（ContentFilesWritten）、`content_synced`
（ContentFilesSynced）、`temp_header`
（TempHeaderPersisted）、`dir_persisted`
（DirectoryPersisted）、`gc`（OrphanFileCollected），
预期与 Linux S8 节点表一致（前三旧、后三新，
temp_header 旧）。

N6 场景变体：校验循环只对未重写的保留 chunk 执行。
子进程以点位隐含场景：`kept_validation` 点位时
只激活 chunk (0,0) 并仅存档 {(0,0)}，chunk (1,0)
以保留路径进入校验循环；其余点位沿用双 chunk
场景。场景变体在子进程内以点位名选择，父 harness
以同一旧档副本驱动。

新接缝的最小实现面（生产代码改动，均为测试接缝
语义、默认不触发时零行为变化）：

- `PhysicsSaveCommitPoint` 增 `ContentWritePending`、
  `ContentWriteInProgress`、`ContentFileFlushed`、
  `KeptChunkValidated` 四值（枚举尾部追加，不改
  既有值序）；
- `ContentWriteInProgress` 在 `stream_write_content_named`
  分片循环内首分片后触发一次（以 FaultState 计数
  保证单次）；`ContentFileFlushed` 在 close 后、
  rename 前触发；`ContentWritePending` 在 writer
  线程首个流式写前触发；`KeptChunkValidated` 在
  保留校验循环每 chunk 通过后触发（子进程首命中
  即崩溃）。
- 接缝回调在 writer 线程触发时，子进程自杀
  （TerminateProcess）与 Linux SIGKILL 同理终止
  全进程，不依赖线程协作。

## 4. 崩溃点落地证明（选型与理由）

裁决要求「必须证明崩溃点真实落在目标提交节点」。
采用三层证据，缺一不可：

### 4.1 选型

主模式：**确定性钩子 + 子进程自终止**（既有
`crash_now()` Windows 分支）。理由：节点精确可复现、
与 Linux S8 同构（同钩子、同节点名、同断言组），
跨平台证据可比对；自终止不跑 atexit/静态析构，
与真实崩溃的句柄关闭语义一致（OS 关闭句柄、
流缓冲丢失）。

副模式：**父进程 TerminateProcess 强杀**（N7）。
理由：自终止证明「进程在该点死亡」的后果，父强杀
额外证明「外部强杀（任务管理器/系统终止类）」的
句柄与缓冲语义；两者在 Windows 上同为
TerminateProcess 路径，差异仅在发起方与时序，
故副模式只跑代表点（N2 打开句柄中、N5 替换后、
gc 回收中），不全矩阵重复。

拒绝：文件系统拦截（过滤驱动/Detours 类）——
节点证明力弱于钩子+签名、维护成本高、且拦截层
本身改变被测语义；无 marker 的时序竞态强杀——
节点落点不可证，只可作压力臂（§5.2 可选），
不作主证据。

### 4.2 三层证据

- **L1 退出证据**：自终止退出码 137（子进程干净
  路径为 0/2/3/4，137 唯一标识注入崩溃）；父强杀
  由父进程以 137 调用 TerminateProcess 并以
  `GetExitCodeProcess` 核验。退出码不符即用例
  失败（区分注入崩溃与子进程自身失败：子进程
  加载失败 exit 3、存档失败 exit 4 均判用例
  基础设施失败、整例重跑并记录，不得计入节点
  证据）。
- **L2 序列证据（marker）**：子进程在每个提交点
  钩子内向存档目录**外**的 marker 文件（父 harness
  以 argv 传入路径）追加一行点位名并
  FlushFileBuffers；自终止前 marker 已含目标点；
  父强杀模式下子进程在目标点写 marker 后阻塞
  （Sleep 循环），父进程轮询 marker（超时判失败）
  后强杀。父进程断言 marker 序列恰止于目标点、
  前驱点齐全且有序、无后继点。marker 置于存档
  目录外，避免污染 `tmp_leftovers` 扫描。
- **L3 文件系统签名证据**：父进程在加载前按 §3
  表逐节点断言磁盘签名（临时文件存在/大小、头
  解析为旧/新清单、内容文件存在性、清单 SHA
  匹配）。签名是节点落点的实物证据，marker 为
  佐证；两者不一致即用例失败并保留现场目录
  供归因。

### 4.3 父进程强杀模式细节

子进程 argv 增 `<mode>`（`self`|`parent`）与
`<marker_path>`。`parent` 模式：钩子命中目标点时
写 marker 后进入 `Sleep(50)` 循环（不刷任何存档
流、不关句柄——保持崩溃时句柄状态真实）；父进程
以 `CreateProcessW` 启动、轮询 marker 出现目标行
（上限 30s）、`TerminateProcess(child, 137)`、
`WaitForSingleObject` 后核验退出码。Windows 父
harness 以 `GetModuleFileNameW` 定位同目录
`wf_save_crash_child.exe`，替代 `/proc/self/exe`。

## 5. 与 Linux S8 的对应关系与 Windows 差异处置

### 5.1 对应关系

节点名、旧档场景（双盒 y=3.0→落地）、old/new
分类断言、清单 SHA 复核、后续存档+`tmp_leftovers`
为空断言、`none` 对照，全部与 Linux S8 共用同一
断言组；平台差异只在进程启动/终止证据层
（fork/exec+WTERMSIG ↔ CreateProcess+退出码 137）
与子进程定位。Linux S8 保持不变并作为回归门
（新接缝不得改变 Linux 节点行为）。

### 5.2 替换语义（N4）

进程崩溃下 rename 的原子性：MoveFileEx
REPLACE_EXISTING 在 NTFS 上为元数据日志操作，
进程在 syscall 中途被终止时操作或完成或未发生，
目录项不指向撕裂文件；进程内钩子无法落在
syscall 内部。覆盖方式：双侧夹逼（N3/temp_header
与 after_chunk_written/HeaderReplaced）证明替换前
旧、替换后新；读者竞态测试（子进程循环存档、
父进程并发反复读头并校验 JSON 可解析+清单 SHA
自洽，任一读到缺失/撕裂头即失败）证明替换窗口
内读者只见完整旧或完整新；NTFS 日志论证写入
证据包并标注其适用边界（同卷、NTFS；跨卷
MOVEFILE_COPY_ALLOWED 不在本路径——temp 与目标
同目录同卷由构造保证）。若 GPT 要求字面「syscall
中途强杀」，以时序竞态压力臂补充：父进程在子进程
存档期间随机时刻强杀 ≥200 次，逐次断言 old-or-new，
以统计覆盖报告（不宣称节点精确）——列为待裁决
可选臂（§8 Q-W2）。

生产侧建议（与 DEFECT-003 联动，单独评审）：
`rename_file` Windows 分支改直调
`MoveFileExW(MOVEFILE_REPLACE_EXISTING |
MOVEFILE_WRITE_THROUGH)`，使替换语义可审计、不
依赖 STL 实现细节；WRITE_THROUGH 同时强化
TD-M5-008-01 的耐久链（不因此宣称断电已验）。

### 5.3 同步语义（Flush 与目录同步）

进程崩溃语义不依赖 FlushFileBuffers（OS 页缓存
在进程死亡后存续），但裁决节点 N3「Flush 后」
在当前 Windows 代码下只有流 flush、无
FlushFileBuffers，节点将名不副实。前置生产改动
（本任务内，单独提交+单独测试）：

- `BinaryFileWriter::sync()` Windows 分支：flush
  后以 `_get_osfhandle`/`CreateFile` 等价路径对
  文件句柄 `FlushFileBuffers`，失败映射 IoError
  命名错误；`write_atomic_impl` 同步补齐。
- `sync_directory` Windows 分支：以
  `CreateFileW(FILE_FLAG_BACKUP_SEMANTICS)` 打开
  目录句柄并 FlushFileBuffers；打开失败（路径
  缺失/非目录）映射 IoError，使 p3 :1513-1534
  的失败语义断言在 Windows 可等价成立（关闭
  WIN-R6-DEFECT-003 的 Windows 侧）；FlushFileBuffers
  对目录句柄返回 ERROR_INVALID_FUNCTION 的文件
  系统（如 FAT）映射为 ok 并在接口契约注释明示。
  此映射是否可接受列待裁决（§8 Q-W3）。
- 上述改动后 `DirectoryPersisted` 节点在 Windows
  具有真实同步语义；改动前该节点只证明提交
  顺序。证据包须声明所测构建含此改动。

### 5.4 临时残留清理（N10）

识别：既有 `scan_save_tmp_leftovers` 已覆盖
（§1.4）。清理缺口：GC 不回收临时残留、靠同名
复用消费。生产侧建议：`collect_unreferenced_save_files`
增回收 `.tmp` 后缀与 `.tmp_` 前缀文件（临时名
永不被头引用；在单事务/目录假设下，GC 执行时
无并发存档写临时文件，回收安全）。测试：植入
`.tmp_99` 与 `world.wfsave.json.tmp`（schema 999）
→ 加载报告识别且加载成功（旧档）→ 后续存档 →
`tmp_leftovers` 为空。改动与测试同批，Linux
同路径受益、S8 回归复跑。

### 5.5 损坏新档（N11）两臂

- **C1 提交前损坏**：以既有
  `PhysicsSaveFaultInjection::corrupt_next_written_file`
  或崩溃于 N3 后翻转 `.tmp_0` 一字节 → 头仍旧 →
  旧档完整加载、分类为旧。证明损坏的新内容
  未被提交采用。
- **C2 提交后损坏**：崩溃于 N5（新档存活）后翻转
  新 physics 文件一字节 → 加载整档拒绝（清单
  SHA-256 防线，命名错误）、无部分世界（与
  E2E-07 篡改臂同口径）。
- 「旧档仍可用」的边界明示：提交后旧头已被
  rename 覆盖，生产无旧头备份，C2 下旧档不可
  经头恢复（旧内容文件在 GC 前仍在盘但无清单
  引用）。若裁决意指提交后损坏亦可恢复旧档，
  须另行设计头备份协议（如 ReplaceFile 备份
  文件+恢复策略）——列待裁决（§8 Q-W1），本任务
  按 C1/C2 口径实施并在证据包明示边界。

### 5.6 句柄与环境差异

- 父 harness 在启动子进程前关闭一切指向用例
  目录的流（目录复制以 `std::filesystem::copy`
  完成并作用域结束），避免父句柄阻碍子进程
  rename/delete（Windows 共享模式）。
- 节点机杀毒/索引瞬态锁可致 rename 返回
  ERROR_ACCESS_DENIED：子进程以 exit 4 区分；
  harness 对 exit 4 用例以新副本重试一次并记录，
  两次皆 exit 4 判环境失败（不计节点证据、不
  静默跳过）。生产 rename 重试策略不在本任务
  范围，如证据显示真实用户场景风险另行立项。
- 路径：用例目录用短路径（`make_temp_directory`
  既有），避免 MAX_PATH 与长路径策略差异；
  子进程路径以宽字符 API 传递。

## 6. 验收门

1. **节点矩阵门**：N1–N11 全部节点（自终止模式）
   + N2/N5/gc 父强杀模式 + 既有五点位 + `none`
   对照，在 windows-test-host 交互会话 Debug 与 Release
   各全过；每节点 L1/L2/L3 三层证据齐全。
2. **完整性门**：每节点加载分类与预期一致、
   `is_old != is_new`、清单逐文件 SHA-256 复核
   通过、后续存档成功、新鲜进程加载臂分类一致。
3. **残留门**：N10 识别与清理断言过（含植入
   `.tmp_99`）；GC 后被头引用文件无一误删
   （清单复核证明）。
4. **损坏门**：C1 旧档可用、C2 整档拒绝过。
5. **同步语义门**：`sync_directory` Windows 等价
   失败语义测试过（真实目录 ok、缺失路径失败、
   文件路径失败）；同步失败时旧档不被破坏
   （以只读目录注入 sync 失败、断言存档以命名
   错误中止且旧档可加载）；错误码映射统一
   持久化错误类型（DEFECT-003 验收口径）。
6. **回归门**：Linux S8 与 [persistence] 全绿
   （新接缝零行为变化）；Windows [persistence]
   用例数与 Linux 差仅剩 E2E-09（S8 Windows 版
   落地后 699→700 口径在证据包逐项对账）；
   干净构建零警告。
7. **证据门**：证据包含环境/工具链/产物哈希/
   全量日志/逐节点签名记录（既有 Windows 节点
   纪律）；产物与证据拷回本 VM 保存，windows-test-host
   工作目录按既有纪律清理；报告明示断电与
   macOS 仍 NOT VERIFIED。

关闭口径：七门全过后 TD-M5-008-02 Windows 侧
申请关闭（GPT 裁决）；macOS 侧继续 OPEN 携带，
债务表述拆分 Windows/macOS 两行，不得以
Windows 证据宣称 macOS。

## 7. 实施顺序

1. 生产前置（§5.3 同步语义、§5.4 GC 残留回收、
   §5.2 rename 直调建议）逐项单独提交+Linux
   回归，顺序在注入用例之前（节点语义先真实）。
2. 测试接缝四新点位 + 子进程 marker/parent 模式
   + Windows 父 harness（`#if defined(_WIN32)`
   分支与 Linux 共用断言组，平台层隔离在
   run_crash_child 等价函数内）。
3. Linux 全量回归（S8 旧节点行为不变、新节点
   在 Linux 同跑以验证接缝）→ windows-test-host 节点轮
   Debug+Release → 证据包 → GPT 关闭评审。

## 8. 待裁决事项

| # | 事项 | 建议 |
| --- | --- | --- |
| Q-W1 | N11「旧档仍可用」是否含提交后损坏恢复旧档（须头备份协议） | 本任务按 C1/C2 口径；头备份另行设计评审，不在本任务内加协议 |
| Q-W2 | N4 是否要求字面 syscall 中途强杀（时序竞态压力臂） | 夹逼+读者竞态为主证据；压力臂可选补充，统计口径报告 |
| Q-W3 | `sync_directory` Windows 对 ERROR_INVALID_FUNCTION 映射 ok 是否可接受 | 接受并明示契约（FAT 类文件系统无目录 flush 语义）；其余失败一律 IoError |
| Q-W4 | `rename_file` 改直调 MoveFileExW+WRITE_THROUGH 是否纳入本任务 | 纳入（语义可审计）；单独提交、单独测试，不与注入用例同批 |

## 9. 断电语义边界（TD-M5-008-01）

本任务全部注入均为进程级终止（自终止/父强杀），
OS 页缓存与文件系统日志在进程死亡后存续，故
结论只证明**进程崩溃** old-or-new。真断电（页缓存
丢失、写重排、设备缓存）不在本任务验证范围：
`FlushFileBuffers`/`WRITE_THROUGH` 的加入强化
耐久链论证，但不构成断电证据；断电安全继续
NOT VERIFIED，归 TD-M5-008-01 以真实硬件断电
测试关闭。任何报告不得以本任务结果宣称断电
安全。
