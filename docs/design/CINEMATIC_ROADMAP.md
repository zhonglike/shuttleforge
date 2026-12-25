# WEFTFORGE 电影化路线（Cinematic Roadmap）

登记日期：2026-12-14
依据：所有者决定（2026-12-14）+ GPT 裁决 `WF-CINEMATIC-ROADMAP-001` APPROVED（专属窗口 (13)）
状态：PLANNED（路线登记，未启动实现；不阻塞 M7–M9 主线）

> 转录说明：本文件为裁决要点转录（经主聊转达，非 GPT 回复逐字原文）。
> 原始裁决以窗口 (13) 对话记录为准。

## 一、所有者决定（2026-12-14）

1. 引擎不止于做游戏：扩展**电影化场景制作**能力，可拍类似电影的场景。
2. **区块流式加载为项目级可选**：小型游戏可不选区块加载，大型游戏可选区块流式加载。
3. 电影化路线步骤：
   1. 先请 GPT 出具约 15 分钟剧情的制作方案表（已完成，见第三节）；
   2. 等 M10+ 做完之后，开始制作该 15 分钟视频；
   3. 视频配音使用所有者的 MIMO TTS（API key 已存 Secure Vault），选择**男声**配音；
   4. 最后再做滨海城市和纽约的内容（城市模拟器，未来项目，见既有边界）。

## 二、GPT 裁决要点（WF-CINEMATIC-ROADMAP-001，APPROVED）

- 批准引擎扩展电影化场景制作方向。
- **M9 扩展为 Cinematic Capture**（在 PHOTO MODE 基础上扩展电影化捕获）。
- **M10+ 增加 Cinematic Studio / Sequencer**（时间线/镜头编排）。
- 15 分钟原创短片在 M10+ 完成后制作，之后滨海城市/纽约。
- 区块流式改为项目级可选策略（见第四节）。

## 三、15 分钟短片制作方案表（摘要）

| 项 | 定版 |
|---|---|
| 片名 | 《最后一束回声》（原创） |
| 时长 | 约 15 分钟 |
| 结构 | 7 场 |
| 画幅/规格 | 16:9，4K，24fps |
| 配音 | MIMO TTS 男声（所有者 API key，Secure Vault） |
| 制作时机 | M10+ 完成之后 |
| 后续 | 短片之后做滨海城市/纽约内容 |

注：分场剧情细节以 GPT 方案表原文为准（窗口 (13)），制作启动时再展开为分镜/场景清单；
本登记不虚构未送达的剧情细节。音频交付遵守既有规则：自听门先行、所有者试听为最终裁决。

## 四、World Streaming Policy（区块流式项目级可选）

- 项目级策略开关：`OFF`（小型游戏）/ `ON`（大型游戏），创建项目时选定。
- **旧项目不静默关闭**：已有项目保持原流式行为，策略变更须显式迁移并记录。
- `OFF` 时**不初始化流式调度器**（零调度开销、零后台加载线程），世界按整场景加载。
- `ON` 时沿用既有规范：500 m 区块、`chunk_distance = ceil(euclidean_distance / 500m)`、
  滞回、多加载中心、近程 min 3 / 默认 3–32 / 32 以上按预算、WEFT FAR HORIZON LOD/HLOD。
- 策略属于项目配置，不改变世界/玩法/存档语义（与 L0–L4 呈现分级同一原则）。

## 五、路线图登记（已并入 docs/ROADMAP_ADDENDUM.md，B39）

- M9 PHOTO MODE → 扩展 **Cinematic Capture**。
- M10+ → 增加 **Cinematic Studio / Sequencer**；其后制作《最后一束回声》；
  再后滨海城市/纽约城市内容（独立未来项目边界不变）。
- World Streaming Policy 随项目系统登记为项目级可选。

## 六、TASK_QUEUE 登记条目（已并入 docs/TASK_QUEUE.md，B39）

- `WF-CINEMATIC-001` 电影化路线登记（本文件）— PLANNED，M9/M10+ 阶段展开。
- `WF-CINEMATIC-002` 《最后一束回声》15 分钟短片 — DEFERRED，M10+ 完成后启动，
  MIMO TTS 男声，所有者试听裁决。
- `WF-STREAMING-POLICY-001` World Streaming Policy 项目级可选 — PLANNED，
  OFF 不初始化调度器、旧项目不静默关。

## 七、冲突避让记录

登记时 M7 第三十八批次在同仓运行，本登记当时只新增本文件未提交。
B39 已将第五、六节并入 `docs/ROADMAP_ADDENDUM.md` / `docs/TASK_QUEUE.md`
并随 B39 A 提交入仓。
