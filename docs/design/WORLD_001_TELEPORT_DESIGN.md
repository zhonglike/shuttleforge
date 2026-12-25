# WF-WORLD-001 / WF-EDITOR-001 — 传送服务与调试小地图接口设计

状态：**IMPLEMENTING（WORLD-001 阶段 B + EDITOR-001 阶段 A 实现中）**。
设计评审已获 GPT PASS WITH ACTIONS（`docs/reviews/WORLD_001_DESIGN_REVIEW.md`，
六项裁定 + 三个锁定细节为绑定条件，落实清单见 §15）。裁决依据：
`docs/reviews/TELEPORT_MINIMAP_VERDICT.md`。所有契约对接点均引用 M4/M5
已落地的真实接口（逐项标注头文件），不虚构不存在的 API。

## 1. 目标与边界

- **WF-WORLD-001 World Teleport Service**：世界运行时服务，把"Actor 从
  A 点到 B 点"做成事务：目标区域流送就绪后才在世界安全边界原子提交；
  失败/取消不改变 Actor 任何状态；加载中心在提交成功后才迁移；事件
  全程可追踪；存档中 Actor 唯一归属。
- **WF-EDITOR-001 Debug Minimap**：编辑器调试工具，俯视显示 500 m
  区块网格与真实流送状态、多加载中心、玩家/选中对象标记；点击地图
  调用正式 Teleport API 并显示传送状态。
- **不在范围**：正式游戏地图（WF-M7-MAP，M7）；物理实现本身（只设计
  适配接口，见 §9）；运行时游戏内调试 HUD（小地图只进编辑器库，
  Shipping 无此代码）。

## 2. 真实接口对接点（M4/M5 现状）

| 需求 | 真实接口（已落地） | 位置 |
|---|---|---|
| 区块状态查询 | `WorldPartition::state(ChunkCoord) -> ChunkState{Unloaded,Loading,Loaded,Unloading,Failed}` | `world/partition.h` |
| 显式加载请求 | `WorldPartition::request_load(ChunkCoord)`（已加载/加载中自动合并） | `world/partition.h` |
| 失败重试 | `WorldPartition::retry_failed()` | `world/partition.h` |
| 加载中心增删改 | `upsert_load_center(LoadCenter)` / `remove_load_center(id)` / `load_centers()`；`LoadCenter{id,kind,position,velocity,radius_m,prediction_seconds,priority,enabled}` | `world/partition.h` |
| 流送驱动 | `WorldPartition::update()`（需求构建+公平准入+完成处理）、`poll_completions()` | `world/partition.h` |
| 需求内省 | `chunk_demanded(coord)`、`chunk_centers(coord)`、`stats()`（含 per-center `CenterStats`） | `world/partition.h` |
| Actor 位置迁移 | `WorldInstance::set_position(id, pos)`（同步更新区块索引）、`find_object(id)`、`destroy_object(id)` | `world/world_instance.h` |
| 脏区块标记 | `WorldInstance::mark_dirty(coord)` / `dirty_chunks()` | `world/world_instance.h` |
| 区块几何 | `chunk_of(pos)`、`chunk_rect_distance(coord,pos)`、`kChunkSizeMeters=500` | `world/world_coord.h` |
| 持久化 | `save_world/save_chunk/load_chunk`；对象按位置归属区块文件（ADR-0006） | `world/world_save.h` |
| 地面高度（落点占位数据源） | `ChunkContent::height_grid`（17×17，31.25 m 间距）经 `chunk_content(coord)` | `world/partition.h` |
| 物理步边界 | `PhysicsWorld::sync_regions(partition)`（注释明示"Call before stepping; never called mid-step"）、`step_once()`、`FixedStepDriver` 绑 Simulation 时钟 | `physics/physics_world.h` |
| 物理体迁移接缝 | `set_body_position(id,pos)`、`body_home_region(id)`、`body_registered_regions(id)`、事件 `drain_events()` | `physics/physics_world.h` |

宿主循环现状（`apps/world/main.cpp`、`apps/game/main.cpp`）：每帧先
`partition.update()` 驱动流送，再由 FixedStepDriver 在 Simulation
时钟步上调用 `step_once()`。传送的提交点定义在此循环的安全边界上
（§5）。

**现状缺口（如实标注）**：`WorldObject` 只有 `position/flags/state`
（`world_instance.h`），世界层没有朝向与速度字段——朝向与速度的权威
在物理/场景层。传送请求携带目标朝向与速度策略，由适配层（§9）在
提交时应用；世界层只负责位置事务与事件，不假装持有朝向/速度。

## 3. 公共类型（骨架已落地部分）

头文件 `include/weftforge/world/teleport.h`（骨架阶段仅类型+纯函数）：

```cpp
enum class TeleportState {
  Requested, PreparingDestination, WaitingForStreaming,
  QueuedForCommit, Completed, Failed, Cancelled
};
enum class TeleportFailReason {
  None, InvalidRequest, ActorNotFound, ActorDestroyed,
  DestinationLoadFailed, Timeout, LandingRejected,
  AdapterRejected, WorldShutDown, Superseded /* reserved */
};
enum class VelocityPolicyKind { PreserveWorldVelocity, ClearVelocity, SetVelocity };
enum class LandingPolicyKind {
  RejectIfUnsafe,      // 落点不安全（含无法判定）→ 拒绝
  FindSafeLanding,     // 在搜索半径内找安全落点，调整须发事件
  CallerAcceptsRisk    // 调用者显式接受重叠风险（记入事件）
};
struct TeleportRequest {
  WorldObjectId actor;
  WorldPosition destination;
  Quat target_orientation;              // 提交后朝向
  VelocityPolicyKind velocity_policy = VelocityPolicyKind::ClearVelocity;
  Vec3 set_velocity{};                  // 仅 SetVelocity 使用
  TeleportFootprint footprint;          // Optional 语义（裁定 6，见 §15）
  double timeout_seconds = 30.0;        // 等待上限（Simulation 秒）
  LandingPolicyKind landing_policy = LandingPolicyKind::RejectIfUnsafe;
  double landing_search_radius_m = 2.0; // FindSafeLanding 搜索半径
  std::string source;                   // 调用来源（minimap/gameplay/...）
};
struct TeleportHandle { std::uint64_t id = 0; /* 0 = invalid */ };
enum class TeleportEventKind {
  Requested, PreparingDestination, WaitingForStreaming,
  DestinationReady, LandingAdjusted, Committed,
  Completed, Failed, Cancelled
};
struct TeleportEvent {
  TeleportEventKind kind;
  TeleportHandle handle;
  WorldObjectId actor;
  WorldPosition from; WorldPosition to;   // to = 实际落点
  TeleportFailReason reason = TeleportFailReason::None;
  std::uint64_t sequence = 0;             // 全局单调，确定性排序
  std::size_t pending_chunks = 0;         // WaitingForStreaming 时
};
```

纯函数（骨架实现 + 单元测试）：

- `bool is_terminal(TeleportState)`；
- `Status apply_transition(TeleportState& state, TeleportState next)` —
  合法转移表（§4），非法转移返回 `InvalidArgument` 且不改状态；
- `Status validate_teleport_request(const TeleportRequest&, const
  TeleportValidationContext&)` — 命名拒绝：Actor 不存在→`NotFound`；
  目标坐标非有限→`InvalidArgument`；footprint<0 或非有限→
  `InvalidArgument`；timeout≤0 或非有限→`InvalidArgument`；
  SetVelocity 且速度非有限→`InvalidArgument`；朝向非单位/非有限→
  `InvalidArgument`；landing_search_radius<0→`InvalidArgument`；
- `Vec3 resolve_velocity(VelocityPolicyKind, Vec3 current, Vec3 set_value)`；
- `std::vector<ChunkCoord> required_chunks(WorldPosition destination,
  double footprint_radius_m)` — 目标区块 + `chunk_rect_distance ≤
  footprint` 的区块（足迹圆与区块矩形的真实相交判定，排序确定）。

## 4. 状态机

```
Requested ──► PreparingDestination ──► WaitingForStreaming ──► QueuedForCommit ──► Completed
    │                │                        │                      │
    └────────────────┴────────────────────────┴──────────────────────┴──► Failed / Cancelled
```

- `Requested`：请求已校验并登记，尚未开始准备目标。
- `PreparingDestination`：计算 `required_chunks`，建立目标保护中心
  （§6），对未就绪区块发 `request_load`。
- `WaitingForStreaming`：每 `update()` 轮询所需区块状态；全部
  `Loaded` → `QueuedForCommit`；区块 `Failed` → 服务级重试（§7）；
  超时 → `Failed(Timeout)`。
- `QueuedForCommit`：目标已就绪，等待下一个世界安全边界执行提交
  事务（§5）。此状态下取消仍合法（尚未提交）。
- `Completed`：提交事务完成，`Committed`+`Completed` 事件已发。
- `Failed` / `Cancelled`：终态，Actor 状态未被触碰（§5 回滚点）。

合法转移表（骨架 `apply_transition` 强制）：

| 从 | 到 |
|---|---|
| Requested | PreparingDestination, Failed, Cancelled |
| PreparingDestination | WaitingForStreaming, QueuedForCommit（目标已全部就绪时直达）, Failed, Cancelled |
| WaitingForStreaming | QueuedForCommit, Failed, Cancelled |
| QueuedForCommit | Completed, WaitingForStreaming（提交复核发现目标区块被卸载时回退重等，§5 第 1 步）, Failed, Cancelled |
| Completed/Failed/Cancelled | （终态，无出边） |

每次状态变化发对应事件；`WaitingForStreaming` 事件携带
`pending_chunks`（未就绪区块数），仅在数量变化时发，避免事件洪水。

## 5. 原子提交与安全边界

**安全边界定义**：宿主循环中 `partition.update()`（及
`poll_completions()`）之后、物理 `sync_regions()`/`step_once()`
之前的一点。传送服务由宿主在该点调用 `TeleportService::update()`；
`QueuedForCommit` 的请求在此执行提交事务。此时流送状态本帧已稳定、
物理步尚未开始，提交对渲染（上一帧快照）与物理（下一歩）都不可见
中间态——这是"原子"的可观测定义：任何消费者要么看到传送前状态，
要么看到传送后状态。

**提交事务（两阶段 prepare/commit，prepare 失败=零副作用中止）**：

1. **复核就绪**：`required_chunks` 全部 `Loaded`（防等待期间被
   卸载）；任一未就绪 → 回到 `WaitingForStreaming`（不失败）。
2. **适配器 prepare**（§9）：物理/落点适配器校验并预备（落点安全
   判定、安全落点搜索、体存在性）；prepare 失败 → `Failed`
   （Actor 未动）。prepare 成功后 commit 按契约不可失败。
3. **目标保护确认**：目标保护中心已在 PreparingDestination 阶段
   建立且其需求覆盖 `required_chunks`（`chunk_demanded` 复核）。
4. **位置提交**：`instance.set_position(actor, landing)`（区块索引
   同步更新）；`mark_dirty(source_chunk)` +
   `mark_dirty(dest_chunk)`。
5. **适配器 commit**：物理体 re-home、接触失效、速度/朝向应用
   （分阶段，§9；无物理时为 NullAdapter 空操作）。
6. **Actor 自有加载中心迁移**：若 Actor 拥有加载中心（如玩家中心），
   此刻才 `upsert_load_center` 把其位置移到落点。
7. **释放目标保护中心**：Actor 自有中心已覆盖目标则释放保护中心；
   Actor 无自有中心时保护中心转为"传送锚点"保留，调用者经
   `release_anchor(handle)` 显式释放（防 Actor 落入无人保护区块
   后被卸载）。
8. **事件**：`Committed`（含实际落点与速度策略）→ `Completed`。

**回滚点**：第 4 步之前任何失败只需释放保护中心（第 7 步的逆操作）
即完全回滚；第 4 步之后按构造不可失败（所有可失败校验都在 1–3 步
完成）。这是原子性机制，不依赖事后补偿。

## 6. 加载中心迁移事务顺序

裁决硬要求"旧中心不得提前失去保护"。机制是**加法而非移动**：

- PreparingDestination 时**新增**一个传送保护中心（专用 ID 段，
  `kind=Generic`，位置=目标，半径覆盖 footprint，`priority` 高于
  普通中心以保证准入不被饿死——但仍受全局预算约束，见 §7 超时）。
- Actor 的源中心在整个等待期**不修改、不删除**；源区域保护不变。
- 提交第 6 步才迁移 Actor 自有中心；第 7 步释放保护中心/转锚点。
- 失败/取消：删除保护中心，源中心从未被动过——旧区从未失去保护。

时序不变式（测试断言）：从 Requested 到 Completed/Failed/Cancelled
的任一时刻，源区块集合始终被源中心需求覆盖（`chunk_demanded`
恒真）；目标区块在提交前已被保护中心需求覆盖。

## 7. 等待、超时、失败与取消

- **驱动方式**：服务不自开线程；宿主每帧调用 `update()`（与
  `partition.update()` 同节拍），服务在其中推进所有活跃请求。
  流送本身已由分区 JobSystem 异步加载。
- **超时**：`timeout_seconds` 以 Simulation 时钟计（暂停时不流逝，
  与 M4 时间语义一致）；到期 → `Failed(Timeout)`，释放保护中心。
- **目标加载失败**：所需区块进入 `Failed` 时，服务调用
  `retry_failed()` 做至多 2 次服务级重试（分区自身已有
  `max_retries`）；仍失败 → `Failed(DestinationLoadFailed)`。
- **预算竞争**：目标加载受 `max_loaded_chunks/max_bytes` 全局预算
  约束；预算不足时请求停留在 Waiting（不抢占、不驱逐源区），靠
  超时兜底。保护中心高优先级只影响准入顺序，不突破预算。
- **取消**：`cancel(handle)` 在任一非终态合法 → `Cancelled`，
  释放保护中心；终态后取消返回 `InvalidArgument`。
- **Actor 等待期销毁**：每次 `update()` 以 `find_object` 复核；
  不存在 → `Cancelled(ActorDestroyed)` 并释放保护。另提供
  `notify_actor_destroyed(id)` 快路径（宿主销毁 Actor 时调用，
  立即终结其活跃请求）。

## 8. 并发规则

- **同一 Actor 单活跃请求**：Actor 已有非终态请求时，新请求以
  `AlreadyExists` 拒绝（错误信息含活跃 handle）。选拒绝而非替换/
  排队的理由：替换会隐式取消旧请求、掩盖其失败原因；排队传送无
  玩法用例且使"目标"语义随时间漂移。小地图连点场景由调用者
  `cancel` 后重发（显式、可追踪）。
- **不同 Actor**：可并行等待；提交在同一安全边界内按 handle 顺序
  串行执行（确定性）。
- **线程模型**：服务 API 仅宿主主线程调用（与 `WorldInstance`
  现状一致；`WorldPartition` 内部自有锁）。事件经
  `drain_events()` 在主线程取走，排序键 `(sequence)` 全局单调。

## 9. 落点安全与物理适配接口（分阶段）

落点安全判定依赖物理（重叠查询在 WF-M5-004 才完整）。本设计明确
分层，**不假装已实现碰撞判定**：

```cpp
struct LandingAssessment {
  bool safe = false;            // 已判定安全
  bool determined = false;      // 是否有判定能力（false=无法判定）
  WorldPosition landing;        // 实际落点（FindSafeLanding 调整后）
  bool adjusted = false;
  std::string detail;           // 判定依据（事件/日志用）
};
class ILandingSafetyProvider {
 public:
  virtual ~ILandingSafetyProvider() = default;
  virtual LandingAssessment assess(const TeleportRequest& request,
                                   const WorldPosition& destination) = 0;
};
```

- `RejectIfUnsafe`：`determined && safe` 才提交；`!determined`
  （无判定能力）同样拒绝——无判定能力时默认拒绝，不静默放行。
- `FindSafeLanding`：在 `landing_search_radius_m` 内搜索安全点
  （确定性搜索顺序：中心→同心环→角度序）；找到则调整落点并发
  `LandingAdjusted` 事件；找不到 → `Failed(LandingRejected)`。
- `CallerAcceptsRisk`：跳过判定直接提交，事件记录
  `detail="caller_accepts_risk"`（调试/编辑器显式选择，游戏逻辑
  默认不得用）。

判定能力分阶段接入：

| 阶段 | Provider 实现 | 能力边界 |
|---|---|---|
| WORLD-001 Phase C | `HeightfieldLandingProvider`：用目标区块 `height_grid` 做地面高度吸附（落点 Y=地面高+Actor 半高占位） | 只判地面高度，**不判物体重叠**；`determined` 仅对"地面存在"成立，事件如实标注 `ground_only` |
| WF-M5-004 后 | 物理重叠查询 Provider（Overlap 精确判定） | 完整落点安全判定 |
| WF-M5-006 后 | 角色胶囊重叠+贴地重建 | WEFT BODY 落点语义完整 |

物理适配器（两阶段，与 §5 事务咬合）：

```cpp
struct PreparedTeleport;  // 适配器私有预备状态
class ITeleportPhysicsAdapter {
 public:
  virtual ~ITeleportPhysicsAdapter() = default;
  // 校验+预备；失败=零副作用中止。不得修改物理状态。
  virtual Result<std::unique_ptr<PreparedTeleport>> prepare(
      const TeleportRequest& request, const WorldPosition& landing) = 0;
  // 提交：契约不可失败。位置已由世界层提交后调用。
  virtual void commit(PreparedTeleport& prepared, Vec3 applied_velocity,
                      const Quat& orientation) = 0;
  virtual void abort(PreparedTeleport& prepared) = 0;
};
```

适配点按 M5 阶段落地（每阶段独立测试，未到阶段前用 NullAdapter，
且传送的物理集成在对应阶段关闭前不标 VERIFIED）：

| M5 阶段 | commit 适配内容 |
|---|---|
| 003 | 空间索引移除/插入、AABB 更新、Pair 在新位置重新生成（旧 Pair 不残留） |
| 004 | 旧接触/流形失效；落点重叠精确判定接入 Provider |
| 005 | 提交对齐物理步边界（prepare 在步外、commit 在步边界重协调点）；速度策略应用到刚体 |
| 006 | 角色状态重建：贴地重算、胶囊重座、地面吸附状态重置 |
| 007 | 区域 re-home + 多区注册重建 + 加载中心统一协调（保护中心与物理区域激活联动：目标区域 StaticPending 时等待其 Active） |
| 008 | 持久化最终验收：传送后存档/卸载/重载，物理状态唯一归属 |

CCD 约束：传送是离散跳变，适配器 commit 只按新 AABB 生成 Pair，
不得生成穿越轨迹的扫掠接触；旧接触缓存（warm start 等）在 commit
时整体失效。

## 10. 持久化契约

- 传送不写专有存档格式。提交第 4 步标记源/目标区块 dirty；下一次
  `save_world/save_chunk` 按 ADR-0006 把 Actor 写进目标区块文件、
  源区块重写后不再含该 Actor——唯一归属由 `WorldInstance` 单一
  注册表 + 按位置归属的存档规则保证。
- **未提交的传送不持久化**：等待中存档，Actor 以源位置入档；重载
  后无活跃请求（保护中心是运行时状态）。这是明确语义：存档只记
  已提交的世界状态，与"失败保留原状态"一致。
- 事件不入存档（运行时可观测性）；存档一致性验收在 WF-M5-008
  做最终物理侧确认，世界侧一致性在 WORLD-001 Phase B 即测试。

## 11. Debug Minimap 设计（WF-EDITOR-001）

- **数据来源（真实状态）**：每帧读 `WorldPartition::state()`（可见
  区块集）、`load_centers()`、`chunk_centers()`、`stats()`；
  `WorldInstance::find_object` 取玩家/选中对象位置。颜色映射只由
  `ChunkState` 决定（Loaded/Loading/Unloaded/Failed/Unloading
  五色），**禁止**用距离推测状态。
- **视图变换**：世界 X/Z → 地图像素的仿射变换（中心+缩放），
  平移（拖拽）/缩放（滚轮，以光标为锚）；变换纯函数可测
  （往返误差、锚点不变性）。
- **标记**：加载中心（按 `LoadCenterKind` 区分图标/颜色，含半径
  圈）、玩家 Actor、编辑器选中对象、传送目标点与保护中心。
- **点击传送**：点击像素→世界坐标（Y 取地面高度 Provider 或
  当前玩家 Y，UI 明示）→ 构造 `TeleportRequest{source="minimap"}`
  → `TeleportService::request()`。**禁止**直接 `set_position`；
  代码审计测试断言小地图路径无 `set_position` 调用。
- **状态显示**：活跃传送列表（handle、状态、pending_chunks）、
  失败原因（`TeleportFailReason` 文本化）、取消按钮（走
  `cancel(handle)`）。
- **层归属**：小地图在编辑器库（`weftforge_editor`）实现，绘制进
  编辑器 UI 层；世界层渲染（layered presenter 世界层）不含小地图
  像素——Photo Mode 捕获世界层时天然零 UI 像素（M4 已有零 UI
  像素自动化测试模式，EDITOR-001 Phase D 复用该模式断言）。
  Shipping 不链接编辑器库（M3 构建隔离 + 符号审计已覆盖），调试
  入口不泄漏。HUD/调试地图/编辑器叠加层分别开关：小地图面板有
  独立可见开关，与游戏 HUD 无耦合。

## 12. 任务拆分与阶段交付

### WF-WORLD-001

| 阶段 | 交付 | 门控 |
|---|---|---|
| A（本阶段） | 本设计文档 + 接口骨架（类型/状态机/校验/速度解析/required_chunks 纯函数）+ 单元测试 | 设计评审 |
| B | TeleportService 核心：请求生命周期、保护中心、等待/超时/取消/销毁处理、提交事务（世界层）、事件、锚点；NullPhysicsAdapter；测试 T-01..T-10、T-13、T-14 | 设计评审通过 |
| C | `HeightfieldLandingProvider` + 落点策略三态 + `LandingAdjusted`；测试 T-11、T-12 | B |
| D | 物理适配 003：索引/Pair 更新；传送后与 O(N²) 参考对照零残留 | WF-M5-003 VERIFIED |
| E | 物理适配 004/005/006：接触失效、步边界提交+速度、角色重建；完整落点 Provider | 各自阶段 VERIFIED |
| F | 物理适配 007/008：区域 re-home、持久化最终验收 → WORLD-001 关闭复审 | WF-M5-008 |

### WF-EDITOR-001

| 阶段 | 交付 | 门控 |
|---|---|---|
| A | 小地图框架：视图变换纯函数、区块网格真实状态渲染、平移/缩放；测试 M-01、M-03 | 设计评审通过 |
| B | 标记层（中心/玩家/选中）+ 流送变化实时刷新；测试 M-02、M-08、M-09 | A |
| C | 点击→Teleport API + 状态/失败显示 + 取消；端到端测试 M-04、M-05 | WORLD-001 Phase B 接口稳定 |
| D | 层隔离验收：照片零像素断言、Shipping 符号审计确认；测试 M-06、M-07 → EDITOR-001 关闭复审 | C |

## 13. 验收测试映射（裁决 14+9 项）

传送：

| # | 测试 | 阶段 |
|---|---|---|
| T-01 | 基本传送：同区块/邻区块，位置与事件正确 | B |
| T-02 | 流送等待：目标未加载时不提交，加载完成后提交 | B |
| T-03 | 目标加载失败：重试耗尽→Failed，Actor 原地 | B |
| T-04 | 超时：预算受限目标不就绪→Failed(Timeout) | B |
| T-05 | 等待中取消：Cancelled，源状态完好 | B |
| T-06 | Actor 等待期销毁：Cancelled(ActorDestroyed)，无残留保护中心 | B |
| T-07 | 重复/并发：同 Actor 第二请求 AlreadyExists；不同 Actor 并行提交顺序确定 | B |
| T-08 | 源中心保护不变性：等待全程源区块 demanded 恒真、状态不卸载 | B |
| T-09 | 原子性：提交前后快照对照，无可观测中间态（位置/索引/事件序） | B |
| T-10 | 三种速度策略解析与应用记录（适配器侧应用在 E 复验） | A（解析）/B（记录）/E（应用） |
| T-11 | 目标朝向：请求朝向进入 commit 记录（物理应用在 E） | B/E |
| T-12 | 落点策略：RejectIfUnsafe 拒绝、FindSafeLanding 调整+事件、CallerAcceptsRisk 记录 | C |
| T-13 | 存档一致：传送后存档→重载，Actor 仅在目标区块；等待中存档→源位置 | B |
| T-14 | 长距离跨区（多区块、负坐标、目标跨 4 区块足迹）+ 事件全序 | B |

小地图：

| # | 测试 | 阶段 |
|---|---|---|
| M-01 | 真实状态显示：五种 ChunkState 颜色映射与 partition.state 一致（含 Failed） | A |
| M-02 | 加载中心标记与半径圈（含多中心、预测需求区分） | B |
| M-03 | 缩放平移变换：往返误差、光标锚点不变性 | A |
| M-04 | 点击走正式 API：点击→request→提交全链；审计无 set_position 直改 | C |
| M-05 | 传送状态与失败原因显示（含 pending_chunks、取消操作） | C |
| M-06 | 层隔离：世界层捕获零小地图像素 | D |
| M-07 | Shipping 无小地图代码/符号（复用编辑器符号审计） | D |
| M-08 | 选中对象/玩家标记随对象移动更新 | B |
| M-09 | 流送变化实时更新：区块状态变化下一帧反映 | B |

12 项硬失败的对应防线：提前提交→§5 复核+ T-02；丢失/重复→注册表
单一归属+T-13；失败破坏源状态→§5 回滚点+T-03/04/05；中心提前
迁移→§6 加法机制+T-08；旧索引残留→Phase D 对照测试；旧接触复用
→Phase E 失效测试；重复积分/区域错误→Phase E/F；事件与存档不一致
→T-13/T-14；虚假加载状态→M-01；点击绕 API→M-04 审计；调试 UI 入
照片→M-06；人工演示代替测试→全部自动化（本表即清单）。

## 14. 开放问题（留 GPT 设计评审）

1. 同 Actor 并发策略选"拒绝（AlreadyExists）"是否接受？备选"替换"
   （新请求隐式取消旧请求）对小地图连点更顺手，但掩盖失败原因；
   设计倾向拒绝+调用者显式取消，请裁决。
2. 保护中心优先级：设计给保护中心高优先级以防准入饿死，但仍受
   全局预算约束、靠超时兜底。是否需要"传送预留预算"（从普通流送
   预算中切分）？设计倾向不预留（预算是世界级契约，传送不应
   绕过），请裁决。
3. Actor 无自有加载中心时"传送锚点"保留保护中心直至显式释放：
   是否应改为带 TTL 自动释放？设计倾向显式释放（确定性），请裁决。
4. 落点 `RejectIfUnsafe` 在无判定能力（M5-004 前且未装
   Heightfield Provider）时默认拒绝：这意味着 Phase B 阶段游戏
   逻辑传送需显式选 CallerAcceptsRisk 或装地面 Provider。是否
   接受这一保守默认？
5. 超时以 Simulation 时钟计（暂停不流逝）：编辑器调试场景下
   Simulation 可能暂停，传送将永不超时。是否需要编辑器侧用
   Real 时钟超时选项？设计建议请求加 `timeout_clock` 字段
   （默认 Simulation），请裁决。
6. `footprint_radius_m` 默认 0（只要求目标区块就绪）：物理接入后
   应默认取 Actor 碰撞包围半径。是否在 Phase D 起改为适配器
   提供默认足迹、请求显式值优先？

## 15. 设计评审裁定落实清单（2026-12-08，PASS WITH ACTIONS）

裁决全文：`docs/reviews/WORLD_001_DESIGN_REVIEW.md`。批准范围：
WORLD-001 B 服务核心 + EDITOR-001 A 框架（只读）；EDITOR B/C、
WORLD C、M7-MAP 未放行；M5 门控不变。

六项裁定 → 实现落点：

| 裁定 | 实现 |
|---|---|
| 1. 同 Actor 并发 AlreadyExists 拒绝 | `TeleportService::request` 返回含活跃 handle/状态/目标的诊断错误且不改原请求；`cancel()` 同步释放保护中心后才返回（新请求随即被接受）；取消先于 `update()` 则取消胜出，提交后取消返回 `InvalidArgument`；终态不占槽位（`active_by_actor_` 终态即移除） |
| 2. 保护中心不预留预算 + 数量上限 | 全局（按分区进程级记账）+ 单实例双上限，锚点中心释放前继续计数防绕过；上限数值由流送容量测试确定（`tests/test_teleport_service.cpp` capacity 用例，证据 `docs/evidence/world001b_capacity.txt`）；拒绝 = `ProtectionCapacityExceeded` + 统计计数；公平性观测 = 保护期普通队列深度峰值与预算递延增量（`TeleportStats`） |
| 3. 锚点显式释放 + 单调 TTL | 独立 `TeleportAnchorHandle`；释放幂等（未知 handle → NotFound）；TTL 用可注入单调时钟（暂停不冻结）；到期先查持有者：Actor 已消失→释放、已被自有中心覆盖→释放、已离开锚点区域→释放、仍在锚点区域且无自有覆盖→发 `AnchorTtlDeferred` 并顺延一个 TTL（不把保护从活 Actor 脚下抽走）；释放只动锚点中心；`notify_actor_destroyed` 与 `shutdown()` 强制清理 |
| 4. 落点等级统一输出 | `LandingGrade{Unknown,GroundOnly,PhysicsValidated,CallerAcceptedRisk}`；B 阶段无 Provider → Unknown → RejectIfUnsafe 拒绝、CallerAcceptsRisk 显式记录；等级名永不为 "safe"（`to_string(LandingGrade)` + 测试断言）；GroundOnly 只在 Provider 判定地面时出现（C 阶段） |
| 5. 超时 = Simulation，无 timeout_clock | 服务以实例 Simulation 时钟差值累计等待（快照回退钳制为 0）；`TeleportStatus.waited_real_seconds` 供编辑器 Watchdog 诊断，Watchdog 不改传送状态 |
| 6. footprint Optional 语义 | `TeleportFootprint{optional<double> radius_m}`；显式值优先（含 0.0）；未提供→适配器默认（Phase D）→B/C 规则 0.0；`resolve_footprint` 返回来源，状态/事件如实标注 `footprint_source` |

三个锁定细节 → 实现落点：

- **两阶段提交不可失败契约**：prepare 完成就绪复核、落点判定、
  适配器 prepare、速度解析、中心迁移计划预计算并产出凭证
  （`PreparedTeleport` + 预计算计划）；commit 只做已证明不可失败
  的操作。`set_position` 在 commit 失败（prepare 后世界被外力
  破坏）→ `CommitConsistencyError` 致命错误：适配器 abort、
  不迁移中心、不转锚点、统计计数。commit 前失败零副作用
  （测试断言位置/dirty/中心集不变）。
- **事件发布顺序**：物理 prepare → 世界位置提交 → 源/目标 dirty
  → 物理 commit → Actor 自有中心迁移 → 保护释放/转锚点 →
  `Committed`/`AnchorCreated`/`Completed` 事件。事件入队、
  宿主在 `update()` 后 `drain_events()`，消费者看不到半提交。
- **多 Actor 确定性**：请求存于 `std::map<TeleportHandle,...>`，
  同边界按 handle 顺序提交；事件 sequence 全局单调。

阶段门控：B 通过条件 = 请求/取消/超时/保护中心/原子提交测试；
EDITOR A = 真实状态读取 + 坐标变换正确。本阶段完成送 B 阶段
裁决，不自标 VERIFIED。

容量注记（阶段裁决确认）：保护中心上限 4/4 是当前默认 256 区块
预算、8/帧准入与大足迹（25 区块/传送）测试工作负载下的实测保守
值，不是所有硬件、地图、足迹与流送预算下的普适保证。出现以下任一
变化时必须重跑容量测试（`tests/test_teleport_service.cpp` capacity
用例）并据实调整上限：默认区块预算变化、每帧准入数量变化、保护
中心加载优先级变化、区块尺寸或流送成本变化、大足迹传送默认参数
变化；宿主修改预算时同样必须运行同一测试。守界机制保留：容量
下降必须让测试失败，不能静默沿用旧配置。

EDITOR-001 A 实现落点：`editor/minimap.h`（视图变换纯函数 +
`build_minimap_snapshot(const WorldPartition&)` 只读快照）；
面板 `src/editor/minimap_panel.cpp`（ImGui 画布、五色真实状态、
加载中心半径圈、拖拽平移/滚轮缩放、图例计数）；只读审计
`tools/check_minimap_readonly.py`（CTest `minimap_readonly_audit`）
断言小地图代码无世界修改调用；层隔离测试断言隐藏/显示小地图
时视口世界层像素逐像素一致。玩家/选中标记层属阶段 B，本阶段
不做。

## 16. 阶段 C/D 实现记录（2026-12-09，WORLD B VERIFIED 后）

阶段裁决：`docs/reviews/WORLD_001_C_STAGE_VERDICT.md`（WORLD B
VERIFIED、WORLD-B-A01 CLOSED、EDITOR B ACCEPTED、WORLD C
ACCEPTED、EDITOR C 与 WORLD D APPROVED）。本节记录 C（EDITOR
点击传送）与 D（物理适配器 003 空间索引适配）的实现落点；
阶段状态 IMPLEMENTING，待阶段裁决，不自标 VERIFIED。

### 16.1 WORLD D：PhysicsTeleportAdapter（003 空间索引适配）

文件：`include/weftforge/physics/teleport_adapter.h`、
`src/physics/teleport_adapter.cpp`（`weftforge_physics` 库）。

- **只用 003 已验证接口**：筛查走 `PhysicsWorld` 公开查询
  （`query_shape_candidates`/`query_overlap`，绑定已发布代次）、
  `broadphase_status()`/`broadphase_generation()`、
  `body_state()`、`shape_state()`。无私有空间索引副本。
- **筛查分类六类**（`PhysicsScreeningOutcome`）：`ClearAtBoundsLevel`
  （包围盒级无候选）、`CandidatesPresent`（有包围盒候选，非碰撞
  证明）、`GeometryMissing`（Body/Shape 缺失、版本过期、未就绪）、
  `QueryFailed`（查询失败/代次不可判定/非法输入）、
  `CapacityExceeded`、`AllocationFailed`。映射函数
  `classify_screening_error` 为纯函数并全错误码单测；硬失败类
  （后四类）在 prepare 时以原始命名错误拒绝、零副作用。
- **prepare**：校验 Body 存在、形状版本当前且 Ready（过期 →
  ParseError→GeometryMissing）、宽阶段状态可判定；有形状 Body
  用其形状精确包围盒筛查（含 Plane 半空间路径），无形状 Body
  用声明包围盒筛查（detail 如实标注）；过滤排除自身、不按层/
  类别过滤（筛查保守占用，精确过滤判定属 004）；记录实际读取
  代次与目标区域激活状态（区域未激活 → detail 标注索引覆盖
  不完整）。`CandidatesPresent` 不拒绝（包围盒候选≠碰撞）；
  凭证携带筛查结果与 Body 真实线速度（`current_velocity`）。
  挂接适配器即断言物理集成：无注册 Body 的 Actor 在 prepare
  被拒（NotFound）——无 Body 的 Actor 应使用 NullAdapter。
- **commit**：经 `PhysicsWorld::set_body_position` +
  `set_body_orientation` 正式接口更新位置（004 的
  TeleportCommitted 失效钩子在接口内触发，复用不重造）；
  空间索引在下一步代次发布时按新位置重建（查询绑定已发布
  代次，与宿主顺序 partition.update → service.update →
  physics step 一致）。提交前做筛查新鲜度检查
  （`screening_current`：Body 仍注册且形状句柄/版本不变、代次
  未变），漂移计数可观测（`revision_drifts`）但位置照常应用
  （世界层已提交、commit 契约不可失败）；接口失败计入
  `consistency_errors` 并保留 `last_consistency_error`，服务
  流程中必须为 0。速度只记录不应用（`applies_velocity()==
  false`，无速度设置接口，属 005）；朝向真实应用。
- **abort**：prepare 未改任何物理状态，abort 只计数。
- **footprint 默认**：`default_footprint_m` 返回形状在当前朝向
  下的地面平面半径 max(half_extents.x, half_extents.z)
  （`shape_required_half_extents`）；无形状 Body 用声明包围盒；
  Plane/未知 Body 返回空（服务回退规则如实标注来源）。
- **PhysicsLandingProvider（骨架）**：组合内层 Provider（如
  Heightfield）+ 目标点包围盒筛查；**只否决、不升级**：
  Clear 保留内层等级（无内层 → Unknown）；CandidatesPresent →
  Unknown（精确重叠判定属 004/E）；硬失败 → Unknown 且 detail
  携带分类；**永不返回 PhysicsValidated**。五类结果经
  `screenings(outcome)` 计数与 `last_screening()` 可观测。
- **测试**（`tests/test_teleport_physics_adapter.cpp`）：分类映射
  全错误码；prepare 零副作用；缺失/过期拒绝与恢复；无形状
  Body 声明包围盒路径；占用者→CandidatesPresent 且 prepare
  成功、自身排除；commit 后旧代次仍读旧位置、一步后新位置
  可查/旧位置不可查、Pair 在新位置重建旧 Pair 不残留；静息
  接触在 commit 时经 TeleportCommitted 失效（prepare 不破坏）；
  abort 保持；注销后 commit 计数不崩溃；代次漂移检测；区域
  卸载后目标重建；容量上限拒绝；Provider 五类区分与
  GroundOnly 保持；footprint；与 TeleportService 端到端
  （GroundOnly、AdapterDefault 足迹、速度事件真实值、索引
  新位置可查）；服务级 prepare 拒绝零残留；流送等待中取消
  适配器零调用。

已知限制（诚实标注）：PhysicsValidated 完整落点未实现
（精确重叠/角色形状检查待 M5-004 关闭后 E 阶段）；速度应用
属 005；`AllocationFailed` 的集成路径需分配器故障注入（引擎
尚无此设施），本阶段以分类映射单测覆盖并在报告中明示；
目标区域未激活时筛查基于部分索引（detail 标注），区域
协调属 007。

### 16.2 EDITOR C：小地图点击传送

文件：`include/weftforge/editor/minimap_teleport.h`、
`src/editor/minimap_teleport.cpp`（`MinimapTeleportController`）、
面板 `src/editor/minimap_panel.cpp`、脚本
`src/editor/script_runner.cpp`。

- **点击只能生成正式请求**：控制器只调用
  `TeleportService::request/cancel/poll/drain_events`；无位置
  写入、无分区修改、无物理访问（接触失效经服务 commit 内的
  WORLD D 适配器路径）。审计 `tools/check_minimap_readonly.py`
  扩展：物理直改模式（set_body_position/invalidate_contacts/
  PhysicsWorld/step_once 等）全禁 + 控制器必须经
  TeleportService 的正向检查。
- **目标选择**：玩家/选中 Actor 单选（UI 明示，默认玩家）；
  点击像素经 B 阶段 `MinimapView::map_to_world` 换算世界坐标；
  目标 Y 取 Actor 当前 Y，落点 Provider 在提交时调整。
- **重复点击**：已有活动请求时先 `cancel`（同步释放保护中心
  与 Actor 槽位）再重发，`last_action` 记录
  "cancelled #N (repeat click), issued #M"；服务的
  AlreadyExists 拒绝只作兜底并显示在 `last_rejection`。
- **状态显示**：状态文本来自 `TeleportService::poll` 的机器名
  （requested/preparing_destination/waiting_for_streaming/
  queued_for_commit/completed/failed/cancelled）；等待中显示
  pending 区块数与已等待 Simulation 秒数；失败显示原因名；
  取消区分 cancelled_by_caller/actor_destroyed；"请求已发出"
  永远不显示为成功。落点等级用服务诚实命名（ground_only 等，
  永不称 safe/PhysicsValidated），并显示 footprint 来源与
  半径。取消按钮仅在活动请求时出现。
- **目标标记**：琥珀色环+十字（与区块状态色、玩家/选中标记色
  均不同）；活动期在点击目标点，完成后在实际落点。
- **点击判定**：画布按下记录像素，4px 内释放为点击（与 6px
  拖拽阈值不冲突），超出为平移拖拽。
- **脚本端到端**：`minimap_demo` 现装配真实 TeleportService +
  PhysicsWorld（玩家运动学角色胶囊、选中动态盒）+ 物理适配器
  + GroundOnly/筛查组合 Provider；新命令 `minimap_click`、
  `minimap_teleport_cancel`、`minimap_drive`、
  `assert_minimap_teleport[_grade]`、`assert_actor_body_at`、
  `assert_minimap_actor_near`；`tests/minimap_smoke.wfscript`
  覆盖点击→等待→完成→标记/物理 Body 落点与取消流程。
- **测试**（`tests/test_minimap_teleport.cpp`）：状态/原因名
  区分；点击完成全程（source=minimap、GroundOnly、标记更新）；
  未加载目标等待且源区块保持需求；重复点击取消重发；取消
  释放；容量不足失败原因；超时；Actor 销毁取消；服务关闭
  命名失败；选中目标+像素链；无服务拒绝；面板真实注入点击
  →请求→目标标记像素→完成。

宿主契约：编辑器宿主负责驱动 partition/service/physics 更新
（脚本演示的 `minimap_drive` 即此顺序）；控制器只发请求与
刷新呈现状态（`refresh_status`），不驱动流送与提交。

## 17. WORLD E 设计准备（2026-12-09，D 阶段裁决批准分段准备）

阶段裁决：`docs/reviews/WORLD_001_D_STAGE_VERDICT.md`（EDITOR C
ACCEPTED、WORLD D ACCEPTED、EDITOR D APPROVED、WORLD E 批准分段
设计准备）。本节是**设计准备**：只做接口梳理、语义定义与测试矩阵
草案，**不构成集成**。E-004/E-005/E-006 分别 gated 于
WF-M5-004/005/006 VERIFIED；门控通过前禁止正式集成代码与完成宣称，
E-004 在 004 VERIFIED 前不写正式依赖代码。D 阶段未关闭限制（§16.1
已知限制）在此逐项落到对应 E 分段，不因设计准备而消失。

### 17.1 E-004 精确物理落点（gated 于 WF-M5-004 VERIFIED）

目标：把落点判定从 D 的包围盒筛查（`CandidatesPresent` 不证明
碰撞）升级为真实几何判定，授予 `PhysicsValidated` 等级。

接口梳理（以 004 实际交付为准，下为预期映射，004 关闭复审后
逐项核对）：

- **精确重叠判定**：以传送 Actor 的真实碰撞形状（角色胶囊或
  Body 实际形状，含当前朝向）在候选落点做精确重叠查询
  （004 的精确 Overlap / 窄阶段接触生成），替代 D 的包围盒
  候选筛查作为 PhysicsValidated 的判定依据；宽阶段候选仍作
  前置筛选（候选≠碰撞的语义不变）。
- **接触边界语义**：判定须区分 (a) 无接触、(b) 相切/贴地接触
  （separation ≈ 0，合法站立）、(c) 穿透（penetration > 容差，
  非法）。贴地判定与 GroundOnly 的地面支撑互补：PhysicsValidated
  要求地面支撑（内层 Provider 或物理地面接触）**且**无非法
  穿透**且**足迹范围内无阻挡几何。容差取 004 集中配置
  （contact_threshold 等），传送层不另设私有容差。
- **形状覆盖**：静态/动态/运动学 Body、Compound 子形状（子形状
  身份可追溯，004 契约）、TriangleMesh/HeightField 静态几何、
  Plane 半空间。动态形状网格按 002 规则不存在（动态网格已
  拒绝），不设特例。
- **版本与代次一致性**：判定绑定 (ShapeHandle, cook version,
  broadphase generation) 三元组；prepare 记录判定所用三元组，
  commit 前复核（D 的 `screening_current` 扩展为精确判定新鲜
  度）：任一漂移 → 重新判定或按硬失败拒绝，旧判定结果不得被
  新形状/新代次复用。旧 BodyId 结果不复用（ID 永不复用 +
  显式测试）。
- **独立参考对照**：精确判定须有独立参考（解析几何/采样参考，
  沿 004 八场景矩阵的方法学），不得用被测判定自证；参考对照
  覆盖相交/相切/分离三态。
- **PhysicsValidated 授予条件**（全部满足才授予，缺一降级并
  如实标注）：(1) 内层地面支撑成立（GroundOnly 或物理地面
  接触）；(2) 精确重叠判定为无穿透（贴地接触合法）；(3) 判定
  三元组在 commit 时仍新鲜；(4) 目标区域物理索引覆盖完整
  （区域已激活；D 的"部分索引"情形不得授予）；(5) 判定过程
  无硬失败（几何缺失/查询失败/容量/分配失败分别命名，不降级
  为"无碰撞"）。授予只发生在 Provider 返回值与事件等级字段，
  UI 沿用诚实命名。
- **FindSafeLanding 升级路径**：搜索候选点逐个走精确判定；
  搜索顺序与确定性保持 C 阶段规则；搜索耗尽仍命名失败。
- **AllocationFailed 故障注入**（D 遗留）：E-004 集成时补齐
  分配失败注入测试（引擎若仍无注入设施，须先建最小注入点并
  在报告中明示范围），分类映射单测不替代集成注入。

E-004 测试矩阵草案（004 VERIFIED 后细化为正式用例）：

| 类别 | 用例草案 |
|---|---|
| 精确判定 | 胶囊 vs 盒/球/胶囊/凸包/网格/高度场：相交拒绝、相切通过、分离通过；穿透深度边界（容差内/外） |
| 贴地语义 | 平地站立、斜坡站立、悬崖边缘足迹、半悬空拒绝 |
| 复合形状 | Compound 子形状阻挡、子形状身份追溯、子形状版本变化后旧判定失效 |
| 版本/代次 | cook 版本升级后旧判定不复用；代次推进后复核重判；区域未激活不授予 PhysicsValidated |
| 授予条件 | 五条件逐项破坏→降级等级与 detail 正确；硬失败五类分别命名 |
| 搜索 | FindSafeLanding 精确判定版确定性（两跑同落点）；搜索耗尽命名失败 |
| 参考对照 | 与解析/采样参考三态一致（固定种子） |
| 故障注入 | AllocationFailed 集成注入：prepare 拒绝零副作用、旧接触不破坏 |
| 端到端 | 服务级：PhysicsValidated 落点提交→接触重建→一步后无穿透；拒绝路径零残留 |

门控条件：WF-M5-004 关闭复审 VERIFIED（含八场景矩阵与精确
Overlap/ShapeCast 交付）；004 交付接口与本节预期映射逐项核对
后方可写集成代码；核对差异回写本节并在 E-004 送审材料中明示。

### 17.2 E-005 速度衔接（gated 于 WF-M5-005 VERIFIED）

目标：传送提交时把速度策略（PreserveWorldVelocity /
ClearVelocity / SetVelocity）真实应用到刚体求解状态，替代 D 的
"只记录不应用"。

语义定义（设计口径，005 交付后核对）：

- **线速度**：Preserve = 保留世界系线速度向量（传送是位置
  跳变，不产生冲量）；Clear = 置零；Set = 调用方给定向量。
  三者经 005 的 Body 速度设置正式接口应用，应用点在物理步
  边界（与 005 的步边界传送提交一致），不在步中途改状态。
- **角速度**：与线速度同策略族：Preserve 保留、Clear 置零、
  Set 给定；策略可独立于线速度指定（请求字段分别表达，
  缺省跟随线速度策略并在事件中如实记录）。
- **朝向变化与速度**：传送目标朝向改变时，Preserve 保留的
  是**世界系**速度（不随朝向旋转）；若调用方需要"随朝向
  旋转"的语义，须显式选择变换策略（新增策略值须经设计
  评审，不在 E-005 默默发明）。朝向应用沿用 D 的
  `set_body_orientation` 路径。
- **求解器一致性**：速度应用后接触缓存失效（004
  TeleportCommitted 钩子已覆盖位置变化；速度变化不复活旧
  接触冲量）；睡眠中的 Body 被传送：唤醒语义由 005 定义
  （传送提交唤醒并按策略设速，禁止睡着传送后无故获得
  速度）；速度钳制（SolverSettings velocity clamp）对
  SetVelocity 给定值同样生效且钳制可观测（事件/计数），
  不静默改写。
- **无异常冲量**：传送本身不产生求解冲量；提交后第一步的
  速度变化只来自重力/接触求解的正常作用，验收以数值断言
  （一步后速度与解析预期差在容差内）证明无传送注入冲量。
- **事件一致性**：TeleportService 事件中的 applied velocity
  与物理 Body 实际速度逐项相等（D 阶段事件已携带真实
  current_velocity 与 applied 标注，E-005 后 applied=true
  路径须与 body_state 对照测试）。

E-005 测试矩阵草案：

| 类别 | 用例草案 |
|---|---|
| 策略应用 | Preserve/Clear/Set × 线/角速度：提交后 body_state 逐项相等 |
| 朝向 | 朝向旋转 90°/180° 后 Preserve 世界系速度不变；Set 速度不随朝向二次变换 |
| 步边界 | 步中途请求不在步中应用；提交步的速度应用与求解顺序正确 |
| 睡眠 | 睡眠 Body 传送：唤醒 + 策略速度；Clear 后保持静止不自发运动 |
| 钳制 | SetVelocity 超钳制：钳制生效且可观测 |
| 无冲量 | 空中传送：一步后速度 = 策略速度 + 重力·dt（容差内）；贴地传送无弹跳 |
| 事件 | 事件 applied velocity 与 body_state 对照；NullAdapter 路径 applied=false 保持诚实 |

门控条件：WF-M5-005 关闭复审 VERIFIED（刚体动力学、步边界
提交、速度接口交付）；005 速度接口与本节语义逐项核对后集成。

### 17.3 E-006 接口映射原则（gated 于 WF-M5-006 VERIFIED）

目标：角色传送后的 WEFT BODY 状态重建（胶囊位置、地面吸附、
坡度状态、站立/空中判定）与 TeleportService 对齐。

原则（不预设 006 语义）：

- 本节只锁定**映射原则**，不定义角色状态机：006 交付什么
  接口，E-006 就映射什么；006 未交付的概念（如下蹲、攀爬）
  不在传送层发明。
- 预期映射面（006 关闭后逐项核对）：(a) 角色胶囊在提交步
  边界重定位到落点（经 006 的角色传送/重定位正式接口，
  不直接写角色内部状态）；(b) 地面状态重建：提交后第一步
  由 006 重新判定站立/坡度/空中，传送层不预置"已站立"
  结论；(c) 角色速度衔接走 E-005 同一策略通道（角色为
  运动学胶囊时速度语义以 006 交付为准，映射表逐项对齐）；
  (d) 角色↔动态物体交互策略（M5-001 可配置策略）在传送
  落点重叠情形下的行为以 006 验收结论为准。
- E-004 的角色胶囊检查与 006 的实际角色形状必须同一来源
  （形状句柄一致），禁止传送层维护第二套角色尺寸。

E-006 测试矩阵草案（006 VERIFIED 后细化）：落点站立重建、
坡面落点滑移判定、空中落点坠落、角色传送后第一步无穿透、
角色速度策略、落点有动态物体时的策略行为（推开/阻挡/
事件）。

门控条件：WF-M5-006 关闭复审 VERIFIED；映射表与 006 实际
交付逐项核对后集成；核对结果回写本节。

### 17.4 E 阶段与后续阶段边界

- 区域协调（跨区域所有权、加载中心与物理区域统一协调）归
  E-007 方向（gated 于 WF-M5-007），不在 E-004/005/006 内
  提前实现；E-004 的"区域未激活不授予 PhysicsValidated"是
  判定侧保守规则，不替代区域协调。
- 持久化最终验收（传送状态存档/恢复一致性）归 E-008 方向
  （gated 于 WF-M5-008）。
- 每分段完成后单独送阶段裁决；分段接受不自动放行下一分段
  的集成（门控各自独立）。

## 18. E-004 实现记录（2026-12-09，关闭裁决批准正式实现）

阶段裁决：`docs/reviews/EDITOR_001_CLOSING_VERDICT.md`
（WF-EDITOR-001 VERIFIED 正式关闭；E-004 APPROVED 正式实现
与集成，004 VERIFIED 门控满足；E-005/E-006 仍 gated 于
005/006 VERIFIED）。本节记录 E-004 落点；状态 IMPLEMENTING，
待阶段裁决，不自标 VERIFIED。§17.1 预期映射与 004 实际
交付逐项核对结果：精确重叠用 `overlap_pair`（签名分离+
法线）+ `collide_pair`（接触点/子形状身份），支撑覆盖用
`raycast_exact`，落点 Y 搜索用 `shapecast_exact`；容差取
`NarrowphaseConfig::contact_threshold_m`（传送层不另设几何
容差）；与 §17.1 预期一致，无差异项。

### 18.1 精确落点验证核心（`physics/landing_validation.h`）

- **判定流程**：Body/形状存在性与版本/Ready 检查（缺失/过期
  → GeometryMissing；无形状 Body → NoShape，永不授予）→
  D 阶段代次绑定筛查（候选集+实际读取代次+区域激活状态；
  硬失败四类原样命名）→ 候选上限（超限 CapacityExceeded）
  → 逐候选精确判定：`overlap_pair` 给签名分离与法线
  （Actor→候选），分离 ≤ 接触阈值时 `collide_pair` 取接触
  点与 Compound 子形状身份；无形状候选无几何可穿透（记录
  分离 +∞，不阻挡不支撑）；候选形状版本过期 →
  GeometryMissing（不解释成无碰撞）。
- **穿透语义**：分离 < −contact_threshold 为穿透（Blocked）；
  阈值内为相切/贴地（合法站立）。宽阶段候选只作筛选输入，
  包围盒重叠而精确分离 > 0 的候选不阻挡（E4-G1 用例证明
  候选≠碰撞）。Plane-Plane 等 004 具名失败映射为
  QueryFailed，不伪装无碰撞。
- **支撑证明**：形状真实足迹（`shape_required_half_extents`
  地面半径）+ 精确 Y 向支撑函数（Sphere/Box/Capsule/Hull/
  Compound 解析支撑，表面形状 AABB 角点兜底）算形状底部；
  支撑接触 = 分离 ≤ 支撑间隙容差且法线质量
  （−normal.y ≥ min_support_up_dot，缺省 0.8 与高度场
  max_ground_slope 0.75 对齐）；足迹覆盖 = 中心+8 环采样点
  （0.8×足迹半径）逐点 `raycast_exact` 向下探支撑面，
  采样地面不得低于中心地面 − 距离×max_support_slope_tan
  − 间隙容差；悬崖边缘/半悬空采样落空 → Unsupported。
  落地净空由精确穿透判定覆盖（天花板穿透 → Blocked，
  留有间隙 → 通过）。
- **结果分类**：Validated（无穿透+支撑证明+区域覆盖完整+
  快照新鲜）/ ClearNoSupport（无穿透且足迹下无物理地面，
  物理中性）/ Blocked / Unsupported / NoShape /
  RegionInactive（区域未激活或无已发布代次：覆盖不完整不
  授予；但已发现的穿透仍报 Blocked）/ GeometryMissing /
  QueryFailed / CapacityExceeded / AllocationFailed。
- **新鲜度快照**：结果绑定（Actor 形状句柄+cook 版本、
  broadphase generation、step_index、目标区域激活状态、
  逐候选 Body 姿态+形状句柄快照）。`landing_validation_current`
  逐项复核：任一漂移（代次推进、步推进、候选姿态变化
  ——含未步进的 set_body_position——、候选注销、版本升级、
  区域激活变化、宽阶段构建失败）即判过期，旧结果不得被
  新状态复用。
- **故障注入缝**（E4-G7）：`LandingFaultInjection` 缺省
  禁用；武装后验证路径的受控分配点抛 `std::bad_alloc`，
  走真实 AllocationFailed 捕获路径（与真实分配失败同一
  代码路径，只改失败时点）。候选上限为真实容量路径
  （CapacityExceeded）；宽阶段容量经既有 BroadphaseConfig
  预算触发。验证全程只读，失败零物理副作用。

### 18.2 Provider 授予规则（`PhysicsLandingProvider` 升级）

- **PhysicsValidated 授予**（全部满足，缺一降级并如实
  标注）：(1) 地面支撑成立（物理支撑证明，或内层
  GroundOnly 支撑且物理中性无阻挡）；(2) 精确判定无穿透；
  (3) 快照在授予时新鲜（`landing_validation_current`
  复核）；(4) 目标区域物理覆盖完整（区域 Active 且有已
  发布代次）；(5) 判定无硬失败。一次 Overlap 本身永不
  授予：Validated 路径要求接触/间隙+足迹覆盖全证明，
  内层升级路径要求覆盖已实际评估（有界形状）+区域完整+
  快照新鲜。
- **否决**：Blocked（精确穿透）与 Unsupported（物理地面
  在场但支撑不足）否决内层判定 → Unknown（FindSafeLanding
  先搜索）；硬失败 → Unknown 且 detail 携带命名类
  （`physics_validation_<class>`）。
- **保留**：RegionInactive/NoShape/ClearNoSupport（未满足
  升级条件时）保留内层等级，不升级。
- **FindSafeLanding 搜索**：确定性环序（中心→环半径递增、
  每环 8 向，步长/上限取 `LandingValidationConfig`，与
  高度场 Provider 同序）；每候选点先以精确点语义取内层
  地面判定（内层自身搜索不逐点运行），Y 取内层落点；
  精确判定 Blocked 时以 `physics_resting_y`
  （`shapecast_exact` 向下投射 Actor 真实形状）重试物理
  静息 Y 一次；首个 PhysicsValidated 候选胜出，否则首个
  GroundOnly 兜底候选，否则命名失败
  `landing_search_exhausted`。搜索耗尽不静默降级为任意
  落点。
- **Y 语义**：落点姿态 = Body 原点姿态（适配器 commit 以
  落点设置 Body 位置，沿用既有约定）；内层高度场落点 Y
  为地面高（宿主以 `landing_clearance_m` 对齐 Body 原点
  偏移）；物理静息 Y 由形状投射精确给出。两条 Y 路径在
  搜索中并存且顺序确定。

### 18.3 适配器事务接入（`PhysicsTeleportAdapter`）

- **prepare**：D 筛查硬失败照旧拒绝；随后运行精确验证
  （提交时新鲜判定）：验证硬失败（GeometryMissing/
  QueryFailed/CapacityExceeded/AllocationFailed）具名
  拒绝零副作用；Blocked 且策略非 CallerAcceptsRisk →
  `landing_blocked` 拒绝（CallerAcceptsRisk 时记录
  Blocked 判定但放行，风险归调用方）；Unsupported/
  ClearNoSupport/NoShape/RegionInactive 不在 prepare
  拒绝（等级裁决归 Provider+服务策略，prepare 不越权）。
  凭证携带验证快照。
- **commit**：复核验证快照新鲜度，漂移计数
  （`validation_drifts`）且旧判定永不复用；位置应用沿用
  005 步边界提交队列（世界层已提交，commit 契约不可
  失败）。prepare 是事务的易失败阶段，验证在 prepare
  新鲜运行即满足「commit 前确认」；commit 复核为纵深
  防御。
- **abort**：验证只读，abort 零副作用（照旧只计数）。

### 18.4 验收映射（E4-G1..G8，`tests/test_teleport_landing_validation.cpp`）

| 组 | 覆盖 |
|---|---|
| E4-G1 | 胶囊-平面/盒/球、球-球穿透/相切/分离；包围盒候选≠碰撞（对角候选精确分离>0 不阻挡） |
| E4-G2 | 胶囊半径真实阻挡（缩盒会误放行）；Compound Actor 子形状阻挡；Compound 障碍子形状身份追溯；落点朝向（45° 偏航盒角穿透） |
| E4-G3 | 平地/缓坡站立、陡坡拒绝、悬崖边缘与半悬空拒绝、低天花板净空、间隙容差带、无地面 ClearNoSupport |
| E4-G4 | 动态障碍阻挡/动态支撑、网格/高度场/凸包/复合支撑、复合接缝站立 |
| E4-G5 | 步推进/姿态漂移/候选注销/版本升级/区域停用使快照过期；prepare 代次推进后重验 |
| E4-G6 | prepare 穿透拒绝零副作用、CallerAcceptsRisk 放行记录、prepare/abort/commit 交错、Actor 销毁、服务级 PhysicsValidated 满足 RejectIfUnsafe、占用拒绝零残留、FindSafeLanding 找到验证落点 |
| E4-G7 | 分配失败注入（0/1/2 点）命名+零副作用+接触不破坏；候选容量超限；几何缺失/版本过期；区域未激活不授予；Provider/prepare 两路同名失败 |
| E4-G8 | 胶囊-平面、胶囊-盒顶、悬崖覆盖三组独立解析参考扫掠（分离值与结论逐点对照）；重复运行确定性（结果逐字段一致、搜索同落点） |

独立参考为测试侧双精度解析几何（球/胶囊/盒-平面与盒顶
签名分离、AABB 地面高度覆盖函数），不调用生产窄阶段
判定路径。

### 18.5 宿主集成契约（E-004 落地时实证补齐）

- **代次覆盖**：授予要求目标区域 Active 且已发布代次在该
  区域激活期间构建（`PhysicsWorld::generation_covers_region`）。
  区域刚重激活而代次未发布时，恢复的 Body 对索引不可见，
  判定按覆盖不完整处理（RegionInactive，不授予），不以
  过期索引宣称无碰撞。
- **宿主帧序**：分区更新 → `sync_regions` → 恢复捕获状态
  （`take_captured_state` + `restore_chunk_state`，003 宿主
  契约）→ 标记静态就绪 → 物理步（发布新代次）→ 传送服务
  更新。Provider 可选接线分区（`set_partition`）在 assess
  前同步覆盖，但静态就绪标记仍归宿主。
- **卸载竞态**：`sync_regions` 推迟含待应用步边界传送提交
  的区域卸载（Body 须在提交应用时存在；提交迁移后下一轮
  同步再卸载），避免源区域卸载捕获待传送 Body。
- **候选集**：精确判定候选 = 筛查候选 ∪ 非对称扩展查询
  （水平/向上为静息间隙带、向下 2 m 探查）命中的近邻；
  间隙带内的支撑体（如底面下 5 cm 的平面）不属包围盒
  候选，必须经此并入才可证明支撑。支撑方向取间隙带内
  接触点法线（NoContact 的 Overlap 法线为零向量，不可用）。

### 18.6 已知限制（如实）

- 无形状 Body（NoShape）与无界形状（Plane Actor）永不
  授予 PhysicsValidated（无几何/无足迹可证明）；穿透
  判定对无界 Actor 仍执行。
- 区域未激活时判定覆盖不完整：不授予、不以部分索引
  宣称无碰撞；区域协调归 E-007（007）。
- 支撑覆盖采样为确定性 9 点（中心+8 环）：采样间隙内的
  极窄孔洞可能漏检；足迹半径取形状 AABB 地面半径
  （旋转形状为保守覆盖）。
- 速度语义归 E-005（005 步边界提交已落地，E-005 阶段
  裁决另行）；角色状态重建归 E-006。
- GPU 性能、真实显示器、Windows/macOS 运行时仍
  NOT VERIFIED（lavapipe 功能验证口径；Windows 节点
  WF-BUILD-WIN-01 另行推进）。

### 18.7 阶段裁决确认（GPT，2026-12-09，E-004 VERIFIED）

E-004 经 GPT 阶段裁决 **VERIFIED 正式关闭**
（`docs/reviews/WORLD_001_E004_VERDICT.md`）：E4-G1..G8 全
过（`[landing]` 28/891、暂存树全量 449/367,941、CTest
15/15、干净构建零警告）；主工作树 7 项失败归 WF-M5-005
动力学影响区，不回写 E-004。

PhysicsValidated 授予批准，长期契约固定为 §18.2 五条件
全满足才授予（完整形状精确检查、支撑证明、区域 Active
且代次覆盖、新鲜度复核、单次 Overlap 不授予）；
ClearNoSupport 不授予；NoShape/无界/覆盖不完整不授予；
硬失败保持 Unknown；CallerAcceptsRisk 为风险豁免非安全
通过。

采样语义限制长期有效：支撑覆盖 9 点确定性采样对采样间隙
内极窄孔洞可能漏检，PhysicsValidated 不得宣传为任意地
形缺陷数学保证。后续增强登记为 WF-WORLD-002（PLANNED，
不阻塞关闭）：最小可检测孔洞宽度定级、采样间距与形状/
足迹自适应、对抗性孔洞测试；增强落地前本限制在所有对
外表述中保持可见。E-005/E-006 门控不变（分别等
WF-M5-005/006 VERIFIED）。

## 19. E-005 实现记录（2026-12-09，WF-M5-005 VERIFIED 后放行）

阶段裁决：WF-M5-005 经 GPT 关闭复审 VERIFIED（裁决转录
`docs/reviews/M5_005_CLOSING_REVIEW.md` 由 006 任务负责），
WORLD E-005 门控满足、APPROVED FOR IMPLEMENTATION。继承
E-004 全部契约（PhysicsValidated 五条件、精确几何验证、
查询新鲜度、区域代次覆盖、事务零副作用、故障处理）；不
得 Broadphase 候选当精确碰撞结论、复制私有物理索引、绕
过 005 步边界传送提交、因 E-004 通过跳过 E-005 自身验收。
E-005 完成后独立送审，不自动 VERIFIED；E-006 仍等 006
VERIFIED。

E-004 遗留两项 005 耦合残留核对结果（本任务开工时核对
入仓状态）：(1) `sync_regions` 推迟含待应用步边界传送提
交的区域卸载——已在 005 提交 `f379815` 入仓（
`physics_world.cpp` sync_regions 对 teleport_queue_ 中
Body 所在区域跳过 deactivate，提交迁移后下一 sync 正常
卸载），E-005 以区域交错测试复核该行为；(2) 适配器测试
005 语义对齐——005 提交已把适配器 applies_velocity 置
true 并对齐服务级期望（Preserve 经步边界提交真实应用、
提交步积分一次），E-005 在其上补齐 WORLD 层四策略端到
端语义。

### 19.1 WORLD 层速度衔接（本任务实现）

- **策略集补齐**：`VelocityPolicyKind` 新增
  `TransformVelocity`（§17.2 预留的"随朝向旋转"语义；
  005 裁决已把 Transform 定为物理层正式策略，WORLD 层
  同步补齐为四策略 Preserve/Clear/Set/Transform）。
  一条策略同时管线速度与角速度（与 005 步边界提交契约
  一致，不改求解器事务契约）：Preserve 保留世界系线/角
  速度；Clear 双零；Set 取请求 `set_velocity` +
  `set_angular_velocity`（新增字段）；Transform 以
  delta = target * inverse(current) 旋转线/角速度。
- **解析路径**：`resolve_velocity` 全参重载（policy,
  current, set, from_orientation, to_orientation）为唯一
  旋转实现；三参重载无朝向上下文、Transform 按契约退化
  为 Preserve（服务恒走全参）。适配器 prepare 经筛查
  捕获 Body 真实线/角速度与当前朝向（
  `PreparedTeleport::current_angular_velocity` /
  `current_orientation`），服务据此解析；当前值未知时
  Preserve/Transform 保持未解析（nullopt，不编造数值），
  物理适配器仍在步边界对真实状态应用策略。
- **校验**：非法策略值（强转越界）与 SetVelocity 的
  线/角速度非有限均在请求校验命名拒绝
  （InvalidArgument），零副作用。
- **审计**：`TeleportEvent` 与 `TeleportStatus` 新增
  `velocity_policy` 与 `applied_angular_velocity`；
  Committed/Completed 事件如实记录所跑策略与解析值；
  物理层 BodyTeleported 事件同步记录策略（005 已落地）。
- **适配器映射**：`PhysicsTeleportAdapter::commit` 四策略
  一一映射到 `TeleportVelocityPolicy`（Preserve/Reset/Set/
  Transform），Set 双向量透传；提交仍只排队 005 步边界
  提交（位置/朝向/速度原子应用、旧接触失效与唤醒随提
  交），WORLD 层不改求解器事务契约。接口
  `ITeleportPhysicsAdapter::commit` 增加
  `applied_angular_velocity` 参数（Null 适配器同步记录，
  applies_* 保持诚实 false）。
- **时序**：世界层提交（Actor 位置/中心迁移/事件）先于
  物理步边界应用一步——既有一步滞后契约不变；物理提交
  前 Body 位置/速度/接触零变化（步边界测试断言）。
- **区域交错**：源区域卸载在队列提交未应用期间被
  sync_regions 推迟（005 已落地），提交迁移后区域正常
  卸载、Body 在目标区域存续；Body 在排队与步边界之间
  销毁 → 提交丢弃计数、零部分写（005 已落地），E-005
  以测试复核。

### 19.2 验收映射（E5-G1..G8，`tests/test_teleport_velocity.cpp`）

| 组 | 覆盖 |
|---|---|
| E5-G1 速度策略语义 | 纯解析四策略 + 服务端到端 Preserve/Clear/Set（线+角逐项对照 body_state） |
| E5-G2 朝向变换 | Transform vs 独立双精度 Rodrigues 参考（多朝向对）；Preserve 对照（世界系不变）；模长守恒 |
| E5-G3 步边界与事务一致性 | 物理层排队不应用/步后应用；服务提交后物理一步滞后；重力步无传送注入冲量（vy = 策略值 + g·dt） |
| E5-G4 岛屿唤醒与接触失效 | 睡眠 Body 传送唤醒+设速；旧静息接触失效；BodyTeleported 策略审计 |
| E5-G5 区域交错与生命周期 | sync_regions 推迟卸载→提交→卸载完成；Body 销毁丢弃计数 |
| E5-G6 故障注入零副作用 | 非法策略/NaN 拒绝；取消后速度原样；销毁竞态零部分写 |
| E5-G7 独立参考与确定性 | Rodrigues 双精度参考（不调用生产 rotate）；同场景两跑逐位一致 |
| E5-G8 组合与回归 | PhysicsValidated 落点 + SetVelocity 雪面滑行（雪 vs 石摩擦对照）；全量回归 |

### 19.3 已知限制（如实）

- 角速度策略与线速度同策略族（005 契约一条策略管双
  向量）；§17.2 草案的"角速度独立指定"未实现——独立
  角策略需改 005 提交契约，属未来评审事项，不在本任务
  默默发明。Set 的角速度经 `set_angular_velocity` 独立
  给值。
- Transform 的服务层解析值基于 prepare 时刻朝向；物理
  层在步边界对提交时刻真实朝向旋转——prepare 与步边
  界之间朝向被外力改变时两者可差（物理应用值为准，
  事件记录为 prepare 解析值；服务驱动流中 prepare→commit
  同事务、步边界紧随，差异窗口为一步内的外部朝向改
  变，已在测试以同事务场景覆盖）。
- 速度钳制（SolverSettings）对 Set 给定值在求解步生
  效（005 计数可观测）；传送提交本身不钳制、不静默改
  写请求值。
- GPU 性能、真实显示器、Windows/macOS 运行时仍
  NOT VERIFIED。

## 20. E-006 实现记录（2026-12-09，WF-M5-006 VERIFIED 后放行）

阶段裁决：WF-M5-006 经 GPT 收官评审 VERIFIED
（`docs/reviews/M5_006_CLOSING_REVIEW.md`），WORLD E-006
UNBLOCKED。继承 E-004/E-005 全部契约（PhysicsValidated 五
条件、精确几何验证、查询新鲜度、区域代次覆盖、事务零副
作用、四速度策略映射 005 步边界队列、线/角统一策略族）；
不得绕过 M5 正式接口，不得私建物理状态修改旁路。E-006
完成后单独送审，不自动 VERIFIED。

### 20.1 §17.3 映射核对（006 实际交付逐项）

| §17.3 预期映射面 | 006 实际交付 | E-006 映射 |
|---|---|---|
| (a) 胶囊在提交步边界重定位（经 006 正式接口，不直接写角色内部状态） | 005 步边界提交 + `character_on_teleport` 钩子（006 §9：地面状态清除、own velocity 按策略、去穿透在下一角色相位先行） | 服务→适配器→005 队列→钩子，事务契约不变；E-006 补可观测性（Teleported 事件、传送计数、applied own velocity 审计，§20.3） |
| (b) 地面状态重建：提交后第一步由 006 重新判定，传送层不预置结论 | 钩子清 grounded/slope/ceiling/ground_body；下一角色相位探针重判（站立/坡面/空中），Landed/LeftGround 按真实转换发出 | 传送层不预置"已站立"；E6-G2 以解析参考断言重建结果（平地/坡面/空中/陡坡滑移） |
| (c) 角色速度衔接走 E-005 同一策略通道，角色速度语义以 006 交付为准 | 角色速度双层：own velocity（控制器相对速度，策略作用对象）+ carry（地面携带，每相位重导）+ desc velocity（实际速度写回，求解器运动学速度） | §20.2 定义角色速度审计语义：prepare 捕获 own velocity 为策略解析基准；applied 审计 = 提交应用的 own velocity，与 `CharacterState::last_teleport_applied_velocity` 逐项相等 |
| (d) 角色↔动态交互策略在落点重叠情形下的行为以 006 验收为准 | `resolve_character_interaction` Block/Push/GameplayEvent/Ignore + 有界冲量（006 B7/B15/B18） | 落点精确验证对动态候选与角色候选同等判定（穿透→Blocked）；CallerAcceptsRisk 落入重叠后由 006 去穿透/双向阻挡收敛（E6-G2/G4） |
| 角色胶囊检查与 006 实际形状同一来源 | 落点验证使用 Body 注册形状句柄（与控制器 sweep 同一形状、同一 cook 版本） | 不维护第二套角色尺寸；E6-G1 以 Box 角色形状真值阻挡证明同源 |

006 未交付概念（下蹲、攀爬、控制器驱动旋转）不在传送层
发明；角色朝向仍由注册/玩法在步间设定，传送目标朝向经
005 提交应用，控制器 sweep 使用当前朝向（§20.4 探针几何
刷新）。

### 20.2 角色速度审计语义

角色的速度真值分三层（006 §2.1/§4.6）：own velocity（控制
器相对速度，传送策略的作用对象）、carry velocity（地面
携带，每相位由地面体速度+表面速度重导）、desc velocity
（上一步实际位移/dt 写回，求解器用作运动学速度）。E-005
的刚体对照"事件 applied == body_state"对角色不成立
（desc 含 carry 且在提交步角色相位被实际速度覆写），E-006
定义角色对照：

- 适配器 prepare 对已挂载角色捕获 teleport momentum
  （own velocity 去除 grounded stick 法向分量，§20.6-3）
  作为 `current_velocity`（策略解析基准），角速度捕获为
  零（角色角速度玩法所有、求解器按零处理，006 §2.1）；
  筛查结果（`PhysicsScreeningResult`）保持通用语义不变。
- 服务解析的 applied velocity 即提交应用的 own velocity；
  钩子在步边界应用策略后把结果记入
  `CharacterState::last_teleport_applied_velocity`，与服务
  事件/状态审计逐项相等（E6-G3 断言）。prepare 与步边界
  之间无角色相位运行（步边界在下一步相位之前），own
  velocity 在解析与应用之间不变，审计为精确值而非预测值。
- Preserve 保留 own velocity（相对速度）；carry 在新地面
  重导——站在移动平台上 Preserve 传送到静态地面，角色不
  保留平台速度（E6-G3 平台对照）。Set 的竖直分量进入 own
  velocity 后由重力/地面逻辑接管（Set vy>0 为弹道发射，
  E6-G3 解析对照）。Transform 旋转 own velocity（钩子与
  服务解析同 delta、同结果）。
- 提交步动力学子步中 desc velocity 为策略应用值（Set 时）
  或旧实际值（Preserve 时），角色相位后覆写为实际速度；
  一步窗口内的求解器运动学速度与 own velocity 之差仅为
  carry 分量，有界且如实记录于此。
- 离地语义（E-006 补齐）：外部写入的 own velocity 若具
  离开地面的法向分量（v·n>0，Set 竖直发射、Preserve 跳跃
  中传送、向上冲量），角色离地进入空中分支（carry 折入
  own velocity 作动量转移），不被地面电机投影吞掉，snap
  亦不把离地角色拉回；法向分量入地（v·n<0）仍由地面
  投影吸收。跳跃边沿走既有地面跳跃路径，不受影响。

### 20.3 角色感知落点支撑策略

E-004 支撑证明的法线质量阈值 `min_support_up_dot` 缺省
0.8（≈36.9°）与高度场口径对齐；角色可站立坡度由
`CharacterConfig::max_slope_degrees` 定义（缺省 50°）。两
者不一致产生双向误判：45° 坡面角色可站立而验证判
Unsupported 否决；max_slope=30° 的角色在 35° 坡面验证
通过却站不住（滑移）。落点验证本就是 Actor 相对判定
（真实形状、真实足迹），E-006 把支撑质量阈值同样
Actor 化：

- `character_aware_landing_config(world, body, base)`：Actor
  为已挂载角色时，`min_support_up_dot = cos(max_slope)`、
  `max_support_slope_tan = tan(max_slope)`（足迹覆盖坡度
  容差同步）；其余参数（间隙容差、候选上限、搜索）沿用
  宿主配置。非角色 Actor 返回宿主配置原样。
- PhysicsValidated 五条件不变：完整形状精确检查、支撑
  证明（接触+足迹覆盖，阈值取上述 Actor 策略）、区域
  Active 且代次覆盖、新鲜度复核、单次 Overlap 不授予。
  阈值是"支撑对该 Actor 是否足够"的策略参数，与形状/
  足迹同属 Actor 相对量；判定结果记录实际所用阈值
  （`LandingValidationResult::support_threshold_up_dot`），
  审计可追溯。
- Provider 与适配器 prepare 共用同一有效配置（同一
  Actor 同一策略，两路判定一致）。
- 陡于 max_slope 的坡面：验证 Unsupported → RejectIfUnsafe
  命名拒绝、FindSafeLanding 搜索；CallerAcceptsRisk 放行
  后角色按 006 坡面滑移物理滑行（解析加速度对照，
  E6-G2）。搜索候选 Y 解析补齐：精确判定为 Blocked 或
  Unsupported 时以 `physics_resting_y` 重试一次（坡面候选
  在中心 Y 下浮空判 Unsupported 时，静息 Y 给出真实站立
  姿态；搜索顺序与确定性不变）。

### 20.4 角色传送可观测性与朝向刷新

- 新角色事件 `CharacterEventKind::Teleported`：步边界提交
  应用于已挂载角色时由钩子发出（step_index 为应用步，
  point 为落点，`teleport_policy` 记录策略）；事件序为
  Teleported → 同步 Landed（若落地），确定性序不变。
  传送不发出 LeftGround（钩子清地面状态非运动离开）。
- `CharacterState` 新增：`teleports_total`、
  `last_teleport_step`、`last_teleport_policy`、
  `last_teleport_applied_velocity`、`last_teleport_position`，
  及探针几何读数 `probe_footprint_radius_m` /
  `probe_bottom_offset_m`。`PhysicsStats` 新增聚合
  `character_teleports`；角色相位耗时沿用
  `character_phase_ms`（metrics 记录，不作帧预算宣称，
  治理归 M5-PERF-005）。
- 探针几何（footprint/bottom offset）原为挂载时形状局部
  值；朝向改变（传送目标朝向或 `set_body_orientation`）
  后按旋转后包围盒角点重算（bottom = −min_y，footprint =
  max(|x|,|z|)），`set_body_orientation` 对已挂载角色同步
  清地面状态待重探（与 set_body_position 同口径）。
- 跳跃边沿语义：传送不消费不清除 `jump_requested`；提交
  后第一角色相位先重探地面——落地站立则跳跃在落点触发，
  空中则边沿被消费并计数 `jump_requests_ignored`
  （E6-G3 双向断言）。

### 20.5 验收映射（E6-G1..G8，`tests/test_teleport_character.cpp`）

| 组 | 覆盖 |
|---|---|
| E6-G1 角色形状落点等级 | 平地 PhysicsValidated；占用 Blocked 拒绝零副作用（角色状态逐项不变）；45° 坡面角色策略授予+站立、非角色 Actor 同坡面不授予；60° 坡面 Unsupported 拒绝、FindSafeLanding 找到平地；Box 角色形状真值阻挡（同源形状） |
| E6-G2 状态重建 | 传送到地面同一步 grounded、Landed 冲击≈一步重力；空中落点弹道坠落+冲击解析对照；可站立坡面 grounded+坡度读数；陡坡 slope_contact+滑移加速度解析对照；浅重叠去穿透≤skin、深嵌入 stuck 命名、传送脱困恢复；第一步无穿透（PhysicsValidated 落点） |
| E6-G3 速度语义 | 四策略服务级端到端；applied 审计 == last_teleport_applied_velocity 逐项相等；平台 Preserve 不保留平台速度（carry 重导）；Set vy 弹道发射解析对照；Transform 独立 Rodrigues 参考；跳跃边沿跨传送（落地触发/空中忽略计数） |
| E6-G4 动态场景 | 睡眠堆叠落点稳定（堆叠位移有界、无去穿透失败）；Preserve 下坠落点经正式通道唤醒堆叠并收敛；传送后立即推箱（冲量≤cap）；墙后箱阻挡；角色对角色落点 Blocked、CallerAcceptsRisk 后分离≤skin；传送到移动平台携带连续性 |
| E6-G5 流送/保护交错 | 未加载目标等待期间角色继续行走、提交自当前位置；等待中取消零残留（无 Teleported、轨迹连续、保护释放）；重复请求 AlreadyExists 且原请求完成；源区域卸载推迟→提交→迁移→卸载；跨区域传送 home 迁移+BodyMigrated |
| E6-G6 生命周期与故障 | 排队提交后角色 Body 销毁→丢弃计数+Detached；notify_actor_destroyed 等待中取消；自身形状过期 prepare 命名拒绝零副作用；候选形状过期命名失败；等待中 detach 后传送按普通运动学体完成、re-attach 状态重建；直接 set_body_position/orientation 一致性（清地面、探针几何刷新、俯仰 Box 站立高度解析对照）；目标区域未激活不授予 PhysicsValidated |
| E6-G7 独立参考与确定性 | 弹道/滑移/雪地沉陷/平台携带解析参考（不调用生产路径）；脚本场景两跑逐字一致；broadphase worker 1 vs 4 一致 |
| E6-G8 指标与回归 | character_teleports 计数与 Teleported 事件序；character_phase_ms 记录（无预算宣称）；雪地落点沉陷+停止距离组合；全量回归 |

### 20.6 集成修复（E6 测试暴露，四项）

1. **流送就绪与物理代际发布的时序差**：目标区块刚驻留的
   同一帧，服务 prepare 时物理代次尚未发布覆盖该区域，
   验证判 RegionInactive→grade Unknown，服务误报
   LandingRejected（目的地已加载却拒绝）。修复：
   `LandingAssessment::determination_pending` 暂态信号——
   Provider 在 RegionInactive（区域已驻留、代次未发布）
   时置位；服务回 WaitingForStreaming 下一更新重试
   （不重复发 DestinationReady），请求超时仍约束总等待；
   CallerAcceptsRisk 不需判定、直接放行。已判定不安全与
   永久不可判定（NoShape 等）不置位、立即拒绝。
2. **过期候选不可见**：形状过期/未烹饪的体被代次索引
   排除（003 ShapeNotReady），落点验证候选发现看不见
   过期地面/占用者，误判 ClearNoSupport。修复：
   `PhysicsWorld::generation_unavailable_shape_bodies`
   从已发布代次的输入快照合并此类体入精确检查集，
   逐候选判定命名 GeometryMissing（代次绑定、无旁路）。
3. **传送动量剥离 stick**：grounded 时 own velocity 法向
   分量恒为电机 -normal stick（接触维持伪影，非动量）；
   Preserve 若原样保留会伪造落地冲击与法向速度。策略
   输入定义为 teleport momentum（grounded 时去除法向
   分量；空中/坡面滑移时等于 own velocity），
   `CharacterState::teleport_momentum_velocity` 暴露，
   prepare 捕获与钩子应用同源同值，审计逐项相等不变。
4. **拒绝详情透传**：RejectIfUnsafe 的 Unknown 拒绝原
   丢弃 Provider 命名详情；现追加 assessment.detail
   （如 geometry_missing），失败可命名追溯。

### 20.7 已知限制（如实）

- 角色支撑策略阈值在 prepare 时刻由角色配置导出；角色
  配置在事务中途变更时，提交复核沿用既有新鲜度快照
  （姿态/代次/版本），阈值漂移计入 validation_drifts
  观察面，旧判定不复用（下一 prepare 重判）。
- 提交步动力学子步的角色 desc velocity 与 own velocity
  之差为 carry 分量（§20.2），一步窗口有界。
- 休眠区域（home region inactive）中的角色 Body 仍注册
  但控制器休眠（006 §9）；向休眠角色发起传送时 prepare
  按真实状态判定（Body 存在），提交后角色在区域重激活
  前不移动——区域协调归 007/E-007，E-006 只断言休眠
  期间零移动与重激活后状态重建。
- 9 点足迹采样限制（WF-WORLD-002）对角色落点同样适用，
  PhysicsValidated 不宣传为任意地形缺陷数学保证。
- GPU 性能、真实显示器、Windows/macOS 运行时仍
  NOT VERIFIED；帧预算治理归 M5-PERF-005。
