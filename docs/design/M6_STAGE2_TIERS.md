# M6 阶段② L0–L4 呈现档框架（首批交付）

状态：IMPLEMENTED（Linux/lavapipe 功能验证见
`tests/test_m6_stage2.cpp`，9 用例 / 299 断言全过）；
GPU 性能、L1 低配结论、RT 正式能力 **NOT VERIFIED**。
依据：WF-M6-BATCH2-REVIEW-001 阶段②有条件准入；
设计 `docs/design/M6_REALITY_DESIGN_DRAFT.md` §3。
实现：`include/weftforge/render/quality_tier.h`、
`src/render/quality_tier.cpp`。

## 1. 档位定义表（与设计 §3.1 逐轴对应）

| 轴 | L0 Survivor | L1 Low Baseline | L2 Balanced | L3 High | L4 Ultra |
|---|---|---|---|---|---|
| 输出高度 | 720 | 1080 | 1440 | 2160 | 2160 |
| 默认内部高度 | 540 | 900 | 1080 | 1440 | 2160 原生 |
| DRS 下限高度 | 360 | 720 | 900 | 1080 | 2160（DRS 关） |
| 帧预算 ms | 33.3 | 33.3 | 16.7 | 16.7 | 33.3（离线） |
| 时域 | LightTaa | Taa | TaaSrOptional | SrQualityFgOptional | NativeHighQualityTaa |
| GI | ProbeBaked | ProbeDynamicLowFreq | ScreenSpaceGiProbe | RtGiOrHighSsgi | PtOffline |
| 阴影级联/分辨率/光源预算 | 1/1024/1 | 2/1024/2 | 4/2048/4 | 4/2048/6 | RT（0 级联） |
| 反射 | Probe | ProbeLowSsr | SsrFull | SsrRtHybrid | Rt |
| HorizonLevel 上限 | H1 | H2 | H3 | H3 | H3 |
| 粒子预算 / overdraw | 2,000 / 1.0× | 8,000 / 1.5× | 32,000 / 2.5× | 128,000 / 4.0× | 512,000 / 8.0× |
| 体积 | OffFogColor | HeightFog | Layered | Local | FroxelReserved（M8 接口预留） |
| 纹理池 / mip 偏置 | 128MiB / +1.0 | 256MiB / +0.5 | 512MiB / 0 | 1GiB / 0 | 2GiB / −0.5 |
| LOD 偏置 | +1.0 | +0.5 | 0 | 0 | −0.5 |
| LIGHT FX | BloomLow | BloomMedium | BloomHighVolumetric | Full | FullOffline2x |
| 物理表现层 | FullDegrade | ControlledPerceptual | StandardPerceptual | Full | Full |
| RT | Off | Off | Off | RtIfHardware | PtOfflineOrRt |

绑定不变量（代码结构保证 + 测试断言）：

- `authoritative_physics_degraded == false` 于全部档位
  （权威物理永不随档位降级，HF-LOW-05/06）；
- 档位切换不触碰世界/资产句柄（`TierManager` 无此类
  句柄；物理轨迹哈希与资产注册表快照在切换交错下
  逐位不变，测试证明）；
- UI 合成 pass 在全部档位同声明（UI 不随档位降级）；
- L1 内部高度下限 720 为规格规则，`DrsFloorMonitor`
  计数违反帧（不静默接受）。

## 2. 每档允许/禁止能力与降级规则

`evaluate_tier(tier, caps)` 逐轴给出
Allowed / Degraded（具名降级）/ Forbidden（具名禁止）：

| 轴 | 能力要求 | 缺失时规则 |
|---|---|---|
| rt（L3/L4） | ray_tracing + acceleration_structure | **Forbidden**：档位不可运行，具名拒绝；调用方以 `highest_runnable_tier` 回退。RT 永不以替代物冒充 |
| gi（SSGI 档） | compute + storage_image | Degraded → ProbeDynamicLowFreq（记录） |
| reflection（SSR 档） | compute + storage_image | Degraded → Probe（记录） |
| volumetrics（Layered+） | compute + storage_image | Degraded → HeightFog（记录） |
| temporal（SR 档） | compute | Degraded → Taa（SR 关，记录） |
| 分辨率/阴影/远景/粒子/纹理池/LIGHT FX/物理表现 | 无可选能力要求（预算/参数轴） | 恒 Allowed |

切换语义：`TierManager::switch_to` 对 Forbidden 档位以
`Unavailable` 具名拒绝且当前档位不变（无静默回退、无
部分切换）；成功切换报告时序历史重置、阴影/探针缓存
失效、流送预算（= 生效档位纹理池）重算与全部降级
记录。自动选择 `auto_select_tier` 为设备类 + 能力面的
纯函数（软件/CPU 设备 → L0；核显/VirtualGpu → L1；
独显 RT → L3、独显无 RT → L2；再经
`highest_runnable_tier` 收口），同输入同结果（F1）。

## 3. 成本模型（设计预算，非实测性能）

`estimate_tier_cost`：相对像素成本 = 内部像素(M) ×
轴权重和（基础 1.0；GI 0.05/0.25/1.50/4.00；SSR
0.05/0.20/0.50；体积 0.03/0.10/0.25/0.60；Bloom
0.02–0.16；时域 0.03–0.12）；帧缓冲 = 内部像素 × 36B
（HDR+深度+辅助+历史设计类）；阴影 texel = 级联 ×
分辨率² × 光源预算；总内存预算 = 帧缓冲 + 纹理池 +
阴影×4B。默认内部分辨率下相对像素成本单调：
L0 0.57 < L1 1.76 < L2 3.50 < L3 12.72 < L4 52.42
（加权百万像素单位；测试断言单调性与降级后成本
下降）。**该模型是设计预算分配工具，不是性能证据**；
帧时间/帧率结论一律 NOT VERIFIED（V3 前）。

DRS 下限驻留（§3.1 绑定规则）：`DrsFloorMonitor` 纯
逻辑记账——连续驻留 ≥10s 质量告警、≥30s 或滚动 60s
最低档帧占比 >50% 性能失败（HF-LOW-03）、L1 <720p
帧计数。合成序列测试覆盖四种情形；判定通过仍须
V3 实测（V0 只判轨迹逻辑）。

## 4. 帧图映射与 lavapipe 功能矩阵

`build_tier_frame_graph(effective)` 按轴声明 pass：
shadow（级联>0）、depth-prepass、gi（SSGI 档）、ssr
（SSR 档）、main、volumetrics（非 Off）、bloom、
temporal（读 history-in）、history-update（写
history-out；调用方逐帧 ping-pong 交换）、ui-composite
（全档同声明，恒为末 pass）。L4 无级联 shadow pass、
PT GI 无 pass（RT/PT 仅探测预留，阶段②不声明 RT
pass；L3 以 SSGI/SSR 链运行，RT 轴记录为 reserved）。

lavapipe 功能矩阵（测试实测，llvmpipe LLVM 20.1.2，
软件设备）：五档帧图全部 compile + execute + submit
通过，验证层错误 0。**如实记录**：本机 llvmpipe 的
能力探测报告 `ray_tracing=1`（Mesa 暴露 RT 扩展位），
故 L3/L4 在本设备评估为 runnable 并以 SSGI/SSR 链
执行；扩展位存在 ≠ RT 路径已实现/已验证——RT 正式
能力维持 NOT VERIFIED，阶段④时序接口与真实 RT 硬件
证据前不升级。无 RT 能力面下 L3/L4 的 Forbidden
具名拒绝由合成能力面测试覆盖。

功能通过与性能通过分开登记：本节全部为功能证据
（V0）；性能栏恒 NOT VERIFIED。

## 5. 真实 GPU 待验证清单（V3/V4，全部 NOT VERIFIED）

- L1 专项门：P95 ≤33.3ms、P99 ≤50ms、60s 无 >100ms
  流式卡顿、DRS 下限驻留不触发失败窗口（Iris Xe 级
  真实硬件，HF-LOW-01/02/03）；
- L0/L2 帧预算与逐档截图差异可解释性（§8.3）；
- L3/L4 帧预算、SR/FG 后端、RT GI/反射/阴影路径
  （独显硬件；RT 扩展位探测 ≠ 路径验证）；
- DRS 控制器轨迹（§6.5，阶段④）与最低档驻留实测；
- 编辑器低占用预算实测（PERF-LOW-004）；
- 逐地逐档 HQ 截图集（L3/L4 仅真实硬件支持时拍摄）。

## 6. Windows 待验证清单（windows-test-host，全部 NOT VERIFIED）

- 档位框架 Windows 构建/测试（本批代码平台无关，
  随 windows-test-host 恢复第一批绑定 commit 复跑）；
- WIN-NODE-005 可见窗口下档位切换与帧图执行；
- A5 最小化/恢复、A6 可见窗口（DEFECT-001 保留登记）；
- Windows 侧 lavapipe/SwiftShader 能力面复核（RT 扩展
  位、compute 上限）与自动选择结果一致性。

## 7. 后续阶段消费面

阶段③ Forward+ 消费帧图 + 档位轴（阴影级联/预算、
粒子双预算、纹理池准入）；阶段④ 时序接口消费
temporal 轴与 history ping-pong 契约、DRS 控制器
接 `DrsFloorMonitor` 遥测；阶段⑤ LIGHT FX 消费
light_fx 轴与 volumetrics 轴；阶段⑥ WIN-NODE-005
消费 §6 清单；ANR 只做 E02+E01 首门（观察名单不
集成）。
