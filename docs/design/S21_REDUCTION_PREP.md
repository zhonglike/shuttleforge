# S21 削减预备：精确 reserve 补丁草案与影响面分析（WF-M6-002）

状态：**预备草案，未实施**。等 GPT 归因评审批准后实施
（归因表 `docs/evidence/m6_s21_attribution.md`：Windows
458,335 B 超门 451,072 B；主导项 +13,422 B 为序列化相关
缓冲的 vector/string 容量增长路径差，MSVC 1.5× vs
libstdc++ 2×；内容差 +117 B 不可削减；小桶差约 +455 B）。
本文件只落盘补丁草案与影响面，不改生产代码。

## 1. 峰值缓冲盘点（代码核查，基线 57ee43c）

S21 窗口（64 chunk 存档）内峰值时刻存活的大缓冲逐项
核查增长方式：

| 缓冲 | 位置 | 现状 | 增长路径差嫌疑 |
| --- | --- | --- | --- |
| chunk 序列化输出 `Writer::out` | `physics_save_format.cpp:767` `w.out.reserve(total)` | 已精确 reserve（total 由条目数×定长记录算出） | 无（两平台容量=total；桶差 +39 为内容差） |
| 物理头序列化输出 | `physics_save_format.cpp:215` `w.out.reserve(total)` | 已精确 reserve | 无 |
| 捕获 bodies 向量 | `physics_world.cpp:1257` `state.bodies.reserve(homed)` | 已 reserve（homed=本区身体数） | 无（308,000 B 桶差 +39 为内容/布局差） |
| 捕获 warm_entries 向量 | `physics_world.cpp:1363` `reserve(homed_entries)` | 已 reserve | 无 |
| 捕获 persistent_points 向量 | `physics_world.cpp:1411` `push_back` 循环 | **未 reserve**（逐点 push_back 增长） | 有：200 B/条，增长中间容量两平台不同 |
| 快照 snapshot.bodies | `physics_world.cpp:3169` `reserve(ids.size())` | 已 reserve | 无 |
| 世界头 JSON 文本 | `world_save.cpp:333` `header_to_json(header).dump(2)` | nlohmann dump 内部 string 增长 | 有：64 chunk 清单 JSON 约 15–23 KB，1.5×/2× 增长容量差与 22,791/15,207 桶吻合 |
| chunk 内容 JSON 文本 | `world_save.cpp:376` `chunk_to_json(...).dump(2)` | 同上，每 chunk 一次 | 有：小桶差来源之一 |
| `order` 索引向量 | `physics_save_format.cpp:708` 定长构造 | 精确 | 无 |
| `chars` 指针向量 | `physics_save_format.cpp:722` push_back | 未 reserve，量级 ≤ 身体数×8 B | 小（≤4 KB 桶内） |
| 描述符条目向量（保存路径组装） | `physics_save.cpp` 描述符收集 | 逐项 push_back（待实施时逐行核） | 小–中（条目数=形状数，S21 场景形状少） |

结论：增长路径差的主导嫌疑为 **JSON dump 字符串** 与
**persistent_points 向量**；其余大缓冲已精确 reserve，
与桶表（98,304/393,216 桶仅 +39 内容差）一致。

## 2. 补丁草案（批准后实施，逐项单独提交）

### P-1 persistent_points 精确 reserve（低风险）

`physics_world.cpp` 捕获路径 persistent_points 填充前，
以 solver 持久点缓存中 homed 点数 reserve（与
warm_entries 的 `homed_entries` 同法计数）。改动面：
1 处 reserve 调用；行为零变化（容量不影响内容）。

### P-2 JSON 文本精确容量（主削减项）

`header_to_json(...).dump(2)` 与 `chunk_to_json(...).dump(2)`
的产物字符串容量由 nlohmann 内部增长决定。草案二选一：

- **P-2a（推荐）**：dump 后 `shrink_to_fit` 不可取
  （峰值发生在增长途中，shrink 只降事后容量）。改为
  预估尺寸后以 `std::string` + 自定义输出适配器
  预分配：nlohmann `dump` 无 reserve 入口，须改用
  `json::serializer` 写预留缓冲，或先以
  `dump()` 测长再二次写入预留 string（多一次序列化
  CPU，存档路径可接受；字节输出不变）。
- **P-2b**：手写清单 JSON 序列化（字段固定），
  `reserve` 精确估算（条目数×单条上界）。改动面大、
  字节兼容风险高，不推荐。

预期：JSON 缓冲两平台容量一致（=内容长度或预估上界），
22,791/15,207 桶差消失，Windows 峰值下降约 13 KB 量级，
回到门内（余量约 6 KB）；Linux 峰值同步下降或持平。

### P-3 chars 指针向量 reserve（顺带）

`physics_save_format.cpp:722` 以 bodies 中 character
计数 reserve。量级小，与 P-1 同批。

### P-4（备选叠加）序列化缓冲跨 chunk 复用

64 chunk 逐个序列化各自分配 Writer 缓冲；复用同一
缓冲（clear 后 reserve 新 total）消除重复增长与
分配次数。不改变峰值单缓冲容量，只在 P-2 后仍超门
时叠加。

## 3. 影响面分析

- **存档字节兼容**：P-1/P-3 只改容量不改内容，字节
  不变（S24/兼容复验仍须跑）。P-2a 二次写入须逐字节
  与现 dump 输出比对（同输入 dump 两次字节一致为
  nlohmann 确定性前提，实施时以测试断言）。
- **S21 验收口径不变**：门 451,072 B 不放宽；验收=
  Windows Release ≤ 门 ×3 次稳定、Linux 不回退、
  64/2 chunk 独立性断言保持、全量回归。
- **性能**：P-2a 多一次 JSON 序列化（64 chunk 清单
  约 23 KB，微秒级）；P-1/P-3 为纯容量预留，无
  运行时回退。
- **风险**：P-2a 若预估上界小于实际长度仍会增长
  （退化为现状，不劣化）；预估须以条目数×单条上界
  + 固定开销计算并留断言（实施时以桶表复测验证
  容量=预估）。
- **不削减项**：内容差 +117 B（Windows 路径字符串）
  与小桶差约 +455 B 不在草案内；P-2 后预计 Windows
  峰值约 445 KB，余量约 6 KB，小桶差不构成超门。

## 4. 实施顺序（批准后）

1. P-1 + P-3（容量预留批）→ Linux S21 复测（峰值
   不回退）→ windows-test-host Windows S21 复测（桶表对差）。
2. P-2a（JSON 精确容量批）→ 双平台 S21 复测 ×3 →
   字节兼容（S24 + 既有存档加载）→ 全量回归。
3. 仍超门才评估 P-4 或预算政策复审（GPT 处置）。
