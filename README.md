# Shuttleforge

[![No Claude](https://raw.githubusercontent.com/CyberJoy1995/no-claude/main/badge.svg)](https://github.com/CyberJoy1995/no-claude) [![No Claude](https://noclaude.spacepixel.cn/badge/s/3.svg)](https://noclaude.spacepixel.cn/s/3) · [拒绝 Anthropic 训练声明](https://github.com/CyberJoy1995/no-claude/blob/v0.1.0-preview.1/NO-CLAUDE.md)

> ## ⚠️ 未开发完成 / Work in progress — not production-ready
>
> 本仓库是开发中的原生 AI 游戏引擎源码快照，**尚未开发完成，不可用于生产**。
> 未完成的部分（实验性音频适配器、内部证据/报告、正式美术与音频资产、模板交付载体等）
> **未公开**，保留在本地继续开发。公开内容为大部分引擎源码，供学习与评估。
>
> This repository is a source snapshot of a native AI game engine **still under
> development. It is not finished and not production-ready.** Unfinished parts
> (experimental audio adapter, internal evidence/reports, formal art/audio
> assets, template delivery carriers) are **not included** and remain in local
> development. Most of the engine source is published here for study/evaluation.

原生 AI 游戏引擎：C++20 核心、Vulkan 优先渲染、原生编辑器，运行时不含网页技术。
原名 WEFTFORGE，2026-12-17 更名为 Shuttleforge（源码内 `weftforge` 命名空间为历史名称）。
Native AI game engine: C++20 core, Vulkan-first rendering, native editor, no web
technology in the game runtime. Formerly WEFTFORGE, renamed Shuttleforge on
2026-12-17 (the `weftforge` namespace in code is the historical name).

## 真实状态 / Honest status (2026-12-25)

| 里程碑 Milestone | 状态 Status |
|---|---|
| M0–M6 基础/内核/图形/编辑器/世界/物理/环境 | ✅ 已完成 (core closed) |
| M7 模板交付门 Template delivery gate | 🔄 **未关闭** — carrier 0/4, template 0/7, READY NONE |
| M8 天空/海洋/体积云 Sky, ocean, volumetric clouds | 🔄 推进中 in progress |
| M9 捕获/编码 Capture & encode | 🔄 推进中 in progress |
| M10+ Sequencer/过场 | 🔄 推进中 in progress |
| M11+ 展示场景 Showcase scenes | 🔄 推进中，正式资产未完成 formal assets pending |
| M8–M11 第六刀 Sixth cut (2026-12-25) | 🔄 云对比/近岸去带/礁石轮廓 v4 预览、严格 VBV GOP bits 预算、溶解播放合并求值、冰透光代理+天气草风 16s 闭合；软件层证据，非真实 GPU |
| M8–M11 第七+八刀 Seventh+eighth cut (2026-12-25) | 🔄 云形状场 v5/sky 去紫 v6 预览、GOP 预算水位重分配、真捕获帧 240 帧编码全链、溶解双画面混合+播放时钟、冰材质图参数/编辑器数据层、formal 资产需求清单（present=0）；软件层证据，非真实 GPU，4K 未渲 |
| M8–M11 第九刀 Ninth cut (2026-12-25) | 🔄 云下缘压暗/billow 频率 v7 预览、preset v5 三后端+Metal 同步、M9 捕获链 640×360（目标码率 88.3%，sliding-window FAIL 保留不掩盖）、M10 音频主时钟同步模型、M11 formal 资产许可证门（合成占位具名拒绝，present=0）；软件层证据，非真实 GPU/真实音频设备 |
| M8–M11 第十刀 Tenth cut (2026-12-25) | 🔄 M8 v8 边缘侵蚀梯度 +35.3%（preset v6 三后端+Metal 同步）、M9 VBV 收紧滑动窗转绿（旧红保留不掩盖）、M10 呈现节拍 vsync 模型、AICL 包批量加载（拓扑/隔离/回滚 e2e）、M11 资产导入流水线数据层；A3 在线 AI 通道**未授权未做**；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**，软件层证据非实机 |
| M8–M11 第十一刀 Eleventh cut (2026-12-25) | 🔄 M8 v9 云内 billow+天空暖化（preset v7 三后端+Metal 同步）：薰衣草色偏 5.15%→0.17%，但梯度 -18%（颗粒感权衡，如实记录不掩盖）；M9 海滩内容 VBV 复验：滑动窗 2.532Mbps 门 PASS、平均码率达目标 98.4%、PSNR 43.02dB；M10 音画对齐（音频主时钟 × vsync 网格）；AICL 包控制台行数据层；M11 导入流水线 QEM LOD executor；A3 在线 AI 通道**未授权未做**；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第十二刀 Twelfth cut (2026-12-25) | 🔄 M8 v10 云梯度补回（preset v8 三后端+Metal 同步）：梯度对 v9 +29.8% 超 v8、薰衣草 0.15%、奶油占比 41.71% 基本持平（如实）；M9 U_TIME 逐帧真重渲 240 帧捕获链：滑动窗 2.324Mbps 门 PASS、均值达目标 94.5%、PSNR 43.41dB（静态机位）；M10 溶解帧呈现偏移（首次呈现 mean -12.32ms/max 16.67ms）；AICL 合并编辑器面板数据层；M11 QEM 接 glTF 解析网格 glb 往返（合成球非 formal，formal_assets=0）；A3 在线 AI 通道**未授权未做**；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**，软件层证据非实机 |
| M8–M11 第十三刀 Thirteenth cut (2026-12-25) | 🔄 M8 v11 奶油天空治理（preset v9 三后端+Metal 同步）：奶油占比 41.71%→33.32%（-8.39pp）、薰衣草 0.00%、云梯度 2.245 不低于 v10，但 mean lum 163→145 整体变暗（如实记录权衡）；M9 机位运动（yaw pan/sway/dolly 由 U_TIME 驱动）逐帧真重渲捕获：滑动窗 2.281Mbps 门 PASS、均值达目标 99.2%、PSNR 33.79dB；M10 溶解+音频联合呈现报告 JSON 工具；AICL 面板轮询增量 diff 数据层；M11 Model Forge wmfproj 互操作校验（具名拒绝，formal_assets=0）；A3 在线 AI 通道**未授权未做**；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal 0，软件层证据非实机 |
| M8–M11 第十四刀 Fourteenth cut (2026-12-25) | 🔄 M8 v12 变暗回滚约一半（preset v10 三后端+Metal 同步，非均匀回滚）：mean lum 145→152.25、奶油占比 34.04%（≤36% 上限）、薰衣草 0.024%、云梯度 2.359；OpenGL 同 preset 对照 diff mean abs 0.774/255；M9 机位运动 profile 权衡实测（2.5M 收紧档 PSNR 34.96、滑动窗 2.835 门 PASS，3M 档滑动窗 3.432 超上限），**默认档未改**；M10 全片溶解+切镜+漂移对齐报告；AICL 面板 diff 控制台文本渲染；M11 wmfproj 校验进导入流水线门 + QEM toy e2e（formal_assets=0）；A3 在线 AI 通道**未授权未做**；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第十五刀 Fifteenth cut (2026-12-26) | 🔄 M8 v13 云去褐（preset v11 三后端+Metal 同步）：阴影 R-B +18.47→+4.36 中性冷灰、受光面 +28.19 暖白、奶油占比 29.41%、薰衣草 0.401%、云梯度 2.572；真蓝阴影与薰衣草门存在取舍（如实记录，未宣称两者同时最优）；M9 VbvProfile 注册表（default_2m 默认 / tight_2p5m）+ 捕获链 M9_PROFILE 选择 dry-run 验证，**tight 档未做真编码验证**；M10 全片 offset 时间序列峰值保留降采样可视化 JSON；AICL 面板 poll demo 真跑 good→broken→fixed；M11 导入批队列模拟波次（SIMULATED_WAVES_NO_THREADS，失败隔离，formal_assets=0）；A3 在线 AI 通道**未授权未做**；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第十六刀 Sixteenth cut (2026-12-26) | 🔄 M8 v14 银边柔化+teal 带治理+礁石法线层（preset v12 三后端+Metal 同步）：奶油占比 31.00%（≤36% 但较 v13 的 29.41% 变差，如实记录）、薰衣草 0.411%、云梯度 2.352、阴影 R-B +3.69；银边像素（lum≥220）96→46、teal 33.13%→18.05%、礁石梯度 +3.6–4.5%；M9 tight_2p5m 真编码滑动窗 2.830Mbps 实测 PASS（上界 3.36 不保证、**默认档未改**、PSNR 35.10）；M10 offset 序列独立 SVG 导出；AICL 面板批量 demo 真跑；M11 导入批真线程池（与串行哈希一致、TSan 干净，formal_assets=0）；A3 在线 AI 通道**未授权未做**；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第十七刀 Seventeenth cut (2026-12-26) | 🔄 M8 v15 中央 teal 浪脊 SSS 浪高门控+礁石 albedo 裂纹网络/AO+海面反射奶油回调（preset v13 三后端+Metal 同步，MSL/WGSL 未编译、OpenGL 本刀未渲 NOT_VERIFIED）：奶油占比 31.00%→29.53%（≤32%）、薰衣草 0.411%、云梯度 2.352、阴影 R-B +3.69、近岸 teal 18.05%→8.53%、中央带 teal 15.70%→5.32%、礁石梯度 +11/+16%；中央暗 teal 槽带与右侧斑块残留、反射转灰紫灰、礁石仍浮贴脉络环、云软团，**非照片级**（如实记录）；M9 编码档自动选型建议器（锚定实测表，tight 档上界 3.36 guarantees=false 明写，要求保证须用 default 档或具名拒绝，硬件编码 NOT_VERIFIED）；M10 全片 SVG demo 端到端产出（真实 vsync/GPU/音频 NOT_VERIFIED）；AICL 编辑器 GUI 控件树数据绑定层（无窗口、不执行，A3 在线 AI 通道**未授权未做**）；M11 线程池批量取消/超时协作具名结果（TSan 干净，formal_assets=0）；advance17 测试 291 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第十八刀 Eighteenth cut (2026-12-26) | 🔄 M8 v16 暗 teal 槽带石板混色+SSS 去饱和+海面反射粗糙度分层去饱和/灰紫 G 抬升+两层礁石接触 AO/基部 AO（preset v14 三后端+Metal 同步，MSL 未编译 NOT_VERIFIED）：奶油占比 29.53%→26.28%（≤32%）、薰衣草 0.411%、云梯度 2.352、阴影 R-B +3.69、近岸 teal 8.53%→4.64%（<8%）、中央带 teal 5.32%→2.51%、灰紫近岸/中央 6.70%/5.25%→0、海面行灰紫 11.17%→3.66%、礁石梯度守住、接触带亮度 56.4→53.4 / 119.7→114.7；暗波面带变薄但仍在、礁石平底仍浮贴泡沫线、云软团，**非照片级**、4K 未渲（如实记录）；M9 捕获链 auto 选档（经第十七刀建议器、具名选择日志，tight 档上界 3.36 guarantees=false 明写，未知模式/auto 缺复杂度具名拒绝不回落，**默认档未改**，dry-run 6 例实跑，硬件编码 NOT_VERIFIED）；M10 多轨 offset SVG 溶解区间带+切点标记层（XML 转义、具名拒绝、ElementTree 解析合法，真实 vsync/GPU/音频 NOT_VERIFIED）；AICL 控件树增量更新（消费面板 diff、与全量重建哈希一致，无 GUI，A3 在线 AI 通道**未授权未做**）；M11 批处理进度事件流 QUEUED/STARTED/PROGRESS/DONE/FAILED/CANCELLED/TIMEOUT（终局按 schedule 序、汇总哈希确定性，TSan 干净，formal_assets=0）；advance18 测试 443 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第十九刀 Nineteenth cut (2026-12-26) | 🔄 M8 v17 glitter 路径展宽+波谷面 face-lift+SSS 断续门控、礁石底缘位移/泡沫断续、沙粒距离衰减（preset v15 三后端+Metal 同步，MSL/WGSL 仅生成文本、OpenGL 仅 glslang 过未渲 NOT_VERIFIED）：奶油占比 26.28%→22.73%（≤30%）、薰衣草 0.411%、云梯度 2.352、近岸 teal 4.64%→1.93%（<6%）、中央带 teal 2.51%→0.84%、泡沫带亮像素 28.55%→10.18%、沙噪远处 -53%；暗波面带打碎成斑块但中央暗斑仍在、lum<90 0.70%→1.83% 分段更暗、礁石底缘仍近直带/远礁平底浮水、泡沫仍 chunky、近沙像鹅卵石、云软板，**非照片级**、4K 未渲（如实记录）；M9 auto 选档真编码验证**推荐未成立**（tight 档实测窗 3,031,632bps 超 cap +1.05%，上界 3.36 guarantees=false 真实兑现、cap 未偷抬、**默认档未改**；要求保证回落 default 档窗 2,669,072bps 守住；推荐器只看 mean 不看 peak 为已知盲区，本例为证，硬件编码 NOT_VERIFIED）；M10 多轨 SVG 接全片 demo（溶解带/切点标记、ElementTree 解析合法，真实 vsync/GPU/音频 NOT_VERIFIED）；AICL 控件树选择/焦点状态模型（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 进度事件流控制台文本快照（确定性断言，无真实终端渲染实测，formal_assets=0）；advance19 测试 341 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十刀 Twentieth cut (2026-12-26) | 🔄 M8 v18 泡沫细层/羽化+沙粒 0.052→0.027m 法线距离曲线+glitter 宽叶（preset v16 三后端+Metal 同步，MSL/WGSL 仅生成文本未编译、OpenGL 仅 glslang 过未渲 NOT_VERIFIED）：奶油占比 22.73%→18.90%（≤28%）、薰衣草 0.411%、云梯度 2.352、近岸 teal 1.93%→1.53%（<4%）、中央带 teal 0.84%→0.62%、泡沫亮像素 10.18%→7.78%；水线仍有平白泡沫斑像糊、中远沙偏平过匀、中央石板色波面斑块硬边、礁石 blob 底缘近直带/远礁平底、云软板，**非照片级**、4K 未渲（如实记录）；M9 推荐器 peak 锚点修复（peak/mean>3.0 强制 require guarantee、只收紧不放宽，v17 实测 ratio 4.82 由 tight 回落 default 具名理由，advance19 同帧实测窗 2,669,072bps 单元回放 held=true、本刀未真编码明示；**旧红保留**：tight 档实测窗 3,031,632bps 超 cap 记录具名常量未抹除、旧 mean-only 路径仍验 held=false，硬件编码 NOT_VERIFIED）；M10 SVG offset 峰值标注单轨+多轨（最大 \|peak\| ring+leader+标签、XML 转义、非法具名拒绝无半成品、ElementTree 解析合法，真实 vsync/GPU/音频 NOT_VERIFIED）；AICL 控件树键盘导航上下/翻页钳制/NextError 无回绕（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 进度控制台接批处理 demo 真跑 toy 批 6 item（done=5/failed=1、7 快照、formal_assets=0，多 worker 交错序/真资产批 NOT_VERIFIED）；advance20 测试 581 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十一刀 Twenty-first cut (2026-12-26) | 🔄 M8 v19 泡沫 chip-noise 打碎+沙面各向异性风纹条纹+波面法线柔化（preset v17 三后端+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油占比 18.90%→18.77%（≤24%）、薰衣草 0.411%、云梯度 2.352、近岸 teal 1.53%→1.03%（<3%）、中央带 teal 0.62%→0.32%、泡沫亮像素 7.78%→6.86%；泡沫膏状斑块/湿沙偏平/中央石板色斑块/礁石 blob 底缘残留、波面带对比 20.9→22.3 变差，**非照片级**、4K 未渲（如实记录）；M9 peak 锚点同帧真重编码验证 held=true（窗 2,669,072bps ≤ cap、PSNR 44.37dB；**旧红保留**：tight 档实测窗 3,031,632bps 超 cap 记录未抹除，硬件编码 NOT_VERIFIED）；M10 SVG 峰值标注接全片 demo；AICL 键盘导航面板光标文本渲染（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 多 worker 交错确定性 canonical 汇总（workers=1/2/4 哈希一致、TSan 干净，formal_assets=0）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十二刀 Twenty-second cut (2026-12-26) | 🔄 M8 v20 泡沫厚度半透明/湿沙透底+风纹方向场弯曲/频率抖动+太阳盘/辉光分层（preset v18 三后端+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油占比 18.77%→19.72%（≤22%，较上刀变差如实记录）、薰衣草 0.440%、云梯度 2.418、近岸 teal 1.09%、中央带 teal 0.35%（<2%）、左礁泡沫亮像素 2.32%→1.58%、太阳 lum≥240 像素 12,471→692；泡沫膏状/暗薄斑块、前景沙丘带过规整、太阳中心淡奶油晕、石板色波面/礁石 blob 残留，**非照片级**（如实记录）；M9 推荐器多内容回归集（synthetic/camera/beach 来源标注，**旧红保留**：tight 档实测窗 3,031,632bps 超 cap 记录未抹除，硬件编码 NOT_VERIFIED）；M10 SVG 批量导出+索引 JSON（非法具名拒绝无半成品）；AICL 真 poll 光标序列 demo（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 确定性裁决控制台渲染（formal_assets=0）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十三刀 Twenty-third cut (2026-12-26) | 🔄 M8 v21 太阳盘真橙+临边昏暗/前景沙尺度/波面天空渐变反射+色散（preset v19 三后端+Metal 同步，Shader.metal v21，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油占比 19.72%→20.70%（≤22% 上限内但较上刀变差，如实记录）、薰衣草 0.44%、云梯度 2.418、teal 1.08%/0.36%（<2%）、太阳盘心 (249,246,236)→(242,197,85) R-B=157 真橙、沙面 FFT 高频份额 ×2、中央 dark<110 16.24%→18.04% 变差；蛋黄临边环/奶油晕/沙丘带/石板色波面/礁石 blob 残留，**非照片级**（如实记录）；M9 regression 捕获链 dry auto-run 三类 constructed-labelled（**旧红保留**：tight 档实测窗 3,031,632bps 超 cap 记录未抹除，硬件编码 NOT_VERIFIED）；M10 SVG batch index verify（hash/peak 校验、具名拒绝）；AICL package-batch cursor demo 真跑 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 verdict render 真线程池 batch demo（workers=1/4 哈希一致、TSan 干净，formal_assets=0）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十四刀 Twenty-fourth cut (2026-12-26) | 🔄 M8 v22 太阳蛋黄环治理（临边曲线抬升平滑，色相差 6.71°→1.85°）+前景沙丘带距离波长缩放+中央 dark<110 18.04%→15.34% 回调（preset v20 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 20.70%→20.07%（≤22%）、薰衣草 0.44%、云梯度 2.418、teal 1.11%/0.35%（<2%）；扁平橙币盘/奶油晕/石板波面/礁石 blob 残留，**非照片级**；M9 dry regression 真编码抽查 beach_v17 窗 2,669,072bps≤cap、PSNR 44.37dB、held=true（**旧红 3,031,632bps 保留未抹**，硬件编码 NOT_VERIFIED）；M10 SVG batch export-index-verify-tamper-restore 链 demo；AICL package cursor error-detail 展开真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 verdict+progress 合并快照真线程 batch（workers=1/4 哈希一致、TSan 干净，formal_assets=0）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十五刀 Twenty-fifth cut (2026-12-26) | 🔄 M8 v23 太阳币盘内辉光渐变/垂直消光+奶油晕收窄进 HG 前向瓣+石板波面菲涅尔曲线反射（preset v21 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 20.07%→19.58%（≤21%）、薰衣草 0.43%、云梯度 2.397、teal 1.13%/0.36%（<2%）、中央 dark<110 15.34%→14.52%（≤16%）、太阳框奶油 43.98%→41.20%；贴纸描边橙 rim/色相差升至 4.65°/奶油地平带/石板-teal 带/礁石 blob 残留，**非照片级**；M9 camera 类真编码抽查（derived frames 披露，窗 2,914,808bps≤cap、PSNR 43.20dB、held=true、guarantees=false，**旧红 3,031,632bps 保留未抹**，硬件编码 NOT_VERIFIED）；M10 SVG batch index verify-failure recovery sequence；AICL error-detail Enter toggle 真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 merged snapshot console 定宽渲染（workers=1/4 哈希一致、TSan 干净，formal_assets=0）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十六刀 Twenty-sixth cut (2026-12-26) | 🔄 M8 v24 太阳贴纸描边羽化色相桥+地平奶油带分段渐变+石板波面去灰保 B（preset v22 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 19.58%→19.05%（≤20%）、薰衣草 0.38%、云梯度 2.411、teal 1.07%/0.34%（<2%）、中央 dark<110 14.47%（≤15%）、太阳框奶油 41.20%→32.18%、色相差 4.65°→3.59°；太阳苍白扁黄币/奶油晕羽化/石板灰紫波面/礁石 blob/云软板残留，**非照片级**、4K 未渲（如实记录）；M9 camera 新鲜逐帧重渲 240 帧抽查（窗 2,677,960bps≤cap、PSNR 37.87dB、held=true、guarantees=false，**旧红 3,031,632bps 保留未抹**，硬件编码 NOT_VERIFIED）；M10 SVG batch tamper localization 具名定位被改文档；AICL Enter+poll heal-prune sequence 真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 verdict+progress+determinism 三合一报告（workers=1/4 哈希一致、TSan 干净，formal_assets=0）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十七刀 Twenty-seventh cut (2026-12-26) | 🔄 M8 v25 太阳苍白币盘层级治理/前向散射暖核+奶油晕收紧+海面石板紫三段天空反射（preset v23 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 19.05%→18.98%（≤19%）、薰衣草 0.42%、云梯度 2.464、teal 0.65%/0.19%（<2%）、中央 dark<110 14.66%（≤15%）、太阳核饱和度 0.685 层级翻转；奶油天中小扁盘/石板波面/礁石 blob 残留，**非照片级**、4K 未渲（如实记录）；M9 fresh-rerender 第四回归类钉住（240 帧、窗 2,677,960bps≤cap、PSNR 37.87dB、held=true、guarantees=false，**旧红 3,031,632bps 保留未抹**，硬件编码 NOT_VERIFIED）；M10 SVG batch tamper-localization audit JSON 固定键序；AICL expansion events 进 panel diff（fields=[expanded]、具名拒绝，纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 deterministic report hash 排除 live order（workers=1/4 一致，formal_assets=0）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十八刀 Twenty-eighth cut (2026-12-26) | 🔄 M8 v26 地平奶油带收窄+饱和度渐变（带内奶油 97.47%→35.98%、全帧奶油 18.98%→9.70%）+辉光环径向单调（环高出盘面 33.1→20.3，**环仍亮于盘面**）+石板波面空间粗糙度（preset v24 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 9.70%、薰衣草 0.34%、云梯度 2.663、teal 0.68%/0.22%（<1.5%）、中央 dark<110 14.53%（≤15%）；小扁金币太阳/玫瑰灰天空/石板 mauve 海/礁石 blob 残留，**非照片级**、4K 未渲（如实记录）；M9 four-category dry batch all-or-nothing（**旧红 3,031,632bps 保留未抹**，硬件编码 NOT_VERIFIED）；M10 audit JSON × batch index cross-check 具名 mismatch；AICL diff expanded field text `[v]`/`[>]` markers 交叉验证（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 deterministic dual-text side-by-side render（formal_assets=0）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第二十九刀 Twenty-ninth cut (2026-12-26) | 🔄 M8 v27 天空玫瑰灰渐变+云影染色+太阳盘放大/软边+海面 mauve 细节频率空间调制（preset v25 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 9.70%→11.82%（≤14%，**天空回暖代价如实记录**）、薰衣草 0.09%、云梯度 2.774、teal 0.49%/0.19%（<1.5%）、中央 dark<110 13.94%（≤15%）；扁金币太阳/**环仍亮于盘面**/玫瑰灰地平/石板 mauve 海/礁石 blob 残留，**非照片级**、4K 未渲（如实记录）；M9 dry batch rotate 真编码抽查 synthetic_static（窗 766,416bps≤cap、PSNR 45.24dB、held=true、guarantees 双一致口径，**旧红 3,031,632bps 保留未抹**，硬件编码 NOT_VERIFIED）；M10 audit cross-check 11 阶段链 tamper-localize-restore-reverify；AICL expanded `[v]`/`[>]` marker poll sequence 真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 dual-text thread batch（workers=1/4 哈希一致，formal_assets=0）；advance29 测试 400 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十刀 Thirtieth cut (2026-12-26) | 🔄 M8 v28 地平带奶油回调（带内奶油 50.39%→38.34%）+太阳折射压扁盘深（环高出盘面 16.4→7.7，**环仍亮于盘面**）+海面 mauve 各向异性细节（preset v26 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 11.82%→11.03%（≤12%）、薰衣草 0.09%、云梯度 2.776、teal 0.02%/0.01%（<1.5%）、中央 dark<110 14.35%（≤15%）；小金币太阳/玫瑰灰地平/近岸玻璃 mauve/礁石 blob 残留，**非照片级**、4K 未渲（如实记录）；M9 rotate 真编码 camera_motion tight 档（窗 2,791,768bps≤cap、PSNR 41.92dB、held=true、guarantees=false，**旧红 3,031,632bps 保留未抹**，硬件编码 NOT_VERIFIED）；M10 batch 双篡改定位（mismatched=2、unaffected=3）；AICL marker+keyboard nav focus sequence 真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 dual-text+progress stream merge（workers=1/4 哈希一致，formal_assets=0）；advance30 测试 504 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十一刀 Thirty-first cut (2026-12-26) | 🔄 M8 v29 近岸玻璃 mauve 粗糙度/去饱和+太阳 moat-ring 填充（环高出盘面 +7.7→-7.19）+云暗顶受光（preset v27 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 11.03%→10.08%（≤12%）、薰衣草 0.00%、云梯度 2.572、teal 0.10%/0.05%（<1%）、中央 dark<110 14.65%（≤15%）；小扁淡黄币太阳/暗暖灰软板云/近岸 teal-grey 脊带残留，**非照片级**、4K 未渲（如实记录）；M9 rotate 真编码 beach_v17 peak-fallback default_2m 档（guarantees=true、窗 2,336,448bps≤cap、PSNR 45.34dB、held=true，**旧红 3,031,632bps 保留未抹**，硬件编码 NOT_VERIFIED）；M10 双篡改 audit JSON 多处定位；AICL nav+error-detail merged render 真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 progress stream deterministic report hash chain（workers=1/4 哈希一致，formal_assets=0）；advance31 测试 739 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十二刀 Thirty-second cut (2026-12-26) | 🔄 M8 v30 太阳盘缘大气散射软边（moat 保持填充，环低于盘心 5.04、moat +0.31）+云对流塔垂直拉伸+近岸 glitter lobe 加宽（preset v28 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 10.08%→10.45%（≤12%，海面奶油代价如实披露）、薰衣草 0.00%、云梯度 2.511、teal 0.10%/0.05%（<1%）、中央 dark<110 14.59%（≤15%）、云顶 dark<90 40.70%→36.40%；淡天上小扁盘/顶部暗暖灰软板、无真积云塔/近岸 teal-grey 脊面镜面块残留，**非照片级**、4K 未渲（如实记录）；M9 rotate 真编码 fresh 类收官四类 tight 档（guarantees=false、窗 2,629,416bps≤cap、PSNR 47.07dB、held=true，**旧红 3,031,632bps 保留未抹**；合成 CPU 逐帧重渲如实披露、非 tri 帧，硬件编码 NOT_VERIFIED）；M10 multi-localized audit cross-check；AICL merged render poll-heal detail prune named events 真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 hash-chain console verify rows（workers=1/4 哈希一致，formal_assets=0）；advance32 测试 535 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十三刀 Thirty-third cut (2026-12-26) | 🔄 M8 v31 云顶软板内部光梯度/自阴影斑驳+近岸镜面块粗糙度斑块+沙纹方向场弯曲（preset v29 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 10.45%→10.08%（≤12%）、薰衣草 0.00%、云梯度 2.598、teal 0.19%/0.09%（<1%，较上刀上升如实披露）、中央 dark<110 14.49%（≤15%）、云顶 dark<90 36.40%→35.86%、近岸 grad_dx 8.77→9.28 平亮块变差；平暗暖灰软板云、无真积云/近岸镜面斑块/沙地形带残留，**非照片级**、4K 未渲（如实记录）；M9 rotate 第二轮 synthetic_static 真编码 default_2m 档（guarantees=true、窗 2,261,352bps≤cap、PSNR 47.94dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生如实披露，硬件编码 NOT_VERIFIED）；M10 cross-check batch-export 全链 12 阶段；AICL detail-transition × diff 事件流合并真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 chain-verify rows + deterministic report 合并文本（workers=1/4 哈希一致，formal_assets=0）；advance33 测试 541 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十四刀 Thirty-fourth cut (2026-12-26) | 🔄 M8 v32 近岸平亮镜面块回退（非对称斑块粗糙度）+沙纹振幅空间包络+云底暗/顶亮单 vert_w 接缝（preset v30 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 10.08%→10.22%（≤12%）、薰衣草 0.00%、云梯度 2.587、teal 0.10%/0.06%（<1%）、中央 dark<110 14.56%（≤15%）、平亮块 0.89%→0.56%（grad_dx 9.282→8.707）、bright≥230 5.62%→6.36% **变差如实披露**；近岸镜面斑块/沙地形带/云软板无真积云残留，**非照片级**、4K 未渲（如实记录）；M9 rotate 第二轮 camera_motion 真编码 tight 档（guarantees=false、窗 2,791,768bps≤cap、PSNR 41.92dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生 pan-crop 如实披露，硬件编码 NOT_VERIFIED）；M10 full-chain 三处篡改定位（11 阶段 mismatched=3）；AICL event-merge 文本渲染序列真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 merged text + chain console 合并报告（workers=1/4 哈希一致，formal_assets=0）；advance34 测试 753 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十五刀 Thirty-fifth cut (2026-12-26) | 🔄 M8 v33 近岸白镜面斑 spec 能量归一化+云奶油下缘冷色调+地平饱和度阶跃（preset v31 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 10.22%→9.89%（≤12%）、薰衣草 0.00%、云梯度 2.584、teal 0.10%/0.06%（<1%）、中央 dark<110 14.56%（≤15%）、近岸 bright≥230 6.364%→5.647%、云顶奶油 9.42%→7.74%、平亮块 0.56% **未降如实披露**、地平带奶油阈值崖升**如实披露**；镜面斑块/云软板/苍白地平残留，**非照片级**、4K 未渲（如实记录）；M9 rotate 第二轮 beach_v17 真编码 default_2m 档（guarantees=true、窗 1,627,072bps≤cap、PSNR 48.67dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生 pan-crop 如实披露，硬件编码 NOT_VERIFIED）；M10 multi3 audit cross-check（mismatched=3）；AICL text-sequence × diff event cross-check 真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 merged report × hash-chain 全段校验（workers=1/4 哈希一致，formal_assets=0）；advance35 测试 1411 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十六刀 Thirty-sixth cut (2026-12-26) | 🔄 M8 v34 近岸镜面几何斑块 ridge-warp+云积云塔原型+地平橙线软化（preset v32 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 9.89%→8.94%（≤12%）、薰衣草 0.00%、云梯度 2.584→2.850、teal 0.03%/0.01%（<1%）、中央 dark<110 14.70%（≤15%，较上刀上升如实披露）、平亮块 0.56%→0.33%、云顶 dark<90 35.59%→24.48%、地平带奶油 41.21%→28.50%；镜面板块/云板苍白洞/积云塔不可读/地平桃色线残留，**非照片级**、4K 未渲（如实记录）；M9 rotate 第二轮 fresh 真编码 tight 档（guarantees=false、窗 2,592,944bps≤cap、PSNR 47.07dB、held=true，**旧红 3,031,632bps 保留未抹**；合成 CPU 逐帧重渲如实披露、非 advance26 tri 帧，硬件编码 NOT_VERIFIED）；M10 multi3 cross-check 全链 11 阶段（mismatched=3）；AICL cross-check × event-stream 文本合并真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 全段校验 × console 合并报告文本（workers=1/4 哈希一致，formal_assets=0）；advance36 测试 1043 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十七刀 Thirty-seventh cut (2026-12-26) | 🔄 M8 v35 云板苍白洞噪声中心填充/碎裂+廉价密度阴影填充+积云塔间隙雕刻/侧翼侵蚀+地平桃线去饱和（preset v33 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 8.94%→7.02%（≤12%）、薰衣草 0.00%→0.08%（<0.5%）**变差如实披露**、云梯度 2.990、teal 0.02%/0.01%（<1%）、中央 dark<110 14.79%（≤15%，余量仅 0.21pp）、云顶 dark<90 24.48%→22.73%、地平带奶油 28.50%→15.10%、苍白透镜占比持平与塔柱对比变差**如实披露**；苍白透镜杏仁/云板积云塔不可读/地平桃色线残留，**非照片级**、4K 未渲（如实记录）；M9 rotate 第三轮 synthetic_static 真编码 default_2m 档（guarantees=true、窗 2,261,352bps≤cap、PSNR 47.94dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生如实披露，硬件编码 NOT_VERIFIED）；M10 multi3 全链 + audit JSON 导出 cross-check 13 阶段（mismatched=3）；AICL merged text × keyboard nav 序列校验真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 merged report 文本 + hash-chain 尾行（workers=1/4 哈希一致，formal_assets=0）；advance37 测试 985 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十八刀 Thirty-eighth cut (2026-12-26) | 🔄 M8 v36 苍白透镜廉价密度薄带塔填充+密度地板+塔柱 alpha 软上限+近岸镜面粗糙度地板（preset v34 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 7.02%→6.97%（≤12%）、薰衣草 0.08%→0.33%（<0.5%）**变差如实披露**、云梯度 2.963、teal 0.03%/0.02%（<1%）、中央 dark<110 14.68%（≤15%，余量 0.32pp）、透镜占比 9.6%→8.3%、列对比变差**如实披露**；透镜杏仁/云板塔不可读/近岸镜面片残留，**非照片级**、4K 未渲；M9 rotate 第三轮 camera_motion 真编码 tight_2p5m 档（guarantees=false、窗 2,791,768bps≤cap、PSNR 41.92dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生如实披露，硬件编码 NOT_VERIFIED）；M10 十三阶段 + batch 多文档导出索引 16 阶段（mismatched=3）；AICL nav 序列 × 错误详情展开合并校验真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 hash-chain 尾行 × 控制台校验行合并（workers=1/4 哈希一致，formal_assets=0）；advance38 测试 1095 断言；另含 Windows 可移植性回写（rusage/clock shim、Catch2 括号、__builtin 便携化、getenv C4996、batch50 空 vector 崩溃修复；Windows 真机复验 NOT_VERIFIED）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第三十九刀 Thirty-ninth cut (2026-12-26) | 🔄 M8 v37 透镜边缘碎裂+薰衣草压低+近岸蓝灰（preset v35 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 6.97%→7.35%（≤12%）**变差如实披露**、薰衣草 0.33%→0.17%（<0.5%）、云梯度 3.035、teal 0.0%/0.0%（<1%）、中央 dark<110 14.33%（≤15%）、透镜占比 8.3%→6.8%、云顶 dark<90 30.08% **变差如实披露**；透镜杏仁/云板塔不可读/近岸镜面片残留，**非照片级**、4K 未渲；M9 rotate 第三轮 beach 真编码 default_2m 档（guarantees=true、窗 1,627,072bps≤cap、PSNR 48.67dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生如实披露，硬件编码 NOT_VERIFIED）；M10 十六阶段 + audit 导出 cross-check 18 阶段（mismatched=3）；AICL detail 合并 × event-stream 文本真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 合并校验 × hash-chain 全段（workers=1/4 哈希一致，formal_assets=0）；advance39 测试 950 断言；Windows 验证记录：构建 417/417、CTest 26/28、unit 崩溃已定位修复、Windows 复验 **NOT_VERIFIED**（Windows 证据不冒充 Linux canonical）；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十刀 Fortieth cut (2026-12-26) | 🔄 M8 v38 云板更暗回调保透镜碎化+杏仁左缘细碎雕刻+两石间蓝灰浪面转暖灰（preset v36 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 7.35%→7.21%（≤12%）、薰衣草 0.17%→0.37%（<0.5%）**变差如实披露**、云梯度 3.645、teal 0.0%/0.0%（<1%）、中央 dark<110 14.33%→12.40%（≤15%）、云顶 dark<90 30.08%→22.16% 回调到位、透镜占比 6.8%→6.4%、近岸蓝灰 15.46%→0.83%；云板仍暗板塔不可读/透镜淡翼/镜面片残留，**非照片级**、4K 未渲；M9 rotate 第三轮 fresh 真编码 tight 档（guarantees=false、窗 2,482,800bps≤cap、PSNR 47.16dB、held=true，**旧红 3,031,632bps 保留未抹**；合成 CPU 逐帧重渲如实披露非 tri 帧，硬件编码 NOT_VERIFIED）；M10 十八阶段 + batch 索引交叉 20 阶段（mismatched=3）；AICL 事件文本 × nav 序列合并真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 全段校验 × 确定性报告尾行（workers=1/4 哈希一致，formal_assets=0）；advance40 测试 1041 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十一刀 Forty-first cut (2026-12-26) | 🔄 M8 v39 淡翼形薄云雕刻+薰衣草压低+暗浪面带（preset v37 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 7.21%→7.64%（≤12%）**变差如实披露**、薰衣草 0.37%→0.03%（<0.5%）、云梯度 3.683、teal 0.0%/0.0%（<1%）、中央 dark<110 12.02%（≤15%）、淡翼 9.56%→8.21%、透镜占比 6.4%→6.1%、近岸蓝灰 0.83%→0.38%、云顶暗部略变差如实披露；淡翼仍可见/云板塔不可读/云中深蓝斑点伪影/镜面片残留，**非照片级**、4K 未渲；M9 rotate 第四轮 synthetic_static 真编码 default_2m 档（guarantees=true、窗 2,294,528bps≤cap、PSNR 47.98dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生如实披露，硬件编码 NOT_VERIFIED）；M10 二十阶段 + 审计导出链 22 阶段（mismatched=3）；AICL nav 合并 × detail 展开校验真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 tail × console 合并报告（workers=1/4 哈希一致，formal_assets=0）；advance41 测试 1092 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十二刀 Forty-second cut (2026-12-26) | 🔄 M8 v40 云中深蓝斑点伪影修复（lit 负值钳制 tri+Metal 同步）+淡翼继续碎化+暗浪面镜面片治理（preset v38 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 7.64%→7.58%（≤12%）、薰衣草 0.03%→0.0%（<0.5%）、云梯度 3.662（≥2.4，较上刀 3.683 略变差如实披露）、teal 0.0%/0.0%（<1%）、中央 dark<110 12.02%（≤15%）、深蓝斑 152→0px、淡翼 8.21%→7.49%、透镜占比 6.1%→5.7%、云顶 dark<90 22.98%→24.97% **变差如实披露**；淡翼形仍清晰可见/云板暗板塔不可读/两石间镜面片残留，**非照片级**、4K 未渲；M9 rotate 第四轮 camera_motion 真编码 tight_2p5m 档（guarantees=false、窗 2,791,768bps≤cap、PSNR 41.92dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生 pan-crop 如实披露非新鲜逐帧重渲，硬件编码 NOT_VERIFIED）；M10 二十二阶段 + 批量索引导出 24 阶段（mismatched=3）；AICL detail 校验 × event-stream 文本合并真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 console 合并 × hash-chain 尾行校验（workers=1/4 哈希一致，formal_assets=0）；advance42 测试 1833 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十三刀 Forty-third cut (2026-12-26) | 🔄 M8 v41 淡翼密度场重构+云顶暗部回调+镜面片治理（preset v39 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 7.58%→7.51%（≤12%）、薰衣草 0.0%（<0.5%）、云梯度 3.788、teal 0.0%/0.0%（<1%）、中央 dark<110 12.03%（≤15%）、云顶 dark<90 24.97%→24.62%、淡翼 7.49%→7.62% **略变差如实披露**；淡翼形仍清晰可见/云板暗板塔不可读/两石间镜面片残留，**非照片级**、4K 未渲；M9 rotate 第四轮 beach_v17 真编码 default_2m 档（guarantees=true、窗 1,427,240bps≤cap、PSNR 45.41dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生 pan-crop 如实披露，硬件编码 NOT_VERIFIED）；M10 二十四阶段 + 审计链导出 26 阶段（mismatched=3）；AICL event 合并 × nav detail 校验真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 chain 尾行校验 × 确定性合并报告（workers=1/4 哈希一致，formal_assets=0）；advance43 测试 2786 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十四刀 Forty-fourth cut (2026-12-26) | 🔄 M8 v42 淡翼翼尖去挤出（wing freq_y）+云板+镜面片治理（preset v40 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 7.51%→7.36%（≤12%）、薰衣草 0.0%（<0.5%）、云梯度 3.816、teal 0.0%/0.0%（<1%）、中央 dark<110 12.03%（≤15%）、淡翼 7.62%→7.25%、云顶 dark<90 24.62%→23.39%；淡翼形仍清晰可见/云板暗板塔不可读/两石间镜面片残留，**非照片级**、4K 未渲；M9 rotate 第四轮 fresh 真编码 tight_2p5m 档（guarantees=false、窗 2,519,136bps≤cap、PSNR 46.98dB、held=true，**旧红 3,031,632bps 保留未抹**；合成 CPU 逐帧重渲如实披露，硬件编码 NOT_VERIFIED）；M10 二十六阶段 + 批量索引全链 28 阶段（mismatched=3）；AICL nav detail × event 文本合并真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 确定性合并 × console 尾行（workers=1/4 哈希一致，formal_assets=0）；advance44 测试 3855 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十五刀 Forty-fifth cut (2026-12-26) | 🔄 M8 v43 淡翼翼片柔化 + 云塔垂直结构（tower freq_y）+ 镜面片治理（preset v41 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 7.36%→6.94%（≤12%）、薰衣草 0.0%（<0.5%）、云梯度 3.820、teal 0.0%/0.0%（<1%）、中央 dark<110 12.05%（≤15%，较上刀 +0.02 如实披露）、淡翼 7.25%→6.02%、lens 5.5%→1.1%、云顶 dark<90 23.39%→20.09%；亮碎云边/云板塔不可读/镜面片残留，**非照片级**、4K 未渲；M9 rotate 第五轮 synthetic 真编码 default_2m 档（guarantees=true、窗 2,271,896bps≤cap、PSNR 47.97dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生如实披露，硬件编码 NOT_VERIFIED）；M10 二十八阶段 + 审计全链导出 30 阶段（mismatched=3）；AICL event 文本 × detail 展开校验真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 console 尾行 × 哈希链全段（workers=1/4 哈希一致，formal_assets=0）；advance45 测试 4736 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十六刀 Forty-sixth cut (2026-12-26) | 🔄 M8 v44 右云板 slab/塔结构+顶部受光（tower freq_y 抬升经试渲白洞否决、保持 0.0012）+亮碎云边+镜面片治理（preset v42 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 6.94%→6.90%（≤12%）、薰衣草 0.0%（<0.5%）、云梯度 3.820→3.790（≥2.4，略变差如实披露）、teal 0.0%/0.0%（<1%）、中央 dark<110 12.05%（≤15%，持平）、云顶 dark<90 20.09%→19.29%、lens 1.1%→0.9%、淡翼 6.02%→6.03% 与白洞 9→15px **略变差如实披露**；暗板塔不可读/亮 fringe/镜面片残留，**非照片级**、4K 未渲；M9 rotate 第五轮 camera 真编码 tight_2p5m 档（guarantees=false、窗 2,791,768bps≤cap、PSNR 41.92dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生 pan-crop 如实披露，硬件编码 NOT_VERIFIED）；M10 三十阶段 + 批量索引链导出 32 阶段（mismatched=3）；AICL detail 校验 × nav event 合并真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 哈希链全段 × 确定性尾行（workers=1/4 哈希一致，formal_assets=0）；advance46 测试 5761 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十七刀 Forty-seventh cut (2026-12-26) | 🔄 M8 v45 右云板 slab 结构（云底起伏/塔 flank 雕刻）+左下亮 fringe+镜面片治理（preset v43 tri+Metal 同步，0 新字段 12 改值，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 6.90%→6.88%（≤12%）、薰衣草 0.0%（<0.5%）、云梯度 3.790→3.765（≥2.4，略变差如实披露）、teal 0.0%/0.0%（<1%）、中央 dark<110 12.05%（≤15%，持平）、云顶 dark<90 19.29%→19.20%、lens 0.91%→0.77%、白洞 15→12px、近岸 bright≥210 7.71%→7.73% **略变差如实披露**；暗 slab 塔不可读/亮 fringe/镜面片残留，**非照片级**、4K 未渲；M9 rotate 第五轮 beach 真编码 default_2m 档（guarantees=true、窗 1,427,240bps≤cap、PSNR 45.41dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生 pan-crop 如实披露，硬件编码 NOT_VERIFIED）；M10 三十二阶段 + 审计链全导出 34 阶段（mismatched=3）；AICL nav event × detail 文本真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 确定性尾行 × console 合并（workers=1/4 哈希一致，formal_assets=0）；advance47 测试 6836 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十八刀 Forty-eighth cut (2026-12-26) | 🔄 M8 v46 云底近直暗带 base heightfield+左下 fringe+镜面片治理（preset v44 tri+Metal 同步，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 6.88%→6.79%（≤12%）、薰衣草 0.0%（<0.5%）、云梯度 3.765→3.709（≥2.4，略变差如实披露）、teal 0.0%/0.0%（<1%）、中央 dark<110 12.05%（≤15%，持平）、云顶 dark<90 19.20%→18.48%、lens 0.77%→0.61%、白洞 12→10px；暗板塔不可读/云底近直暗带/bright fringe/镜面片残留，**非照片级**、4K 未渲；M9 rotate 第五轮 fresh 真编码 tight_2p5m 档（guarantees=false、窗 2,679,352bps≤cap、PSNR 47.26dB、held=true，**旧红 3,031,632bps 保留未抹**；合成 CPU 逐帧重渲如实披露、非 tri 帧，硬件编码 NOT_VERIFIED）；M10 三十四阶段 + 批量索引全链 36 阶段（mismatched=3）；AICL detail 文本 × event 合并真 .aicl（纯数据无 GUI，A3 在线 AI 通道**未授权未做**）；M11 console 合并 × 哈希链尾行（workers=1/4 哈希一致，formal_assets=0）；advance48 测试 7922 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| M8–M11 第四十九刀 Forty-ninth cut (2026-12-26) | 🔄 M8 v47 中右脱离云底暗带 base heightfield 空间调制+左下 fringe+镜面片治理（preset v45 tri+Metal 同步，6 新字段 8 改值，MSL/WGSL 仅生成文本未编译 NOT_VERIFIED）：奶油 6.79%→6.47%（≤12%）、薰衣草 0.0%（<0.5%）、云梯度 3.709→3.593（≥2.4，变差如实披露）、teal 0.0%/0.0%（<1%）、中央 dark<110 12.05%（≤15%，持平）、云顶 dark<90 18.48%→11.99%、cr-edge std 2.15→6.45 within3 90.79%→69.17%、lens 0.61%→0.34%、白洞 10→9px、近岸 bright≥210 7.72%→7.75% **略变差如实披露**；中央仍悬脱离暗带/暗板塔不可读/bright fringe/镜面片残留，**非照片级**、4K 未渲；M9 rotate 第六轮 synthetic 真编码 default_2m 档（guarantees=true、窗 2,370,264bps≤cap、PSNR 47.95dB、held=true，**旧红 3,031,632bps 保留未抹**；合成派生如实披露，硬件编码 NOT_VERIFIED）；M10 三十六阶段 + 审计全链 38 阶段（mismatched=3）；AICL event 合并 × nav detail 真 .aicl（A3 在线 AI 通道**未授权未做**）；M11 哈希链尾行 × 确定性合并（workers=1/4 哈希一致，formal_assets=0）；advance49 测试 7954 断言；口径不变 carrier 0/4、template 0/7、READY NONE、真实 GPU **NOT_VERIFIED**、formal_assets=0，软件层证据非实机 |
| 真实 GPU 验证 Real-GPU verification | ❌ **待验证** — 目前证据为 CPU 软件渲染与 llvmpipe/lavapipe 软件设备 |

只有通过测试的功能才标记 VERIFIED；软件渲染图是引擎渲染图，**不是实机游戏截图**。
Only test-backed features are VERIFIED. Software-rendered images are engine
renders, **not gameplay screenshots**.

## 语言 / Languages

- **C++20** 引擎核心；**C ABI** 稳定接口层（C99 探针验证）
- **AICL**（`.aicl`/`.aijs`）：A1 引擎内真嵌入+A2 热重载（hash 检出、
  坏脚本回滚旧版、实体状态保留策略）+控制台数据层——vendored 0.2.8 运行时
  （`third_party/aicl/`，MIT，随附 LICENSE；`WF_ENABLE_AICL` 默认 ON），
  宿主绑定 ECS、AI 指令默认离线具名拒绝、超时隔离+文件白名单沙箱。
  包清单数据层（`include/weftforge/framework/aicl_package.h`）：semver 版本、
  依赖约束（`^`/`~`/精确）、内容哈希锁定、确定性拓扑依赖解析（依赖先行、
  字典序决胜）、严格文本序列化往返，具名报错不静默修复；仅本地数据，
  无网络下载/注册表拉取、无脚本执行。包批量加载按拓扑序进行，
  单包失败隔离、整批可回滚（e2e 测试覆盖）。
  A3 在线 AI 通道**未授权未做**，包清单也不能放宽 A3。
  验证口径：单 TU 端到端测试实跑通过，**全量构建待内存门**，不冒充全量绿。
  规格见 `docs/design/AICL_SUPPORT_SPEC.md`。
- **GLSL 450 / MSL** 着色器同源生成；**Swift** 原生 macOS 应用层；
  **Python** 工具脚本；自研脚本 VM 字节码。
- **Rust**：规格已定（C ABI→绑定→安全封装），工具链未接入，未验证，不宣称已支持。

- **C++20** core; **C ABI** stable interface (C99 probe verified).
- **AICL** (`.aicl`/`.aijs`): A1 true in-engine embedding + A2 hot reload
  (hash-detect, bad-script rollback, entity-state policies) + console data
  layer — vendored 0.2.8 runtime (`third_party/aicl/`, MIT with LICENSE
  included; `WF_ENABLE_AICL` default ON), ECS host bindings, AI directives
  denied offline by name, timeout isolation + file-whitelist sandbox.
  Package-manifest data layer (`include/weftforge/framework/aicl_package.h`):
  semver versions, dependency constraints (`^`/`~`/exact), content-hash
  locking, deterministic topological dependency resolution (dependencies
  first, lexicographic tie-break), strict text serialization round-trip,
  named errors with no silent repair; local data only — no network
  download/registry fetch, no script execution. Batch package loading runs
  in topological order with per-package failure isolation and whole-batch
  rollback (e2e-tested).
  The A3 online AI channel is **not authorized and not implemented**, and a
  package manifest cannot widen it.
  Verification scope: single-TU end-to-end tests pass; **full build pending
  the memory gate** — not claimed fully green. See
  `docs/design/AICL_SUPPORT_SPEC.md`.
- **GLSL 450 / MSL** same-source shaders; **Swift** native macOS app layer;
  **Python** tooling; in-house script VM bytecode.
- **Rust**: spec only (C ABI → bindings → safe wrapper), toolchain not yet
  integrated, unverified — not claimed as supported.

## 构建 / Build (Ubuntu)

要求 Requirements: CMake ≥ 3.24, Ninja, GCC 13+ (C++20), Python 3；Vulkan 头文件/加载器
与 X11 为可选系统依赖（见 `docs/DEPENDENCIES.md`）。

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
./build/weftforge_smoke --ticks 5 --config config/weftforge.default.cfg
```

macOS 原生 Metal 海滩循环演示在 `native/macos-beach-loop/`（双击 `build.command`）。
The native macOS Metal beach-loop demo lives in `native/macos-beach-loop/`
(double-click `build.command`).

## 结构 / Layout

```text
include/   公共头文件 public headers
src/       引擎实现 engine implementation
apps/      原生入口（编辑器/游戏/查看器/smoke）native entry points
tests/     自动化测试 automated tests (Catch2/CTest)
tools/     生成器与审计工具 generators & audit tools
shaders/   着色器 shaders
assets/    程序化占位资产与测试模型 procedural assets & test model
native/    macOS Metal 演示 native macOS demo
docs/      架构/设计/依赖台账 architecture, design, dependency ledger
```

## 临时阉割版 / Temporary cut-down build

`editions/shuttleforge-cut-1224bC/` 内含【临时阉割版 Temporary cut-down
build】：功能大幅裁剪、未开发完成、不是引擎主体，随时停更被主体取代。
详见该目录 README。

`editions/shuttleforge-cut-1224bC/` contains a temporary cut-down build:
heavily cut-down, unfinished, not the main engine, and may stop updating
at any time and be superseded by the main engine. See its README.

## 未公开部分 / Not included

实验性未完成模块、内部测试证据与报告大媒体、正式美术/音频资产、模板交付载体、
以及独立的音乐实验室项目，均不在本仓库内。
Experimental unfinished modules, internal test evidence/report media, formal
art/audio assets, template delivery carriers, and the separate audio-lab (separate, not included)
project are not part of this repository.

## 许可证 / License

**MITNC-1.1**（MIT + NO CLAUDE，见 `LICENSE`）：source-available，**不是 OSI 开源协议**；
不对 Anthropic/Claude 等 Excluded Parties 授予任何权利（见 LICENSE 第 2 节）。
第三方组件保持各自协议，见 `NOTICE` 与 `docs/DEPENDENCIES.md`。

Licensed under **MITNC-1.1** (MIT + NO CLAUDE, see `LICENSE`): source-available,
**not an OSI open-source license**; no rights are granted to Anthropic/Claude or
other Excluded Parties (LICENSE Section 2). Third-party components keep their
own licenses — see `NOTICE` and `docs/DEPENDENCIES.md`.
