# Shuttleforge × ADNL 接入规格（第五十一刀，2026-12-26）

## 范围（所有者定版）

- 本刀只做**接入接口预留**：感知输入 / 动作输出 / 记忆读写
  三口 + 轨迹事件日志格式，纯接口 + mock 测试。
- **不接真脑**（ADNL 主个体不在本仓库运行）、**不做训练
  管线**、**个性化训练后置**：`AdnlSessionConfig` 里
  training/personalized_training 开关本刀恒拒绝开启
  （`training_postponed_interface_only_this_cut`）。
- 接口头文件：`include/weftforge/runtime/adnl_bridge.h`
  （header-only，命名空间 `wf::adnl`），测试
  `tests/test_editor_shell_adnl51.cpp` 单 TU 实跑。

## 红线（不可谈判）

1. **检查点与记忆永不公开**：个体的 checkpoint/memory 不进
   公开仓、不进公开发布、不做研究分享导出。
   `authorize_export()` 对 PublicRelease/ResearchShare 且
   含检查点或记忆的请求恒拒绝
   （`denied_checkpoint_memory_never_public`）；只有
   PrivateBackup 允许。`Provenance.checkpoint_public` 为
   true 直接校验失败。公开仓只放引擎/接口代码本身。
2. **Provenance 分开记账**：`SourceKind` 分 Native（原生
   发育）/ ImportedBase（导入基座，必须写 base_model 与
   license）/ ScaffoldOrgan（脚手架器官）/ Mock。导入能力
   不得报成原生发育；Native 不得挂 base_model 冒充；
   mock 必须标 Mock，不得报成真脑。
3. **同一个体连续性**：记忆不得静默重置/淘汰/换人。
   `InMemoryMemoryStore` 满时拒绝写入
   （`memory_store_full_no_silent_eviction`），不淘汰旧
   记忆；克隆/新种子只作对照，不替换主个体（ADNL 侧定版，
   本接口不提供 reset/swap 操作）。
4. 记忆可见性只有 `PrivateAgent` 一个枚举值，按构造不可
   公开；轨迹日志只记摘要，不记记忆全文与检查点内容。

## 三口接口

### 感知输入（引擎 -> ADNL）

`ScenePercept`：tick、时间、scene_id、agent 位姿、
`EntityPercept[]`（id/kind/label/位置/半径/interactable/
visible）、`PerceptEvent[]`（Speech/Sound/Touch/
WorldChange/TaskHint/System，来源实体、文本、位置、
salience 0..1）、Provenance。全部结构化数据，不传像素/
帧缓冲（视觉器官路线另行定版，不在本接口冒充）。
校验：非有限浮点、salience 越界、超长文本具名拒绝。
`IPerceptionSource::next_percept()` 为引擎侧实现口。

### 动作输出（ADNL -> 引擎）

`ActionIntent`：Wait / MoveTo / LookAt / Interact / Speak
（对话意图）/ UseItem；target_entity、target_position、
text、speed_scale（0..2）、confidence（0..1）、rationale。
校验：Interact/UseItem 必须有目标、Speak 必须有文本、
目标必须在当前感知场景内（防幻觉目标）。引擎侧
`IActionSink::submit()` 验收后执行，拒绝具名返回。
动作是**意图**不是直接控制：寻路/动画/物理由引擎执行，
接口不承诺个体已具备相应运动能力。

### 记忆读写

`IMemoryStore`：`write(MemoryRecord)`（Episodic/Semantic/
Procedural，importance 0..1，created_tick，Provenance，
PrivateAgent）返回 id 或具名错误；`read(MemoryQuery)`
按关键词/类型过滤、importance 降序、limit 截断。
本刀实现仅内存 mock（`InMemoryMemoryStore`），持久化格式
与 ADNL 侧检查点体系对接是后续工作，未做不得宣称已接。

### Agent 口与 mock

`IAdnlAgent::step(percept, memory) -> ActionIntent` +
`provenance()`。`MockAdnlAgent` 确定性规则（听见语音 ->
写情景记忆+Speak 意图；最近可交互物 -> MoveTo/Interact；
无感知 -> Wait），只证明三口通路，provenance=Mock，
**不是脑、不是发育证据**。`RecordingActionSink` 记录
已验收动作供测试。

## 轨迹事件日志格式

JSONL，一行一事件：
`{"seq":1,"tick":7,"kind":"percept|action|memory_write|system","summary":"...","prev_hash":0,"hash":123}`

- seq 1 起严格递增；hash 为 FNV-1a64（canonical 串
  `seq|tick|kind|summary|prev_hash`），prev_hash 链式
  防篡改/重排，`TrajectoryLog::verify()` 重导校验。
- summary 只写摘要（如 `move_to target=2`），不写记忆
  全文、检查点标识细节或私人内容；字符串 JSON 转义。
- 用途：复盘个体经历与引擎事件对齐；日志本身按私人数据
  对待，不随公开仓发布真实轨迹。

## 后续接入顺序（预留，未做）

1. 引擎侧真感知源：从场景/ECS 导出 EntityPercept 与事件
   （先只读、限频、带 provenance），mock 换真源时接口不变。
2. 动作执行器：MoveTo 接寻路、Interact 接交互系统、Speak
   接对话 UI；每步轨迹日志落盘（私人目录）。
3. ADNL 侧真个体经进程间通道接入（检查点/记忆留在 ADNL
   侧，引擎只见三口数据）；个性化训练仍后置，等所有者
   另行定版。
4. 任何公开演示只展示接口与 mock，或经所有者批准的脱敏
   摘要；检查点/记忆/真实轨迹永不公开（红线 1）。

口径不变：carrier 0/4、template 0/7、READY NONE、真实 GPU
NOT_VERIFIED、formal 0；ADNL 真脑 NOT_CONNECTED。
