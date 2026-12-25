# M7 皮肤渲染接口契约（B12-04，集成准备）

- 依据：WF-M7-BATCH11-DECISION-001 B12-04；皮肤
  设计 `M7_SKIN_CARRIER_DESIGN.md`（B11-04，隔离
  原型 PASS）；引擎集成排在 full_3d 载体之后。
- 状态：契约 IMPLEMENTED（本文档 + 原型侧一致性
  检查）；引擎渲染集成 NOT VERIFIED。本文档不
  宣称任何渲染通过，不构成载体交付。

## 1. token → 渲染对象映射（冻结口径）

皮肤清单 `wf-skin v1` 必填 token 集与引擎 UI 基础
层（`ui_foundation.h`）的映射如下，集成时不得
另设平行 token 语义：

| token | 类型/单位 | 渲染对象 | 校验 |
|---|---|---|---|
| palette.background | #RRGGBB sRGB | UiColor（线性化后）→ 画布背景 | 可解析、alpha=1 |
| palette.surface | #RRGGBB sRGB | UiMaterial.tint（Flat/Glass 基底） | 可解析 |
| palette.text | #RRGGBB sRGB | 文本前景 UiColor | 与 background 对比度 ≥4.5（WCAG AA），高对比模式 ≥7 经 enforce_text_contrast |
| palette.accent | #RRGGBB sRGB | UiMaterial.border_color / 焦点环 | 可解析 |
| font.family | 字符串 | text_layout 字体族选择 | 非空；缺失字体具名拒绝，不静默替换 |
| font.size_body | px @scale1 | 正文基准字号 × ui_scale | >0 |
| layout.corner_radius | px @scale1 | UiMaterial.corner_radius_px | ≥0 |
| layout.spacing | px @scale1 | 锚点布局间距基准 × ui_scale | >0 |

色彩空间：清单为 sRGB 十六进制；进入 UiColor 前
做 sRGB→线性转换（UiColor 为线性空间 0..1），
转换函数与现有材质证据共用，不新造第二套。

## 2. 集成接口（提案签名，未实现）

```cpp
// framework/skin_render.h（集成批次新建，本批不建）
struct SkinRenderBinding {
  DesignTemplate design;
  UiColor background, surface, text, accent;  // linear
  std::string font_family;
  float font_size_body_px, corner_radius_px, spacing_px;
  std::string source;  // manifest path or "builtin:modern"
};
Result<SkinRenderBinding> bind_skin_manifest(
    const std::string& manifest_text);   // 全校验后产出
Status apply_skin_binding(SkinRenderBinding binding);
    // 帧边界原子切换：token 全集替换，无混合帧；
    // 失败具名拒绝，当前 binding 保留
Status fallback_default_skin(const std::string& reason);
    // 显式回退 builtin modern，原因入证据日志
```

## 3. 切换与失效语义

1. **原子性**：binding 全量构造+校验（token 集、
   颜色解析、对比度、字体存在性）成功后才在帧
   边界提交；任一失败保留旧 binding（不半提交，
   与隔离原型语义一致）。
2. **失效范围**：切换使材质缓存、文本布局缓存、
   锚点布局结果失效并重建；游戏逻辑/存档语义
   不受皮肤影响（模板边界，B11-04）。
3. **回退**：活动皮肤文件消失/解析失败时由调用
   方显式触发回退并记录原因；禁止静默换肤、
   禁止未知 token 返回默认值冒充。
4. **无障碍优先**：AccessibilitySettings 的
   ui_scale/high_contrast/min_text_contrast 在
   binding 之上生效，皮肤不得降低对比度下限；
   UI 质量不随画质档 L0–L4 降级（M7 既有规则）。
5. **深度等级**：七类皮肤资产深度（深三类/标准
   四类）不因契约冻结而降低；契约只冻结接口，
   不交付资产。

## 4. 集成验收证据要求（后续批次）

- 七类逐类：清单加载→binding→真实 UI 渲染截图
  （软件渲染口径如实标注，非真 GPU 画质）。
- 切换/非法拒绝保留/显式回退的引擎侧测试。
- 对比度与字体缺失拒绝的具名路径测试。
- Shipping 打包内皮肤资产清单与审计。
以上齐备前，皮肤状态维持：隔离原型 PASS /
引擎 NOT VERIFIED / DELIVERED NO（B12-03 四态表）。

## 5. 本批一致性检查（隔离）

`tools/skin_prototype/render_contract_check.py`：
映射表覆盖全部 REQUIRED_TOKENS、无未映射 token、
默认皮肤颜色可解析且 text/background 对比度
≥4.5。隔离证据，非引擎渲染证据。
