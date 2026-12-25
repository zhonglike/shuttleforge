# M8 设计准备 — SKY + OCEAN + FOG / SNOW（设计/研究，不进主线）

- 依据：WF-M7-BATCH7-REVIEW-001（M8 仅设计/隔离原型，
  主线准入未批准）；路线图 M8 = SKY+OCEAN（WF-WES-002
  FOG）+ SNOW core（WF-WES-003）；WES 裁决
  （2026-12-08 PASS WITH ACTIONS）。
- 本文件为任务拆分与接口研究登记，无主线代码变更。

## 既有底座（可复用，不重造）

- M6 stage5 LIGHT FX：HDR/ACES/bloom/height-fog
  volumetrics（FOG 基础层已关闭 batch6）。
- WEFT TIME 多时钟 + 真太阳（日期/时间/经纬/时区）
  规格（Owner Addendum）；FAR HORIZON LOD/HLOD；
  500m chunk 分区与租约（P6 PASS）。
- M5 物理 SurfaceMaterialProvider/SurfaceStateProvider
  （SNOW 摩擦/支撑接口面）；M7 存档/分区生命周期。

## 任务拆分（准入后执行序建议）

### WF-WES-002 FOG（M8）
1. FOG-01 世界状态接口：雾密度/高度/颜色由
   WEFT TIME + 天气状态驱动，单一权威源。
2. FOG-02 L0–L4 分档：体积雾步数/分辨率分档，
   UI 质量不随档降级；FAR HORIZON 融合（远景雾
   与地平线一致性，禁 skybox 冒充）。
3. FOG-03 证据：lavapipe 功能截图 + 参数扫描；
   GPU 性能 NOT VERIFIED 直到真硬件。

### SKY（M8）
1. SKY-01 太阳/月亮星历接口（日期时间经纬时区 →
   方向/色温），与 WEFT TIME 时钟绑定，确定性测试。
2. SKY-02 大气散射（解析模型优先，参数可调），
   日落 WEFT SUNSET 口径；云层为后续子项单独裁决。
3. SKY-03 地球曲率/地平线一致性与 FAR HORIZON
   接口对齐。

### OCEAN（M8）
1. OCN-01 连续水面至地平线（网格分级+远景融合，
   禁静态贴图冒充）；波浪谱参数确定性。
2. OCN-02 水下/岸线过渡、浮力接口（与 M5 物理
   表面状态对接，权威物理不静默降级）。
3. OCN-03 证据：参数扫描截图（lavapipe 功能）、
   浮力确定性双跑。

### WF-WES-003 SNOW core（M8）
1. SNW-01 雪深场（1–2m 粗格 + 0.25m 中格 +
   0.10m 局部形变图，禁全 chunk 0.10m）。
2. SNW-02 稀疏形变事件（脚印/膝印/滑痕/车辙/压实）
   + 物理表面状态（摩擦/支撑经 M5 provider）。
3. SNW-03 chunk 持久化（M7 分区生命周期）+
   雪材质（闪烁/次表面近似），存档往返证据。

## 接口研究问题（准入送审时请裁决）

- 天气状态权威源归属（WEFT TIME 扩展 vs 独立
  WeatherState，M10+ WEATHER WF-WES-005 边界）。
- FOG/SKY/OCEAN 共享大气参数的单一登记位置，
  避免三处各写一份。
- SNOW 形变事件的存档预算与淘汰策略（有界、
  具名计数，不静默丢弃权威状态）。
- L0–L4 分档下环境效果降级清单（世界状态/
  玩法/碰撞/存档语义永不随档变化）。

## 边界

- 主线代码：未动。隔离原型：本批未做（设计先行）。
- 城市内容 DEFERRED（未来游戏项目）；M8 只做引擎
  能力。
