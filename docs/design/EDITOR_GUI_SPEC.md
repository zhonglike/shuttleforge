# Shuttleforge 编辑器 GUI 规格（第五十一刀，2026-12-26）

## 所有者定版目标

- 编辑界面对标 Unreal Editor（UE）的布局与工作流习惯。
- 功能完整度**长期目标**超过 UE4 / UE5 / Unity 6。
- 这是目标，不是现状宣称：当前完整度远低于三者，差距清单见下，
  不得对外宣称已超越或已对等。

## 现状盘点（本刀实查）

- Dear ImGui **已 vendored**：`third_party/imgui/`，版本 1.91.9b，
  MIT（LICENSE.txt 在树内），含 core/draw/tables/widgets 四个 TU，
  CMake 目标 `weftforge_imgui`（editor-only，游戏目标不链接）。
- vendored 的是 **main 分支，无 docking 分支**：`imgui.h` 内无
  `DockSpace`，即没有 UE 式拖拽停靠/标签页合并。要真 docking
  需换 docking 分支 vendored 或自研停靠层（二选一，待裁决，
  本刀不擅自换第三方版本）。
- 已有真实编辑器应用（非空壳）：`apps/editor/main.cpp` +
  `src/editor/editor_app.cpp`（约 2000 行），面板有菜单栏、
  Hierarchy（场景树，拖拽改父级/重命名/隐藏/锁定/右键菜单）、
  Viewport（场景渲染+gizmo W/E/R+框选）、Inspector（变换/材质
  字段）、Asset Browser、History、StatusBar、Minimap、
  Physics Observatory；文档模型/命令栈 undo-redo/工程存取在
  `weftforge_editor_core`。
- 本刀无头实跑既有二进制（build-clean，2026-12-12 构建）：
  Vulkan llvmpipe **软件渲染**，3 帧 present 成功、validation
  0 错误、截图落盘，布局为 Hierarchy 左 / Viewport 中 /
  Inspector 右 / Asset Browser+StatusBar 底。截图中文字呈块状
  （字体图集在该旧二进制截图路径下未正确呈现），属已知差距，
  不得用该截图宣称文字渲染正常。
- VM 无 DISPLAY：**真实窗口 GUI NOT_VERIFIED**；X11/Win32 后端
  代码在平台层存在，未在本刀真机开窗验证。真实 GPU
  NOT_VERIFIED（llvmpipe 软件）。

## 本刀交付：布局数据模型 + 面板模型 + 窗口抽象

`include/weftforge/editor/editor_shell.h`（header-only，无
ImGui/GPU 依赖，单 TU 测试 `tests/test_editor_shell_adnl51.cpp`）：

- UE 式布局：MenuBar/Toolbar 顶、Viewport 中央、Outliner+
  Details 右列上下分、Content Browser+AICL 面板底行、
  History/Minimap/Physics 浮动；另保留
  `shuttleforge_current_layout()` 预设对应现有 EditorApp 布局
  （Hierarchy 左、Inspector 右、Asset Browser 底、无工具栏、
  无 AICL 面板）。
- 确定性 zone 求解器：多分辨率/DPI 下矩形无重叠、最小尺寸
  具名报错、隐藏面板回收视口空间；布局文本序列化往返严格
  校验（未知面板/zone/重复具名拒绝）。
- Outliner 模型：DFS 行、展开集、文本过滤保留祖先（UE 搜索
  行为）、选择标记、孤儿节点回根不丢。
- Details 模型：Actor/Transform/Rendering/Material 分类属性
  行（Bool/Float/Int/String/Vec3/Color/AssetRef），编辑值
  校验（只读拒绝、NaN/inf 拒绝、元数校验）。
- Content Browser 模型：扩展名分类（.aicl/.aijs 同为 Script）、
  文件夹派生、当前夹非递归浏览、搜索递归、类型过滤、面包屑。
- Viewport 占位状态：PlayMode 状态机（Edit/PIE/Paused/
  Simulate 合法转移）、gizmo 模式、相机速度范围校验。
- AICL 面板模型：脚本列表（仅 .aicl/.aijs、去重）、日志环
  缓冲；**A3 在线未授权**，`authorize_online()` 恒拒绝
  （AiOnlineDenied），面板只做离线状态。
- 窗口抽象 `IEditorWindow` + `HeadlessEditorWindow` mock：
  caps 如实标注（非真实窗口、软件渲染、真实 GUI
  NOT_VERIFIED），事件注入/present 计数可测。

命名映射（UE -> 现有 EditorApp）：Outliner=Hierarchy，
Details=Inspector，Content Browser=Asset Browser，
Viewport=Viewport，Toolbar=（尚无），AICL Panel=（尚无，
本刀只有数据模型，未接进 EditorApp 绘制）。

## 差距清单（对 UE4/UE5/Unity 6，如实）

**当前口径以第一百刀复评版为准**：
`include/weftforge/editor/editor_uegap100.h`（29 项：
rendered_headless 18 / partial 7 / missing 2 /
not_verified 2，blocking 3；claims_superior /
claims_parity 恒 false，publish_claim 具名拒绝，
rendered_headless 仍至少 medium gap）。第七十三刀
`editor_uegap73.h`（24 项）保留为历史记录。下表为
第五十一刀快照，仅作沿革，不再代表现状。

复评依据（2026-12-26 实查）：65 面板真渲染
implemented 65/65、stub 0（`editor_panels76-86.h`）；
整窗 docking 种子 + 核心面板组合一帧 headless 渲染
（`editor_whole87.h` / `editor_window75.h`，真拖拽/
浮动窗 NOT_VERIFIED）；快捷键 29 条全覆盖 dispatch
executed 29、no-backend 0（`editor_actions94.h`，
真按键 NOT_VERIFIED）；Mac X1–X5 脚本层齐
（`tools/mac-xcode/`，见 `MAC_XCODE_METAL_PLAN.md`，
Mac 真机全 NOT_VERIFIED）。

缺口优先级（blocking 优先，复评表 priority 字段）：
1. 真实窗口真机验收（Windows/Mac 开窗）NOT_VERIFIED；
2. 真实 GPU NOT_VERIFIED（llvmpipe 软件渲染）；
3. 正式资产 formal 0（占位图标/资产）；
4. Mac MoltenVK / 原生 Metal 后端真机帧；
5. Mac Xcode 工程/调试/.app 打包真机回数。
其后为 PIE 运行时、蓝图编译调试、粒子实时预览、
插件市场（missing）等 large 项。口径不变：carrier
0/4、template 0/7、READY NONE、真实 GPU
NOT_VERIFIED、formal 0、A3 未授权。

| 能力 | UE5/Unity6 | Shuttleforge 现状 |
|---|---|---|
| 拖拽停靠/标签合并/多窗口 | 有 | 无（ImGui main 分支；本刀只有布局数据模型） |
| 多视口（透视+正交四分屏） | 有 | 单视口 |
| Play In Editor / Simulate | 有 | 状态机模型有，运行时接线未做 |
| 蓝图/节点图编辑器 | UE 蓝图、Unity Visual Scripting | 无（AICL 文本脚本为主） |
| 材质编辑器（节点） | 有 | 仅 Inspector 数值字段 |
| Sequencer/动画编辑 | 有 | 无 GUI（Timeline 数据层在引擎侧） |
| 粒子编辑（Niagara/VFX Graph） | 有 | 无 |
| 地形/植被笔刷 | 有 | 无 GUI |
| Content Browser 缩略图/拖放导入 | 有 | 列表+模型有，缩略图/拖放导入未全 |
| Details 自定义/多选混合值 | 有 | 单选属性行模型 |
| Outliner 列/过滤器/文件夹演员 | 有 | 树+过滤模型，列未做 |
| 源代码管理集成 | 有 | 无 |
| 插件/扩展市场 | 有 | 无 |
| 性能分析器 GUI | 有 | Physics Observatory 部分 |
| 本地化/无障碍 | 有 | 未做（中文 HUD 在游戏侧） |
| 真实窗口真机验证 | — | NOT_VERIFIED（无头 VM） |
| 截图文字渲染 | — | 旧二进制截图呈块状，待修/复验 |

## 后续顺序建议（不预支完成）

1. EditorApp 绘制层改读 `editor_shell` 布局求解结果（先当前
   预设零视觉变化，再 UE 预设可切换），AICL 面板真绘制
   （离线状态，A3 仍关）。
2. 修截图字体图集呈现并复验；有显示环境时真开 X11/Win32
   窗口留证（Windows/macOS 真机），在此之前 GUI 窗口恒
   NOT_VERIFIED。
3. docking 方案裁决（换 ImGui docking 分支 vs 自研停靠层），
   含第三方许可证/版本锁定记录。
4. PIE 接线、Content Browser 缩略图+拖放、Details 多选。

口径不变：carrier 0/4、template 0/7、READY NONE、真实 GPU
NOT_VERIFIED、formal 0。
