# WEFTFORGE 载具系统设计提案

状态：**PROPOSED**（2026-12-17 所有者要求新增载具系统；本提案不擅自修改正式 API，
批准与实施另行裁决）
登记：2026-12-17

## 1. 目标

在 M7 框架内提供通用载具系统，覆盖陆地 / 水上 / 飞行三类，
服务于场景展示（开车穿盐沼、开船进峡湾、飞行俯瞰）与游戏模板复用。
共享能力基座原则：模板组合共享系统，不逐模板重造。

## 2. 现有基础（已验证范围）

- racing 切片 DELIVERED（B151）：`include/weftforge/framework/racing.h`
  已有 `VehicleTuning / DriverInput / VehicleState / VehicleTelemetry /
  Vehicle::apply_tuning / Vehicle::step(input, dt)`，独立包真实 API
  `RACING_STANDALONE_OK steps=240 speed=27.579`。
- M7 框架：ECS/schema/generation/规则/版本化存档/模板路径 VERIFIED/CLOSED
  （WF-M7-002）；共享角色/单位/状态机/寻路/资源/存档系统已存在。
- 持久化：载体 serialize_save/load_save、BinaryWriter/Reader（magic+version+CRC32）、
  world_save 原子提交；皮肤会话持久化已落地（B203 增量）。
- 物理：M2/M5 物理与 hull 确定性条件矩阵；TD-04I 默认 OFF 冻结。

缺口：现 Vehicle 为 racing 专用平面模型，无水上浮力/飞行升力、
无通用上下车、无载具相机契约、无多载具存档身份。

## 3. 设计

### 3.1 分层

```
VehicleCore（身份/状态/存档/上下车/输入路由，介质无关）
  ├─ LandVehicle（轮式：沿用 racing Vehicle 动力学，扩展地形贴合）
  ├─ WaterVehicle（浮力采样/水面高度/波浪响应/推进与舵）
  └─ AirVehicle（升力/推力/姿态控制，简化街机模型优先）
```

- VehicleCore 只依赖 M7 框架契约（ECS 组件 + 状态机 + 存档），
  不直接依赖 RHI；渲染经现有场景/皮肤管线。
- 三类介质共享 `DriverInput` 语义（油门/刹车/转向/特殊），
  介质专属输入走扩展字段，旧 racing 输入保持兼容。

### 3.2 物理接口

- 固定步长 step(dt) 与现有 racing 一致；确定性要求同 hull 条件矩阵，
  新介质须各自登记确定性测试，不得默认宣称。
- 地面/水面高度采样走世界查询接口（chunk streaming 开关两种路径都须测试，
  小场景直载、大场景流式，见 WF-STREAMING-POLICY-001）。
- 碰撞：复用现有物理世界刚体；载具-地形、载具-载具、载具-角色三类分别验收。
- 水上：浮力点采样（≥4 点）、水面高度来自 M8 ocean 原型接口，
  原型未正式化前以静态水面 + 正弦波占位并明确标注 NOT_VERIFIED。
- 飞行：街机模型（升力∝速度²、姿态阻尼），不做真实气动；失速为可选项。

### 3.3 输入

- 键盘/手柄映射走 M7 输入层；dev prompts 不进正式包（既有规则）。
- 上下车：交互键 + 距离/状态校验；驾驶中 ESC 菜单暂停契约
  （单机菜单冻结物理/计时/逻辑/输入）对载具同样适用。

### 3.4 相机

- 第三人称追随（位置/朝向平滑、速度 FOV）、第一人称座舱位、自由拍照位
  （接 M9 Photo Mode）；相机碰撞（地形/建筑遮挡收缩）为验收项。
- 短片运镜：载具轨迹可录制为 Sequencer 样条（M10+），
  满足运镜可复现与平滑度指标（CINEMATIC_CAMERA_METRICS）。

### 3.5 存档

- 载具状态（位置/朝向/速度/介质/调校/损坏）进版本化存档，
  格式复用 BinaryWriter/Reader + CRC32，版本字段显式拒绝未知版本
  （B203 read_header 教训）。
- 跨会话恢复走 B202/B203 持久化契约；损坏存档具名拒绝、不静默回退。

## 4. 与模板/场景的关系

- racing 模板：LandVehicle 为其正式动力学来源，现有切片行为不回退。
- 场景展示：盐沼/黑沙滩陆地驾驶、海湾/峡湾水上、峡谷/雪山飞行，
  与 SCENE_PRESELECT.md 预选场景一一适配。
- 不新增正式模板；载具为共享系统，模板按需组合。

## 5. 测试计划

| # | 用例 | 判据 |
|---|---|---|
| V1 | LandVehicle 回归 racing 切片 | steps/speed 与 B151 基线一致 |
| V2 | 陆地地形贴合/坡道/跳跃落地 | 无穿透、无抖动、状态可复现 |
| V3 | WaterVehicle 静水漂浮/波浪响应 | 吃水稳定、无翻覆发散 |
| V4 | AirVehicle 起飞/巡航/降落 | 街机模型闭环、失速行为具名 |
| V5 | 上下车/输入路由/暂停契约 | 菜单冻结、恢复无跳变 |
| V6 | 相机三模式+碰撞收缩 | 无穿墙、无突跳 |
| V7 | 存档往返/跨进程恢复/损坏拒绝 | 哈希一致、具名错误 |
| V8 | 确定性（同输入重演） | 三介质分别登记，不混报 |
| V9 | 流式开/关双路径 | 两种模式均通过 V2–V4 |
| V10 | 性能（软件渲染口径） | 只报软件口径，真 GPU NOT_VERIFIED |

## 6. 边界与未决

- 本提案 PROPOSED：正式 API 变更、介质优先级、飞行模型深度待 GPT 裁决。
- 真实 GPU 性能、真实手柄、真实水面（M8 正式化前）均 NOT_VERIFIED。
- 不扩大 M7 交付门禁口径：载具系统完成不自动升级载体/模板 DELIVERED。
