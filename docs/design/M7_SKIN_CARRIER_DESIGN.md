# M7 皮肤运行时载体设计（B11-04）

- 依据：WF-M7-BATCH10-DECISION-001 B11-04；Q12 七类
  设计模板（二次元/现代/科幻深，其余标准）。
- 状态：设计 + 隔离原型 IMPLEMENTED
  （`tools/skin_prototype/`）；引擎运行时交付
  NOT VERIFIED。静态配置/截图不算载体交付。

## 数据模型

皮肤清单 `wf-skin v1`（JSON）：`design_template`
（七类之一，未知具名拒绝无回退默认冒充）、
`tokens` 必填集：palette.background/surface/text/
accent、font.family、font.size_body、
layout.corner_radius、layout.spacing。数值 token
须 >0，字符串 token 非空；缺项/非法具名拒绝。

## 载体行为契约

1. **加载**：全解析+全校验后才提交（原子切换）；
   任一失败具名拒绝，当前皮肤保留（不半提交）。
2. **切换**：切换即 token 全集替换，无新旧混合态；
   记录来源（文件路径/内置默认）供证据审计。
3. **失败回退**：显式回退到内置默认皮肤（modern），
   回退计数与原因记录；活动皮肤文件消失时由
   调用方触发回退，不静默换肤。
4. **token 读取**：未知 token 具名拒绝，不返回
   默认值冒充。
5. **与模板边界**：皮肤只承载视觉 token，不改变
   游戏逻辑/存档语义；设计模板深度等级不因皮肤
   原型降低；皮肤系统不替代模板本身交付。

## 隔离原型证据

`tools/skin_prototype/test_skin_prototype.py`：
默认皮肤、切换、四类非法拒绝保留、解析错误保留、
文件加载/缺失拒绝、显式回退、未知 token 拒绝。

## 未验证（NOT VERIFIED）

- 引擎 UI 运行时按 token 渲染（材质/字体/布局
  真实切换 + 渲染截图证据）未建。
- 七类逐类皮肤资产与深度内容未交付。
- 热重载/编辑器预览/Shipping 打包未验证。
路线：WF-M7-010 剩余项，与 009 材质证据对接后
逐类补渲染证据，再申请载体升格裁决。
