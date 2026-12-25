# M6 阶段⑥设计 — WIN-NODE-005 Win32 后端（WF-M6-021）

依据：WF-M6-BATCH6-REVIEW-001 CONDITIONAL PASS 准入。
状态：IMPLEMENTING（设计与实现同批，验收证据在
windows-test-host 真机取得）。

## 1. 范围

- Win32 窗口后端：窗口生命周期、事件泵、输入映射、
  可见性/尺寸/焦点/最小化状态、DPI 与显示模式变化。
- RHI：Win32 Vulkan 表面（VK_KHR_win32_surface）与
  交换链；交换链尺寸 = 客户区尺寸；资源释放/重建/
  失败恢复具名状态。
- 兼容：LIGHT FX / Forward+ / L0–L4 在 Win32 交换链
  路径渲染（与 Linux 参考行为契约一致）。
- 应用接线：viewer/editor/game 增加 `--win32` 后端选择
  （与既有 `--x11` 对称）。
- 验收程序 `weftforge_win32_acceptance`：脚本化生命
  周期 + 渲染 + 日志 + 离屏读回 PNG；外部截图由
  windows-test-host 交互会话 PowerShell 捕获（A6 证据）。

不在范围：GPU 性能（windows-test-host 无 GPU，SwiftShader/
lavapipe 仅功能验证）、真实显示器色彩（TD-M2-03，
RDP 会话截图不等于真实显示设备证据）、IME 全组合
（WM_CHAR 基础文本输入；完整 IME 后续）、多窗口
（单窗口契约与既有后端一致）。

## 2. 窗口契约（与 Headless/X11 一致）

`WindowBackend::Win32` 新增。接口增量（加性）：

- `visible()`：已显示且未最小化（可呈现）。
  Headless：`visible_ && !minimized_`；X11：已映射且
  未最小化；Win32：`IsWindowVisible && !IsIconic`。
- `set_visible(bool)`：显示/隐藏；事件经
  Minimized/Restored 或状态查询反映（Win32 显示触发
  WM_SIZE/WM_SHOWWINDOW，映射为 Restored 当从隐藏
  恢复可见时）。
- `display_size(w,h)`：窗口所在显示器像素尺寸。
  Headless：虚拟显示 = 窗口尺寸（文档注明）；X11：
  DisplayWidth/Height；Win32：MonitorFromWindow +
  GetMonitorInfo。
- `WindowDesc.initially_visible = true`：创建后显示；
  若显示后仍不可见（非交互会话等），创建以具名
  错误失败，绝不报初始化成功。
- 事件增量：`DpiChanged`（携带新 dpi_scale 与客户
  区尺寸）、`DisplayChanged`（携带客户区尺寸）；
  `WindowEvent.dpi_scale` 字段（默认 1.0）。

尺寸语义（与 Headless 对齐）：`width()/height()` 为
逻辑客户区尺寸；最小化期间保留恢复尺寸（不报告
0），最小化状态由 `minimized()` 与 Minimized/
Restored 事件表达。应用在最小化时应跳过呈现；
RHI 侧以具名状态兜底（§3）。

Win32 实现要点：

- 进程级 Per-Monitor-Aware V2 DPI 感知（首次创建时
  设置一次；失败降级为系统 DPI 感知并记录）。
- 窗口类 `WEFTFORGE_WIN32_WINDOW` 注册一次（引用
  计数）；`CreateWindowExW` + `AdjustWindowRectExForDpi`
  使客户区 = 请求尺寸；`ShowWindow(SW_SHOW)` 后泵
  消息并验证 `IsWindowVisible` + 客户区尺寸匹配，
  不匹配具名失败并销毁。
- WndProc：WM_SIZE（SIZE_MINIMIZED → Minimized；
  SIZE_RESTORED/MAXIMIZED → Restored + 尺寸变化时
  Resized）、WM_CLOSE → CloseRequested（不销毁，
  应用决定）、WM_DESTROY → 标记销毁、WM_SETFOCUS/
  KILLFOCUS、WM_KEYDOWN/UP（VK 映射）、WM_CHAR →
  TextInput（UTF-16 含代理对合并）、WM_MOUSEMOVE/
  按钮/WM_MOUSEWHEEL、WM_DPICHANGED（应用建议矩形
  + DpiChanged）、WM_DISPLAYCHANGE → DisplayChanged、
  WM_SHOWWINDOW（隐藏→显示恢复时 Restored）。
- `set_size`：AdjustWindowRectExForDpi + SetWindowPos
  （事件经 WM_SIZE 回流）；`set_minimized`：
  SW_MINIMIZE/SW_RESTORE；`set_focused`：
  SetForegroundWindow + SetFocus，返回实际焦点结果；
  `request_close`：PostMessage(WM_CLOSE)。
- 析构：DestroyWindow；类引用计数归零时
  UnregisterClassW。poll 在销毁后安全（无消息）。

失败路径具名状态（ErrorCode::Unavailable + 原因 +
GetLastError 码）：类注册失败、窗口创建失败、显示
后不可见、客户区尺寸不匹配。非 Windows 构建请求
Win32 后端 → Unavailable "Win32 backend not compiled
in"。

## 3. RHI 表面与交换链

- `create_swapchain`：Win32 后端走
  `vkCreateWin32SurfaceKHR`（hinstance =
  native_display，hwnd = native_window）。
- 可见性守卫：非 Headless 后端在 `!window.visible()`
  时拒绝创建交换链，具名 Unavailable
  （"window not visible; swapchain creation refused"）
  ——窗口不可见不得报初始化成功。
- 尺寸契约：真实窗口表面的 `caps.currentExtent` 即
  客户区尺寸；`build_swapchain` 以其构建。新增
  `Device::swapchain_extent(handle, &w, &h)` 供验证
  「交换链尺寸 = 客户区尺寸」。
- 重建/恢复：resize → recreate_swapchain；最小化
  期间 recreate 命中既有零尺寸守卫具名 Unavailable
  （恢复后重试）；present OUT_OF_DATE/SUBOPTIMAL →
  PresentResult::RecreateNeeded（既有语义）。资源
  释放顺序：device wait idle → 销毁旧交换链图像视图
  → 销毁旧交换链（既有 build_swapchain 路径）。
- 表面销毁：destroy_swapchain 销毁表面；Win32 窗口
  本体由 Window 对象拥有，RHI 不销毁窗口（与 X11
  一致；隐藏宿主路径不变）。

## 4. 兼容验证

- Forward+ + LIGHT FX（L1）经 `render()` 渲染至
  Win32 交换链图像并呈现；L0–L4 档位切换各渲染
  ≥1 帧（档位只改呈现成本）。
- 离屏读回 PNG（render_offscreen 同场景）作为像素
  证据，与 Linux 参考同场景输出做容差对比记录
  （软件驱动差异如实记录，不宣称逐字节一致）。
- 验证层错误计数 = 0（validation 启用时）。

## 5. 验收门

| 门 | 内容 | 证据 |
|---|---|---|
| W6-G1 | Win32 窗口创建：可见、客户区 = 请求尺寸、DPI > 0、display_size 非零 | 单元测试（windows-test-host） |
| W6-G2 | resize：set_size → Resized 事件 + 尺寸更新；交换链 recreate 后 extent = 新客户区 | 单元测试 |
| W6-G3 | minimize/restore：事件 + 状态；最小化时 recreate 具名失败；恢复后 recreate 成功并呈现 | 单元测试 |
| W6-G4 | close：request_close → CloseRequested；销毁后重建新窗口 + 新交换链成功 | 单元测试 |
| W6-G5 | 失败路径：隐藏窗口（initially_visible=false）visible()=false，交换链创建具名拒绝；显示后创建成功 | 单元测试 |
| W6-G6 | 输入：注入 WM_KEYDOWN/WM_CHAR/鼠标消息（PostMessage）→ KeyPressed/TextInput/Mouse 事件映射正确 | 单元测试 |
| W6-G7 | 渲染兼容：Forward+ + LIGHT FX L0–L4 各 ≥1 帧呈现 Ok；验证层错误 0；离屏 PNG 非空场景 | 验收程序日志 + PNG |
| W6-G8 | 可见窗口截图（A6）：windows-test-host 交互会话捕获窗口实际像素截图，窗口内容为引擎渲染场景 | PNG 截图 + 会话记录 |
| W6-G9 | 双配置：Debug/Release 构建 + 完整 CTest 日志 + 产物哈希 + OS/工具链/CMake 参数记录 | 证据目录 |
| W6-G10 | Linux 契约一致：Linux 全量回归无回退；Headless/X11 契约测试（含新增 visible/display_size）通过 | VM 回归 |

## 6. NOT VERIFIED 清单（本批如实保留）

- GPU 性能：NOT VERIFIED（windows-test-host 无 GPU；
  SwiftShader/lavapipe 仅功能验证）。
- 真实显示器/色彩：NOT VERIFIED（TD-M2-03；RDP
  交互会话截图证明窗口在该会话桌面可见呈现，不
  等于物理显示设备验证）。
- A6 关闭与否：证据提交后由 GPT 裁决，不自动关闭。
- IME 完整组合、多显示器跨屏迁移实测、HDR 显示
  模式：NOT VERIFIED（本批仅 DPI/显示变化事件
  路径与单显示器证据）。
- Windows 持久化设备层：NOT VERIFIED（WF-M6-023
  计划范围）。
