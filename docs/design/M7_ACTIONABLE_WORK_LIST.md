# M7 载体/模板交付实际可做工作清单

日期：2026-12-18。依据：主聊裁决 2026-12-18（接受 GPT B256 裁决，终止重复证据扫描工作流，B257 不派、不再刷 OV-11/EC3/EC5 证据）；`docs/STATE.md` B256 增补节、`docs/TASK_QUEUE.md` B256 节、`state/project_state.json`、载体门禁矩阵 B203、模板总体矩阵 B203、B95 09/10 定义冻结报告。

## 现状基线（不重刷证据，仅引用）

- 里程碑 6/10；M7 Core PASS/CLOSED，Template Delivery Gate OPEN，M7 PARTIAL/NOT CLOSED。
- READY=NONE；CARRIER_DELIVERED=0/4（racing/platformer_2d/full_3d/arpg 切片 DELIVERED 4/4，仅切片级）；TEMPLATE_DELIVERED=0/7（七模板单元 DELIVERED 7/7，仅单元级；四状态 TESTED 56/56、PASS 56/56、VERIFIED 0/7、DELIVERED 0/7）。
- 交付清单 01–08 已有证据；09 真实 GPU/驱动质量+性能、10 逐类正式资产/音频+Win32 可见窗口 NOT VERIFIED，不可豁免、不可模拟、不可文档替代（B95 冻结）。
- FORMAL_ASSET_DELIVERED=0/4；AUDIO_DELIVERED=0；REAL_GPU=NOT_VERIFIED；CROSS_BOOT=OPEN。
- OV-11 REGISTERED_OPEN/NOT_FROZEN/NOT_EFFECTIVE，EC2 FAIL_ARCHIVE_MISSING、EC3/EC5 未核销——按主聊裁决停止刷证据，等新证据入口，不在本清单内。

分类口径：A=可立即做（不依赖外部证据/新授权）；B=需 GPT 批准（设计/准入/范围裁决）；C=需所有者（保留项：花钱/凭据/公开发布/删文件>20/许可证可见性/试听/真实重启与真机窗口）。预估为单人 agent 工时量级，非承诺。

## A. 可立即做

| # | 内容 | 依赖 | 预估 | 所有者/GPT/真GPU |
|---|---|---|---|---|
| A1 | 持久化后续：六会话（skin/full3d/racing/platformer2d/arpg/gal_vn）已 GPT 测试范围 PASS；做并发同路径 `.tmp` 唯一化（Slice3 已登记债务）、`read_header` 6 处调用方审计收尾、fps_tps/rts_td 两载体持久化评估与接入 | 现有 v1 CRC32 原子写实现；零删除 | 1–2 天 | 否/否/否 |
| A2 | 皮肤权重归一化 `WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001`（OPEN MEDIUM，角色屏前优先）：CPU 参考路径归一化+异常权重（零和/负/NaN）具名拒绝+测试；GPU 路径仅 llvmpipe 软件派发验证，标注 SOFTWARE 范围 | 皮肤契约已冻结（batch12）；llvmpipe | 0.5–1 天 | 否/否/否（真GPU 部分见 C2） |
| A3 | 足部 IK 缺失补齐（愿望清单 §6 已登记）：CPU 参考实现+与动画状态机/地形高度接口+确定性测试 | Q13 动画 PASS/CLOSED；地形高度查询 | 1–2 天 | 否/否/否 |
| A4 | 四载体 Win32 可见窗口证据（清单10 子项）：windows-test-host 前台可见 Session2 逐载体跑包内 standalone+截图+日志，串行单重活、避 ChatPavo 负载；此前 B199–B256 因 windows-test-host 占用 BLOCKED | windows-test-host 空档；交付包 b111+ 已 build/verify exit0 | 0.5 天（四载体） | 否/否/否 |
| A5 | 正式资产程序化生成（清单10 子项，零预算）：四载体逐类程序化/手作资产（地形/道具/UI 皮肤 token 扩展）+资产台账登记来源/许可证；不冒充正式美术，标注程序化范围 | 现仅 DamagedHelmet 样本；皮肤 token 系统 | 2–4 天 | 否/否/否（正式美术品质判定见 C4） |
| A6 | 音频接口层推进：miniaudio D6 准入材料整理（D1/D2 已接受、D3 PARTIAL 无 /dev/snd、D4 Null PASS、D5 windows-test-host WASAPI 虚拟设备 PARTIAL）；Null/软件混音路径四载体接线+underrun 测试 | miniaudio 0.11.26 已登记；AUDIO_IFACE 接口级 | 1 天 | 否/准入裁决见 B3/否 |
| A7 | RTS 债务：RTS-SCALABILITY/PATH-THROUGHPUT/PATH-QUEUE-BOUNDS/PATH-TAIL-LATENCY 限界与背压实现+分级规模复测（5000/10000，环境分组不混基线） | 路径核心债务 batch16 已闭 | 1–2 天 | 否/否/否 |
| A8 | Snapshot/O4 债务的工程侧：snapshot 分配削减设计（B52 DESIGN ONLY）落地实现+原 5ms 断言复验；O4 估计器环境充分结论下做产品侧开销削减。历史红保留、阈值不放宽 | 5ms/1.01 冻结；ESTIMATOR_ENVIRONMENT_SUFFICIENT | 1–2 天 | 否/否/否 |
| A9 | 全量回归补跑：最近全量独立回归 1001/1001（batch37，2026-12-14）、CTest 19/19（B50）；在当前 main 上跑分段 CTest checkpoint+全量，红如实登记不刷绿 | Ubuntu 内存门（MemAvailable≥2.2GB，不足不强起） | 0.5 天 | 否/否/否 |
| A10 | 1.0 愿望清单统一送审材料成册（主聊任务1的已有部分）：§1–8+载具提案+双场景/双配乐+最高标准令+AMD 路线汇编成册待补，所有者发完即送 | `V1_FEATURE_WISHLIST.md` RECEIVED_HOLD_GPT；`SCENE_PRESELECT.md`；`VEHICLE_SYSTEM_PROPOSAL.md` | 0.5 天 | 否/送审时机等所有者发完/否 |
| A11 | 载具系统提案实现准备：VehicleCore+Land/Water/Air 接口与 V1–V10 测试骨架（提案 PROPOSED，未批准范围不进正式里程碑） | 提案 f956c9c | 1 天（骨架） | 否/正式立项见 B4/否 |
| A12 | M8 C5 软件侧收尾：thread+software device-loss 已 CLOSED；C5 整体 OPEN/BLOCKED HARDWARE UNAVAILABLE 的软件可做部分（状态机/恢复路径测试补强） | M8 已合并 main、契约 OVERALL CANDIDATE | 0.5–1 天 | 否/否/否（硬件部分见 C2） |
| A13 | LUT 跨平台确定性 `LUT-CROSS-PLATFORM-DETERMINISM-001`：f64 生成器 Windows 哈希不一致根因定位（冻结资产不变、不重生成同版本、不用容差） | LUT-BR-1.0.0 FROZEN；windows-test-host | 0.5–1 天 | 否/否/否 |

## B. 需 GPT 批准

| # | 内容 | 依赖 | 预估 | 所有者/GPT/真GPU |
|---|---|---|---|---|
| B1 | 模板总体 VERIFIED 判定标准：七单元 DELIVERED、RUNTIME7_OK、两进程 replay 7/7 已备；总体 0/7 的闭合条件（OV-01..OV-10 中 OPEN2/BLOCKED1 的可闭合路径）请 GPT 定版，避免再刷证据 | B164 计数、OV-07 7/7 gate_ok=1 | 送审 1 轮 | 否/是/否 |
| B2 | 持久化 v2/迁移契约：版本支持集、未知版本显式拒绝（B203 十三案 6 案静默接受缺陷已修至 13 案 ACCEPT1/REJECT12 保全）、跨会话兼容策略定版 | B204 分层设计；13 案回归 | 设计+实现 1–2 天 | 否/是/否 |
| B3 | miniaudio D6 Shipping 准入裁决（清单10 音频子项前置） | A6 材料 | 送审 1 轮 | 否/是/否 |
| B4 | 载具系统正式立项与里程碑归属（M7 内/M10+/1.0） | A11 骨架；愿望清单统一送审 | 送审 1 轮 | 否/是/否 |
| B5 | 1.0 愿望清单范围裁决：SSR/后处理/CSM/体积云雾/GI、植被风+SSS、刚体/布料/载具动力学、NavMesh、Agent Runtime Bridge、PSO Cache/Frame Graph/热重载/确定性回放等 §1–8 的 1.0 必做/延期划分（所有者已定全上、不砍工期，GPT 定序） | A10 成册；所有者发完 | 送审 1 轮 | 所有者发完后送/是/否 |
| B6 | M8 契约 OVERALL CANDIDATE→FROZEN 判定（C1–C4/LUT 已冻结，C5 整体 OPEN、C6 Windows NOT COVERED） | A12；C6 Windows 证据可 windows-test-host 补 | 证据 0.5 天+送审 | 否/是/否 |
| B7 | CROSS_BOOT 外部轨道 R1–R7 中非保留项推进（R5 系统级/R6 真实重启/R7 Iris 为保留项，R7 已被所有者否决改走 VM 冒烟+AMD） | B148 冻结登记 | 逐项评估 | 否/是/否 |

## C. 需所有者（保留项/真机窗口）

| # | 内容 | 依赖 | 预估 | 所有者/GPT/真GPU |
|---|---|---|---|---|
| C1 | 清单09 真实 GPU 验收：Ubuntu 版+魔搭 AMD GPU 额度（100h）路线，所有者 2026-12-17 16:35 已定；实例 Vulkan/图形能力未核验，先探针后验收；与 Morrow 抢额度需协调 | 魔搭 AMD 实例可用性；引擎 Ubuntu 构建 | 探针 0.5 天+验收 1–2 天 | 额度协调/验收裁决 GPT/是 |
| C2 | GPU 皮肤/真实驱动质量+性能、C5 硬件 device-loss、TD-M2-03 真显示色彩——均随 C1 同窗口 | C1 | 随 C1 | 同 C1 |
| C3 | CROSS_BOOT 真实重启验证（Muse Ubuntu VM 重启+系统 ICD 持久化）：需所有者授权维护窗口；sudo 可达不等于授权 | 用户级 manifest 为唯一跨重启自足路径（已验证） | 窗口内 0.5 天 | 是/否/否 |
| C4 | 正式美术/音频品质判定与试听：audio-lab (separate, not included) 配乐（盐碱滩公路 60–80 BPM、钻石沙滩高标准版）所有者耳朵裁决；正式资产品质门 | A5/A6；audio-lab (separate, not included) Song Brief | 试听轮次 | 是（试听）/否/否 |
| C5 | 场景开工令：500×500m 盐碱滩公路（5 天，Day1 地形/公路白盒/日落首渲）+冰岛钻石沙滩，均在引擎交付门后、最高标准（阴影/反射/Bloom/大气雾拉满，缺口如实登记） | 交付门进展；B5 定序 | 5 天+约 1 周 | 开工时机/是/真实效果需 C1 |
| C6 | 删文件>20/许可证可见性/公开发布/花钱/凭据类：如 VM 两空目录处置、历史 temp 批量清理、仓库改名 Shuttleforge 的公开面——逐项所有者点头 | 队列63 迁移审计 | 逐项 | 是/否/否 |

## 建议优先级（供主聊排）

1. A4（Win32 四载体，清单10 直接子项，半天）+ A9（全量回归补跑，摸清当前 main 真实状态）。
2. A1 持久化后续 + A2 权重归一化（角色屏前置）+ A3 足部 IK。
3. A10 成册待发（不阻塞，材料先备好）。
4. B1/B3 送审（总体判定标准、D6 准入）——一次送审问清闭合条件，杜绝再刷证据。
5. C1 探针（AMD 实例 Vulkan 能力）——清单09 的唯一现实路径，越早探明越好；额度与 Morrow 协调走主聊。

口径不变：真实 GPU NOT VERIFIED；切片/单元 DELIVERED 不传播载体/总体；历史红不删不改绿；零删除。
