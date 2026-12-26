# Shuttleforge 编辑器真机验收清单（第八十八刀 B 组）

> 状态：**NOT_VERIFIED**。本清单与配套脚本
> （`build_run_windows.ps1` / `build_run_macos.sh`）由第八十八刀
> B 组准备，**脚本未在真机跑过**：VM 无 DISPLAY，Windows 节点
> 当时在做其他复验、另一台机器在跑 M7 canonical，均未占用。
> 第八十六刀口径：65 面板 implemented 65/65、stubs 0；
> 第八十七刀整窗 headless 证据（`editor_whole87.h`）是软件
> 光栅 PNG，不是真机截图。真窗口 GUI、真点击、真实 GPU
> 一律 **NOT_VERIFIED**，直到有人在真机按本清单逐项填完。
> 口径不变：carrier 0/4、template 0/7、READY NONE、
> 真实 GPU NOT_VERIFIED、formal 0；A3 未授权不做、
> AiPolicy 不放宽。

## 0. 怎么跑

| 平台 | 命令 | 预期 |
|---|---|---|
| Windows（可见桌面会话） | 在可见 PowerShell 里 `.\tools\editor-acceptance\build_run_windows.ps1` | VS2022/MSVC、Release、`/W4 /WX`（`WF_WERROR=ON`）、`WF_BUILD_EDITOR=ON`、`WF_ENABLE_AICL=ON` 构建 `weftforge_editor_app`（产物 `weftforge_editor.exe`），随后 `--win32 --width 1920 --height 1080` 开**可见窗**；关窗结束。日志落 `build-editor-acceptance-win\acceptance-logs\` |
| macOS | `./tools/editor-acceptance/build_run_macos.sh` | Xcode CLT clang、Release、`-Wall -Wextra -Wpedantic -Werror` 同选项构建；默认 `--cocoa --width 1920 --height 1080` 开**原生 Cocoa 可见窗**（NSWindow + CAMetalLayer，第九十刀 B 组接线）；`WF_ACCEPT_MAC_HEADLESS=1` 为 headless smoke + 截图（见下缺口） |

已知缺口（预标，验收时记录实际，不要改判为通过）：

- **macOS Cocoa 后端已接线、真机未跑**：第八十九刀落地
  NSWindow + CAMetalLayer 后端（`src/editor/cocoa_window.mm`，
  CMake 仅 APPLE），第九十刀 B 组接线
  `wf::WindowBackend::Cocoa`（`create_window` 工厂 APPLE
  分支走桥接、非 APPLE 具名拒绝
  `CocoaBackendRequiresApple`）与编辑器 `--cocoa` 参数
  （`--help` 已列）。但 Mac 编译、真窗、真点击、
  CAMetalLayer drawable、真实 GPU 一律 **NOT_VERIFIED**
  （准备 VM 无 Mac/Xcode），Mac 可见窗行在真 Mac 运行
  通过前仍记 `BLOCKED MacCocoaWindowBackendMissing`，
  验收缺口不因源码落地关闭。当前预期阻塞点：RHI 对
  Cocoa swapchain 具名拒绝 `CocoaMetalSurfaceNotWired`
  （VK_EXT_metal_surface 未接），脚本以退出码 25 记录
  BLOCKED；验收时记录窗口是否在拒绝前出现。若装了
  XQuartz 且 CMake 找到 X11，可
  `WF_ACCEPT_MAC_X11=1 ./tools/editor-acceptance/build_run_macos.sh`
  开 X11 窗，必须标注 X11、不得冒充原生 Cocoa / Metal。
  Metal / MoltenVK 呈现 NOT_VERIFIED。
- **布局 ini 未接真窗**：`src/editor/ui_context.cpp` 设
  `io.IniFilename = nullptr`（确定性布局、无设置文件）。
  §5 的 ini 保存/重启恢复大概率 FAIL/BLOCKED，数据层
  （`editor_layout_persist53.h`、whole87 可见性持久化）
  已 headless 验证不等于真窗已接。
- **快捷键真窗只接子集**：29 项表（`editor_shortcuts73.h`）
  与 whole87 分发接线是 headless 证据；`EditorApp::handle_shortcuts`
  真窗路径目前只处理 Ctrl+S / Ctrl+Z / Ctrl+Y / Delete /
  W / E / R / F 一带。§4 其余项无反应记
  `FAIL ShortcutNotWiredInRealApp:<action_id>`，不要因为
  headless 过了就勾 PASS。
- **CJK 字形未入图集**：内嵌 ProggyClean 无 CJK 字形，
  系统字体探测（`editor_cjk_font53.h`）未合并进 atlas。
  §7 中文显示缺字是已知缺口，记录原样。

前置（脚本会具名拒绝并给退出码，见脚本头注释）：
CMake ≥ 3.24；Windows 需 VS2022 C++ 工作负载；两平台都需
Vulkan SDK（`find_package(Vulkan REQUIRED)` +
`glslangValidator` 必需，Mac 为带 MoltenVK 的 SDK 并设
`VULKAN_SDK`）与字面名 `python3`（shader embed 步骤调用）。

记录头（每次真机运行先填）：

```text
date/time (with timezone):
machine / OS version:
display resolution / scaling (DPI):
GPU / driver (as reported by the OS, not assumed):
git revision (script log line git_revision=):
build config: Release, WF_BUILD_EDITOR=ON, WF_ENABLE_AICL=ON, WF_WERROR=ON
script + exit code + log file name:
scene/project opened (or "none - empty start"):
tester:
```

## 1. 启动与整窗（先于逐面板）

- ☐ 窗口在桌面上**可见**打开（Windows `--win32`；Mac 见
  BLOCKED 预标），标题为编辑器窗，不是黑屏/白屏/闪退。
- ☐ 默认布局：菜单栏 + 工具栏在上，Viewport 中央，
  Hierarchy 左、Inspector 右，Asset Browser 左下、AICL
  右下，状态栏在下；五默认可见窗齐（`outliner_drag` /
  `details_extract` / `viewport_panel` / `content_thumb` /
  `script_vm`）。
- ☐ 状态栏/日志无 `(stub)` 后缀面板；View 菜单无 stub 项
  （implemented 65/65、stubs 0 的真窗对照）。
- ☐ 缩放窗口（拖边框到约 1280x720 再回 1920x1080）：
  DockSpace 跟随、无面板飞出屏幕、无崩溃；DPI 缩放
  100%/125%/150% 各看一次（能改才测，改不了记 BLOCKED
  并写原因），文字不糊成不可读（见 §7）。
- ☐ 最小化/还原、失焦/回焦各一次：回来后仍可点击，
  无 validation error 刷屏；日志里
  `frames_presented=... validation_errors=0`，关窗后
  `WEFTFORGE_EDITOR_OK` 且脚本退出码 0。validation
  errors > 0 时脚本退出码 23（编辑器 2），整轮记 FAIL
  并附首条 validation error。

## 2. 65 面板逐项（与注册表 1:1）

来源：`include/weftforge/editor/editor_registry73.h`
`default_registry()` 全量 65 项（第 51–72 刀），下表顺序
即注册表顺序；`verify_checklist.py` 与
`test_editor_acceptance88.cpp` 断言本表与注册表 1:1、
implemented 65/65、stubs 0。每项动作固定三步：
**①按「打开」列勾选打开**（窗标题应为注册表标题，默认
可见五窗为窗名）→ **②点/改「关键控件」列至少一个控件**
（按钮点一次、数值改一次、行选中一次；非法值应具名拒绝
且原值不变）→ **③看「空状态」列**（空时具名空状态、
不伪造行；有数据时与数据一致）。三步全过才 PASS；
开不开/点不动/空状态造假记 FAIL 并写面板 id + 现象；
被已知缺口挡住记 BLOCKED + 缺口名。逐项开完后取消勾选
关闭，确认 View 菜单勾选状态同步。

| # | panel_id | 面板（类别，刀，头文件） | 打开（点击路径） | 关键控件 | 空状态 / 具名拒绝 | 结果 |
|---|---|---|---|---|---|---|
| 1 | `shell` | Editor shell layout（Core，第51刀，`editor_shell.h`） | View > Core > Editor shell layout（勾选打开，再取消勾选关闭） | 布局区/停靠区行、UE 默认布局与当前布局切换；关键词 `layout docking outliner details ue` | 无面板行时具名空状态；不伪造停靠结果 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 2 | `panels_data` | Panel data adapters（Core，第52刀，`editor_panels_data.h`） | View > Core > Panel data adapters（勾选打开，再取消勾选关闭） | ECS 绑定/适配器行、数据源选择；关键词 `ecs binding adapters data` | 无绑定时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 3 | `cjk_font` | CJK font gap plan（Interface，第53刀，`editor_cjk_font53.h`） | View > Interface > CJK font gap plan（勾选打开，再取消勾选关闭） | 系统字体候选探测、覆盖范围行；关键词 `font cjk glyph text chinese` | 缺字体/缺覆盖具名拒绝；CJK 字形缺口明示（见 §7） | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 4 | `details_extract` | Details field extractor（Scene，第53刀，`editor_details_extract53.h`） | View > Scene > Details field extractor（默认可见，窗名 Inspector；先关再开各一次） | Inspector 字段行（默认可见窗 Inspector）；关键词 `details inspector fields` | 未选中对象时具名空状态，不显示假字段 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 5 | `layout_persist` | Layout persistence（Core，第53刀，`editor_layout_persist53.h`） | View > Core > Layout persistence（勾选打开，再取消勾选关闭） | ini 版本/文件名、保存与解析控件；关键词 `ini layout dockspace save` | 无 ini 时具名状态；版本不符具名拒绝（见 §5） | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 6 | `viewport_scene` | Viewport scene wiring（Viewport，第53刀，`editor_viewport_scene53.h`） | View > Viewport > Viewport scene wiring（勾选打开，再取消勾选关闭） | 接线状态、帧描述符提交、画布预览；关键词 `viewport render scene frame` | 未接线（无场景/相机/零矩形）具名空状态；重复/倒退/跳号帧具名拒绝 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 7 | `actions` | Menu toolbar actions（Core，第54刀，`editor_actions54.h`） | View > Core > Menu toolbar actions（勾选打开，再取消勾选关闭） | 菜单/工具栏动作行、启用状态；关键词 `menu toolbar action registry` | 无动作时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 8 | `content_thumb` | Content thumbnails（Content，第54刀，`editor_content_thumb54.h`） | View > Content > Content thumbnails（默认可见，窗名 Asset Browser；先关再开各一次） | Asset Browser 缩略图格（默认可见）；关键词 `content browser thumbnail placeholder` | 无资产时具名空状态；占位图须标 placeholder | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 9 | `selection_details` | Selection details link（Scene，第54刀，`editor_selection_details54.h`） | View > Scene > Selection details link（勾选打开，再取消勾选关闭） | Outliner 选中与 Details 联动行；关键词 `selection outliner details linkage` | 无选中时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 10 | `viewport_panel` | Viewport panel texture（Viewport，第54刀，`editor_viewport_panel54.h`） | View > Viewport > Viewport panel texture（默认可见，窗名 Viewport；先关再开各一次） | Viewport 纹理区（默认可见）、重开按钮；关键词 `viewport vulkan texture panel` | 关闭/不可用时具名状态（Viewport closed/unavailable） | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 11 | `content_import` | Content import queue（Content，第55刀，`editor_content_import55.h`） | View > Content > Content import queue（勾选打开，再取消勾选关闭） | 导入队列行、添加/导入控件；关键词 `import content browser pack` | 队列空时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 12 | `details_writeback` | Details writeback undo（Scene，第55刀，`editor_details_writeback55.h`） | View > Scene > Details writeback undo（勾选打开，再取消勾选关闭） | 字段编辑、Undo/Redo 控件；关键词 `details edit undo redo` | 无可写字段时具名空状态；非法编辑事务性拒绝 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 13 | `outliner_drag` | Outliner drag reorder（Scene，第55刀，`editor_outliner_drag55.h`） | View > Scene > Outliner drag reorder（默认可见，窗名 Hierarchy；先关再开各一次） | Hierarchy 树（默认可见）、拖拽排序；关键词 `outliner drag reorder tree` | 空场景时具名空状态；拖拽后顺序与树一致 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 14 | `viewport_camera` | Viewport camera（Viewport，第55刀，`editor_viewport_camera55.h`） | View > Viewport > Viewport camera（勾选打开，再取消勾选关闭） | orbit/pan/zoom 数值、gizmo 模式；关键词 `camera orbit pan zoom` | 无选中时 gizmo 增量具名拒绝；钳制须报告不静默 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 15 | `material_graph` | Material graph（Rendering，第56刀，`editor_material_graph56.h`） | View > Rendering > Material graph（勾选打开，再取消勾选关闭） | 材质节点/连线、参数行；关键词 `material node graph shader` | 空图时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 16 | `node_graph` | Blueprint node graph（Scripting，第56刀，`editor_node_graph56.h`） | View > Scripting > Blueprint node graph（勾选打开，再取消勾选关闭） | 蓝图节点/引脚、添加节点；关键词 `blueprint node graph pins` | 空图时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 17 | `sequencer` | Sequencer timeline（Animation，第56刀，`editor_sequencer_panel56.h`） | View > Animation > Sequencer timeline（勾选打开，再取消勾选关闭） | 时间线轨道、播放/关键帧控件；关键词 `sequencer timeline tracks` | 无轨道时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 18 | `anim_blueprint` | Animation blueprint（Animation，第57刀，`editor_anim_blueprint57.h`） | View > Animation > Animation blueprint（勾选打开，再取消勾选关闭） | 状态机/混合行；关键词 `animation state machine blend` | 无状态时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 19 | `particle` | Particle system（Rendering，第57刀，`editor_particle_panel57.h`） | View > Rendering > Particle system（勾选打开，再取消勾选关闭） | 发射器参数行；关键词 `particle emitter niagara vfx` | 无发射器时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 20 | `terrain_brush` | Terrain brush（World，第57刀，`editor_terrain_brush57.h`） | View > World > Terrain brush（勾选打开，再取消勾选关闭） | 笔刷半径/强度、高度绘制控件；关键词 `terrain brush height paint` | 无地形时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 21 | `console_log` | Output log console（Tools，第58刀，`editor_console_log58.h`） | View > Tools > Output log console（勾选打开，再取消勾选关闭） | 日志行、等级过滤、清空；关键词 `console log output debug` | 无日志时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 22 | `multi_viewport` | Multi viewport layout（Viewport，第58刀，`editor_multi_viewport58.h`） | View > Viewport > Multi viewport layout（勾选打开，再取消勾选关闭） | 布局构建、槽位行、相机绑定；关键词 `viewport split orthographic quad` | 无槽位时具名空状态；重复绑定/重叠编辑具名拒绝 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 23 | `plugin` | Plugin manifests（Tools，第58刀，`editor_plugin58.h`） | View > Tools > Plugin manifests（勾选打开，再取消勾选关闭） | 插件清单行、启用状态；关键词 `plugin extension manifest` | 无插件时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 24 | `lighting` | Lighting（Rendering，第59刀，`editor_lighting59.h`） | View > Rendering > Lighting（勾选打开，再取消勾选关闭） | 灯光行、阴影参数；关键词 `light shadow directional spot` | 无灯光时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 25 | `prefab` | Prefab（Content，第59刀，`editor_prefab59.h`） | View > Content > Prefab（勾选打开，再取消勾选关闭） | Prefab 库行、节点树；关键词 `prefab template node tree` | 库空时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 26 | `scene_doc` | Scene document（Scene，第59刀，`editor_scene_doc59.h`） | View > Scene > Scene document（勾选打开，再取消勾选关闭） | 场景文档行、保存/加载控件；关键词 `level scene save load document` | 无文档时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 27 | `audio` | Audio mixer（Systems，第60刀，`editor_audio60.h`） | View > Systems > Audio mixer（勾选打开，再取消勾选关闭） | 混音总线行、电平控件；关键词 `audio mixer bus sound` | 无总线时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 28 | `input` | Input mapping（Systems，第60刀，`editor_input60.h`） | View > Systems > Input mapping（勾选打开，再取消勾选关闭） | 动作/轴映射行、死区数值；关键词 `input action axis deadzone` | 无映射时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 29 | `physics` | Physics colliders（Systems，第60刀，`editor_physics60.h`） | View > Systems > Physics colliders（勾选打开，再取消勾选关闭） | 碰撞体/触发器/刚体行；关键词 `physics collider trigger rigidbody` | 无物理体时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 30 | `build` | Build packaging（Platform，第61刀，`editor_build61.h`） | View > Platform > Build packaging（勾选打开，再取消勾选关闭） | 平台/配置选择、打包控件；关键词 `build package platform release` | 无构建配置时具名空状态；不真打包须明示 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 31 | `profiler` | Profiler（Tools，第61刀，`editor_profiler61.h`） | View > Tools > Profiler（勾选打开，再取消勾选关闭） | 作者帧样本、预算行、分类统计；关键词 `profiler frame performance` | 无样本/无预算具名空状态；样本须标 authored，不得冒充捕获 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 32 | `vcs` | Version control（Tools，第61刀，`editor_vcs61.h`） | View > Tools > Version control（勾选打开，再取消勾选关闭） | 分支/ahead/behind、暂存行、提交就绪门；关键词 `vcs git source control` | detached 且无条目具名空状态；commit/push/pull 具名拒绝，不真跑 git | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 33 | `ai_assist` | AI assistant（AI，第62刀，`editor_ai_assist62.h`） | View > AI > AI assistant（勾选打开，再取消勾选关闭） | 离线意图输入、场景编辑建议行；关键词 `ai assistant offline scene edit` | 无建议时具名空状态；A3 未授权、AiPolicy 不放宽，联网动作具名拒绝 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 34 | `localization` | Localization（Interface，第62刀，`editor_localization62.h`） | View > Interface > Localization（勾选打开，再取消勾选关闭） | locale 行、字符串表；关键词 `localization locale strings` | 无字符串时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 35 | `ui_editor` | UI editor canvas（Interface，第62刀，`editor_ui62.h`） | View > Interface > UI editor canvas（勾选打开，再取消勾选关闭） | UI 画布、widget 行；关键词 `ui canvas widget hud` | 空画布时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 36 | `navmesh` | Navmesh bake（AI，第63刀，`editor_navmesh63.h`） | View > AI > Navmesh bake（勾选打开，再取消勾选关闭） | 烘焙参数、agent 行；关键词 `navmesh navigation bake agent` | 未烘焙时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 37 | `network` | Network session（Platform，第63刀，`editor_network63.h`） | View > Platform > Network session（勾选打开，再取消勾选关闭） | 会话/host/client 行；关键词 `network session host client` | 无会话时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 38 | `save` | Save slots（Systems，第63刀，`editor_save63.h`） | View > Systems > Save slots（勾选打开，再取消勾选关闭） | 存档槽行、校验和状态；关键词 `save slot schema checksum` | 空槽时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 39 | `quest` | Quest dialogue（Gameplay，第64刀，`editor_quest64.h`） | View > Gameplay > Quest dialogue（勾选打开，再取消勾选关闭） | 任务/对话行、目标行；关键词 `quest dialogue objectives` | 无任务时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 40 | `vehicle` | Vehicle（Gameplay，第64刀，`editor_vehicle64.h`） | View > Gameplay > Vehicle（勾选打开，再取消勾选关闭） | 载具参数行（轮式/船/飞行）；关键词 `vehicle wheeled boat aircraft` | 无载具时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 41 | `weather` | Weather environment（World，第64刀，`editor_weather64.h`） | View > World > Weather environment（勾选打开，再取消勾选关闭） | 天气/天空/雨参数；关键词 `weather environment sky rain` | 无环境预设时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 42 | `building` | Building components（World，第65刀，`editor_building65.h`） | View > World > Building components（勾选打开，再取消勾选关闭） | 墙/屋顶/地基组件行；关键词 `building wall roof foundation` | 无组件时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 43 | `ecology` | Ecology vegetation（World，第65刀，`editor_ecology65.h`） | View > World > Ecology vegetation（勾选打开，再取消勾选关闭） | 物种/散布行；关键词 `ecology vegetation species scatter` | 无物种时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 44 | `replay` | Replay photo mode（Tools，第65刀，`editor_replay65.h`） | View > Tools > Replay photo mode（勾选打开，再取消勾选关闭） | 回放时间线、拍照控件；关键词 `replay photo timeline capture` | 无回放时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 45 | `character_skeleton` | Character skeleton（Animation，第66刀，`editor_character66.h`） | View > Animation > Character skeleton（勾选打开，再取消勾选关闭） | 骨骼行；关键词 `character skeleton bones` | 无骨架时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 46 | `cloth` | Cloth rope（Systems，第66刀，`editor_cloth66.h`） | View > Systems > Cloth rope（勾选打开，再取消勾选关闭） | 布料/绳索粒子行、固定点；关键词 `cloth rope particles pinned` | 无布料时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 47 | `destruction` | Destruction fragments（Systems，第66刀，`editor_destruction66.h`） | View > Systems > Destruction fragments（勾选打开，再取消勾选关闭） | 碎片行；关键词 `destruction fragments fracture` | 无碎片时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 48 | `pcg` | PCG scatter（World，第67刀，`editor_pcg67.h`） | View > World > PCG scatter（勾选打开，再取消勾选关闭） | 散布规则行；关键词 `pcg procedural scatter rules` | 无规则时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 49 | `script_vm` | Script VM（Scripting，第67刀，`editor_scriptvm67.h`） | View > Scripting > Script VM（默认可见，窗名 AICL；先关再开各一次） | AICL 窗（默认可见）、脚本输入/运行；关键词 `script vm aicl language` | 无脚本时具名空状态；密钥不落盘、不回显 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 50 | `streaming` | World streaming（World，第67刀，`editor_streaming67.h`） | View > World > World streaming（勾选打开，再取消勾选关闭） | 流式区块行；关键词 `streaming chunks world partition` | 无区块时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 51 | `postfx` | Post processing（Rendering，第68刀，`editor_postfx68.h`） | View > Rendering > Post processing（勾选打开，再取消勾选关闭） | bloom/tonemap/exposure 参数；关键词 `postfx bloom tonemap exposure` | 无预设时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 52 | `terrain` | Terrain erosion（World，第68刀，`editor_terrain68.h`） | View > World > Terrain erosion（勾选打开，再取消勾选关闭） | 侵蚀/高度图参数；关键词 `terrain erosion heightmap` | 无地形时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 53 | `water` | Water bodies（World，第68刀，`editor_water68.h`） | View > World > Water bodies（勾选打开，再取消勾选关闭） | 水体行（河/湖/面）；关键词 `water river lake surface` | 无水体时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 54 | `accessibility` | Accessibility（Interface，第69刀，`editor_accessibility69.h`） | View > Interface > Accessibility（勾选打开，再取消勾选关闭） | 色觉/对比度选项；关键词 `accessibility colour vision contrast` | 默认档须明示，不冒充已应用到全 UI | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 55 | `achievement` | Achievements profile（Gameplay，第69刀，`editor_achievement69.h`） | View > Gameplay > Achievements profile（勾选打开，再取消勾选关闭） | 成就/档案行、解锁状态；关键词 `achievement profile unlock` | 无成就时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 56 | `text_font` | Font text（Interface，第69刀，`editor_text69.h`） | View > Interface > Font text（勾选打开，再取消勾选关闭） | 字体族/字号/行高、覆盖范围行；关键词 `font text fallback family` | CJK 覆盖缺口具名（TextCjkCoverageGap）；applied=false 明示 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 57 | `cloud_save` | Cloud save（Platform，第70刀，`editor_cloudsave70.h`） | View > Platform > Cloud save（勾选打开，再取消勾选关闭） | 云存档槽/配额行；关键词 `cloud save sync quota` | 未同步时具名空状态；不冒充已上传 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 58 | `mobile` | Mobile touch layout（Platform，第70刀，`editor_mobile70.h`） | View > Platform > Mobile touch layout（勾选打开，再取消勾选关闭） | 触控布局/摇杆/安全区行；关键词 `mobile touch joystick safe area` | 无布局时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 59 | `xr` | XR comfort display（Platform，第70刀，`editor_xr70.h`） | View > Platform > XR comfort display（勾选打开，再取消勾选关闭） | 头显舒适度/注视点行；关键词 `xr headset comfort foveated` | 无设备时具名空状态；不冒充真机 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 60 | `hot_reload` | Hot update packages（Platform，第71刀，`editor_hotreload71.h`） | View > Platform > Hot update packages（勾选打开，再取消勾选关闭） | 热更包行、回滚控件；关键词 `hot update delta rollback` | 无包时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 61 | `mod` | Mod manifests（Content，第71刀，`editor_mod71.h`） | View > Content > Mod manifests（勾选打开，再取消勾选关闭） | mod 清单行、依赖/加载序；关键词 `mod manifest dependencies load order` | 无 mod 时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 62 | `telemetry` | Telemetry crash（Tools，第71刀，`editor_telemetry71.h`） | View > Tools > Telemetry crash（勾选打开，再取消勾选关闭） | 同意/采样行、崩溃状态；关键词 `telemetry crash consent sampling` | 未同意时具名空状态；不静默上传 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 63 | `adnl` | ADNL character（AI，第72刀，`editor_adnl72.h`） | View > AI > ADNL character（勾选打开，再取消勾选关闭） | 感知/动作/记忆接口行；关键词 `adnl perception action memory private` | 无个体连接时具名空状态；私有记忆不展示 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 64 | `behaviour_tree` | Behaviour tree（AI，第72刀，`editor_behaviortree72.h`） | View > AI > Behaviour tree（勾选打开，再取消勾选关闭） | 行为树节点、blackboard 行；关键词 `behaviour tree blackboard selector` | 空树时具名空状态 | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 65 | `character_asset` | Character assets VRM（Content，第72刀，`editor_character72.h`） | View > Content > Character assets VRM（勾选打开，再取消勾选关闭） | 角色资产/VRM 行、许可证行；关键词 `character asset vrm licence` | 无资产时具名空状态；许可证须可见 | ☐ PASS ☐ FAIL ☐ BLOCKED |

## 3. 拖拽 dock / 标签合并 / 浮动

ImGui docking 分支（vendored 1.91.9b-docking，
`ImGuiConfigFlags_DockingEnable`）真鼠标行为，headless
证据不算数，逐项真拖：

- ☐ 拖 Hierarchy 标签到右列 Inspector 区域：出现停靠
  预览，松手后合并为同组标签；两标签可切换，内容不串。
- ☐ 拖 Asset Browser 标签到中央 Viewport 左缘：停靠成
  新分栏，Viewport 随之缩窄，无重叠穿模。
- ☐ 拖 AICL 标签脱离 DockSpace 到桌面空处：变浮动窗，
  可拖动/缩放，内容仍可点；再拖回底部停靠成功。
- ☐ 拖分栏分隔条（左列宽、底栏高各一次）：相邻面板
  跟随缩放，松手后尺寸保持，文字不溢出到不可读。
- ☐ 浮动窗上再拖入另一面板标签合并，关闭其中一标签
  （View 菜单取消勾选）后另一标签仍在、组不塌。
- ☐ 快速连续拖拽/拖出屏幕边缘再拖回：无崩溃、无面板
  丢失；丢失记 FAIL 并写面板 id 与拖拽路径。
- ☐ Outliner 内拖拽排序（`outliner_drag` 本职）：拖一行
  到另一行上下，顺序变化与树显示一致，Undo 可回。

## 4. 快捷键 29 项（与 shortcuts73 表 1:1）

来源：`editor_shortcuts73.h` `default_table()` 29 项。
测法：先点进「上下文」对应面板获得焦点，再按组合键；
动作真实发生才 PASS（保存类看文件/脏标记，gizmo 类看
模式指示，删除类先建可删对象）。无反应记
`FAIL ShortcutNotWiredInRealApp:<action_id>`（已知真窗
只接子集，见 §0）；被系统/输入法吞键记 BLOCKED 并写明。
文本输入框聚焦时单键类（W/E/R/F/Space/Tab/Enter）不得
误触发全局动作，单独记一行结果。保留系统组合
（Alt+F4、Ctrl+Alt+Delete、Super+L、Ctrl+Shift+Escape）
不测、不拦截。

| # | action_id | 动作 | 组合键 | 上下文 | 面板 | 结果 |
|---|---|---|---|---|---|---|
| 1 | `save_scene` | Save scene | `Ctrl+S` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 2 | `save_scene_as` | Save scene as | `Ctrl+Shift+S` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 3 | `open_scene` | Open scene | `Ctrl+O` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 4 | `new_scene` | New scene | `Ctrl+N` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 5 | `undo` | Undo | `Ctrl+Z` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 6 | `redo` | Redo | `Ctrl+Y` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 7 | `redo_alt` | Redo alternate | `Ctrl+Shift+Z` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 8 | `play_in_editor` | Play in editor | `Alt+P` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 9 | `stop_play` | Stop play | `Escape` | Global | `shell` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 10 | `command_palette` | Command palette | `Ctrl+Shift+P` | Global | `actions` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 11 | `toggle_console` | Toggle console log | `Ctrl+Alt+L` | Global | `console_log` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 12 | `gizmo_move` | Gizmo move | `W` | Viewport | `viewport_scene` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 13 | `gizmo_rotate` | Gizmo rotate | `E` | Viewport | `viewport_scene` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 14 | `gizmo_scale` | Gizmo scale | `R` | Viewport | `viewport_scene` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 15 | `focus_selection` | Focus selection | `F` | Viewport | `viewport_camera` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 16 | `delete_actor` | Delete actor | `Delete` | Viewport | `outliner_drag` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 17 | `duplicate_actor` | Duplicate actor | `Ctrl+D` | Viewport | `outliner_drag` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 18 | `select_all_actors` | Select all actors | `Ctrl+A` | Viewport | `selection_details` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 19 | `rename_actor` | Rename actor | `F2` | Outliner | `outliner_drag` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 20 | `delete_outliner` | Delete from outliner | `Delete` | Outliner | `outliner_drag` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 21 | `search_content` | Search content | `Ctrl+F` | ContentBrowser | `content_import` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 22 | `import_content` | Import content | `Ctrl+I` | ContentBrowser | `content_import` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 23 | `add_node` | Add node | `Tab` | NodeGraph | `node_graph` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 24 | `compile_graph` | Compile graph | `F7` | NodeGraph | `node_graph` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 25 | `sequencer_play` | Sequencer play pause | `Space` | Sequencer | `sequencer` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 26 | `sequencer_keyframe` | Add keyframe | `Enter` | Sequencer | `sequencer` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 27 | `select_all_text` | Select all text | `Ctrl+A` | TextEdit | `text_font` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 28 | `find_in_text` | Find in text | `Ctrl+F` | TextEdit | `text_font` | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 29 | `reset_details` | Reset details field | `Ctrl+R` | Details | `details_writeback` | ☐ PASS ☐ FAIL ☐ BLOCKED |

## 5. 布局持久化（ini 保存 / 重启恢复 / 版本拒绝）

数据层口径：`editor_layout_persist53.h`
`kLayoutIniVersion = 1`、文件名
`shuttleforge_editor_layout.ini`（纯相对名），版本不符
具名拒绝 `LayoutIniVersionMismatch`、缺版本
`LayoutIniMissingVersion`；whole87 面板可见性
`whole87-panel-visibility v1` 65 项往返 headless 已验。
真窗现状预标：`io.IniFilename = nullptr`，以下大概率
FAIL/BLOCKED，照实记，不要用数据层结果顶替：

- ☐ 改布局（拖动一面板 + 关闭一默认窗 + 打开一非默认
  面板）后正常关窗：工作目录/项目目录是否生成
  `shuttleforge_editor_layout.ini`（或可见性文件）；
  无文件记 `FAIL LayoutIniNotWritten` 并附目录清单。
- ☐ 有 ini 时重启：布局/可见性与关窗前一致（面板位置、
  标签组、勾选状态逐一对）；不一致记 FAIL 并列差异项。
- ☐ 版本拒绝：备份 ini 后把 `version=` 改成 `999` 再
  启动：应具名拒绝/回退默认布局且不崩溃、不半应用；
  崩溃或静默乱布局记 FAIL。测完恢复备份。
- ☐ 损坏 ini：截断一半/写入乱码后启动：具名拒绝或
  回退默认，不崩溃；测完删除损坏文件并记录。
- ☐ 无 ini 冷启动：默认五窗布局（§1）出现，无报错。

## 6. View 菜单 14 类

来源：`editor_window75.h` `build_view_menu`，14 类
（`kExpectedCategories = 14`），类内按刀序、id 序。
逐类展开核对：类名、项数、勾选状态与实际可见一致，
无 `(stub)` 后缀。各类面板数（注册表口径，合计 65）：

| # | View 类别 | 面板数 | 展开/勾选同步 | 结果 |
|---|---|---|---|---|
| 1 | Core | 4 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 2 | Scene | 5 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 3 | Viewport | 4 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 4 | Content | 5 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 5 | Rendering | 4 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 6 | Animation | 3 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 7 | World | 8 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 8 | Gameplay | 3 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 9 | Systems | 6 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 10 | Scripting | 2 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 11 | AI | 4 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 12 | Interface | 5 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 13 | Platform | 6 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |
| 14 | Tools | 6 | ☐ | ☐ PASS ☐ FAIL ☐ BLOCKED |

另：View 菜单顶部 AICL / Viewport 直达项与类别内
`script_vm` / `viewport_panel` 勾选状态双向同步，各测
一次开关。

## 7. 字体 AA / CJK 缺口

口径：内嵌 ProggyClean 13px、2x 光栅 + 下采样
（`kFontRasterScale = 2.0`，`ui_context.h`）做 AA；
无 CJK 字形 vendored，系统字体只探测不分发
（`cjk_font` 面板，`kCjkFontBundled = false`），atlas
合并 NOT_VERIFIED。

- ☐ 100% 缩放看菜单/面板小字：边缘有灰阶 AA、无硬锯齿
  毛边、无发虚到不可读；截图放大 200% 复核（§8 图）。
- ☐ 125%/150%（能改才测）：字号随 DPI、仍 AA，不出现
  1:1 硬边或糊成一团；改不了记 BLOCKED + 原因。
- ☐ 中文文本（如在 AICL/搜索框输入中文、或打开含中文
  的场景名）：当前预期缺字（`?`/方框/空白）——记录
  实际形态并记 `FAIL CjkGlyphMissing`（已知缺口），
  不得记 PASS；若真机已能显示，附截图并注明字体来源。
- ☐ `cjk_font` 与 `text_font` 两面板：候选系统字体探测
  结果与本机实际字体一致，覆盖缺口具名
  （`TextCjkCoverageGap`），不冒充已应用。

## 8. 截图要求

- 分辨率 **≥ 1920x1080**（窗口内容区，非缩略图）；
  显示器达不到记 BLOCKED 并写实际分辨率，不放大冒充。
- 每张图标注（文件名 + 记录表各一份）：场景/项目、
  配置（Release + WF 选项）、构建 git revision、
  平台/窗口后端（Win32 / X11 / Cocoa / headless 分清）、
  DPI 缩放。headless 截图（`--screenshot`）只能标
  headless 证据，不得冒充真机窗口截图。
- 必备集：①默认整窗；②View 菜单展开（14 类可见）；
  ③拖拽停靠预览瞬间；④浮动窗；⑤任一非默认面板打开
  （如 Profiler/VCS 空状态）；⑥字体 AA 近景（裁剪图
  另附、原图保留）；⑦CJK 缺字实况（如 §7 触发）。
- 文件名格式：
  `editor-acceptance_<platform>_<backend>_<rev>_<seq>_<subject>.png`，
  与脚本日志同目录归档；不裁掉标题栏/状态栏来藏问题。

## 9. 通过 / 失败记录格式

每项只用三态：`PASS` / `FAIL <具名原因>` /
`BLOCKED <具名原因>`。禁止「基本通过」「差不多」。
汇总表（填完贴回报告，数字必须与逐项勾选对得上）：

```text
EDITOR_ACCEPTANCE_RESULT platform=<windows|macos> backend=<win32|x11|cocoa|headless>
git_revision=<rev> config=Release WF_BUILD_EDITOR=ON WF_ENABLE_AICL=ON WF_WERROR=ON
build=<PASS|FAIL name> launch_visible=<PASS|FAIL name|BLOCKED name>
panels=65 pass=<n> fail=<n> blocked=<n>   (pass+fail+blocked 必须 = 65)
dock_drag=<PASS|FAIL name> tab_merge=<...> floating=<...>
shortcuts=29 pass=<n> fail=<n> blocked=<n> (合计必须 = 29)
layout_ini_save=<...> layout_restart=<...> layout_version_reject=<...>
view_categories=14 pass=<n> fail=<n> blocked=<n> (合计必须 = 14)
font_aa=<...> cjk=<PASS|FAIL CjkGlyphMissing|BLOCKED name>
screenshots=<n> min_resolution=<WxH> log=<file> script_exit=<code>
validation_errors=<n> real_gpu=NOT_VERIFIED
carrier=0/4 template=0/7 READY=NONE formal=0
failures:
- <panel_id|action_id|section>: <具名原因> <一句话现象> <截图文件名>
blocked:
- <同上>
```

判定：65 面板 + 拖拽 + View 14 类全 PASS 且
validation_errors=0，才可把「真窗口 GUI」从
NOT_VERIFIED 改判（改判范围只限该平台/该后端/该
revision）；快捷键/ini/CJK 的 FAIL 如实保留为具名
缺口，不因整窗能开而抹掉。真实 GPU 仍单独验收，
本清单通过不等于真实 GPU 已验证。

## 10. 静态校验（提交前已跑，真机前复跑）

```sh
python3 tools/editor-acceptance/verify_checklist.py
# 单 TU、-O0、零警告（在仓库根目录）：
g++ -std=c++20 -O0 -Wall -Wextra -Wpedantic -Werror \
  -Iinclude -Ithird_party/imgui \
  tools/editor-acceptance/test_editor_acceptance88.cpp \
  -o /tmp/test_editor_acceptance88
/tmp/test_editor_acceptance88 tools/editor-acceptance/CHECKLIST.md
bash -n tools/editor-acceptance/build_run_macos.sh
```

PowerShell 脚本在无 pwsh 的环境只做人工核对、未机检
（提交报告须明写）；真机首跑即其机检，失败按脚本
具名退出码记录。
