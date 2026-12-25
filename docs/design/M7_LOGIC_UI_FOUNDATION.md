# WF-M7-002 逻辑层 + WF-M7-009 UI 基础切片（M7 第二批次）

裁决依据：WF-M7-BATCH1-REVIEW-001（Q2/Q3/Q4/Q5 口径；
任务序 002 逻辑层 → UI 基础/材质/无障碍。编号以准入包
登记为准：UI 运行时 = WF-M7-009，文本排版 WF-M7-003 与
可视化编辑器 WF-M7-010 后续批次；本批交付 009 的运行时
核心切片，不冒充 003/010 完成）。

状态：IMPLEMENTED + 单元测试（tests/test_framework_logic_ui.cpp）；
VERIFIED 待 GPT 批次裁决。Win32 可见窗口依赖验收 NOT
VERIFIED（阶段⑥ PARTIAL/OPEN）。

## WF-M7-002 游戏逻辑层（Q2）

`include/weftforge/framework/logic.h` + `src/framework/logic.cpp`
（weftforge_framework，仅依赖 core）。

- 实体-组件：组件为 schema 描述的字段集（f64/i64/bool/string
  + 默认值），模板以数据定义玩法组件，无需引擎改代码；
  注册期具名拒绝（重复 schema/字段、默认值类型不符）。
- 实体句柄带 generation：销毁后旧句柄为具名 NotFound，
  槽位复用不别名旧句柄。
- 数据驱动规则：条件（组件.字段 比较 阈值）→ 动作
  （SetField/AddField/EmitEvent，同实体）；注册期按 schema
  校验引用与类型；求值按规则注册序 × 实体 index 序确定性
  执行，后规则观察前规则写入；目标组件缺失时跳过写入
  （不伪造），事件入队可 drain。
- 存档序列化：版本化文本（wf_logic_save 1），schema 不内嵌
  （加载方先注册同一 schema，模板元数据契约）；未知组件/
  字段/类型不符/截断/版本不符均具名 ParseError；先建
  scratch 世界全成功才提交，损坏存档不半替换活状态；
  往返字节稳定。
- 脚本层：后置裁决，未引入、非硬依赖（Q2）。

## WF-M7-009 UI 基础切片（Q3/Q4/Q5）

`include/weftforge/framework/ui_foundation.h` +
`src/framework/ui_foundation.cpp`。

- Q3 UI 独立材质小体系：glass/metal/paper/flat 参数模型
  （tint/opacity/blur/roughness/corner/border）+ 具名校验
  （blur 仅 glass；全不透明无 blur 的 glass 给 warning）；
  与世界材质只共享色彩管理/合成口径，参数模型与渲染器
  无关。材质参数不取 L0–L4 画质档输入（UI 不降级）。
- Q4 无障碍：WCAG 相对亮度/对比度；enforce_text_contrast
  最小调整前景色达地板（4.5 AA / 高对比 7.0），不可达
  （中灰底 7:1）具名 Unavailable 不假装达标；
  AccessibilitySettings ui_scale 钳制 0.75–2.0、focus_visible；
  焦点导航单模型供键鼠（方向键/Tab）与手柄（十字键/肩键）
  共用：方向移动取同向最近（主轴+2×交叉轴），禁用项跳过，
  方向移动不静默环绕，Next/Previous 环绕为设计语义；
  屏幕阅读器仅预留登记，M7 不支持、不宣称。
- 锚点布局：anchor 分数 + 像素偏移 × ui_scale 确定性求解，
  min 尺寸；非法 anchor 具名拒绝。
- Q5 计量机制：UiCostMeter 单独计量 UI 帧成本，超限帧
  计数并具名（ui_frame_ms>budget）；数值预算不在此设定，
  待基准实测裁决。

## 未做（明示）

文本排版（003）、UI 绘制管线与组件库完整集、可视化编辑器
与 7 类设计模板（010）、UI 性能数值门、Win32 可见窗口
输入/DPI/swapchain 验收（NOT VERIFIED，阶段⑥）。
