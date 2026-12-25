# CROSS_BOOT B171 — ICD 因果假设封存与临时状态生命周期审计
GPT 裁决 B170 PASS WITH CONDITIONS（REFUTED_DIRECT 接受、跨会话/CROSS_BOOT 不关闭），批准 B171。基线 18e0a0e。零删除。外部线冻结 PENDING_EXTERNAL=3、AVAILABLE=0、新增 0。探针 01:47:04Z exit0 boot f6a0e2de-dcc1-4bf8-bd0d-844575b4cf8c，system/user VALID、Loader 2/1/1/-9、hook 本 boot 0。

## 基线冻结与封存
`B170_BASELINE_RECONCILIATION=PASS`，差异 0：8 manifest 身份/来源 live stat 复核（唯一 8/8、md5 逐项、dpkg mesa-vulkan-drivers）、birth 窗口 min 01:34:09.036623705Z→max 01:34:09.037339950Z span 0.716ms <1ms、mtime 全保留 2026-10-26 包时间、整包层一次供应。正式封存 `ICD_SUPPLY_DIRECT_CAUSALITY=REFUTED_DIRECT`，仅限 B170 审计的供应事件与目标临时丢失事件对：丢失 ≤01:32:27.927Z 先于供应 01:34:09.037Z，gap ≥101.110s（同 guest 时钟，误差 ~1s ≪ gap）；harness 无 Vulkan 依赖；user ICD 全程可用而 /tmp 仍丢、home 无 system ICD 仍存。共同原因=实例替换。同类时间扫描关闭，出现反向证据单独登记不覆盖。不扩展为所有 ICD/丢失根因排除。

## 五阶段（名称定义不变）
FILE_PRESENT 01:34:09.037Z（boot+119.037s）/ DISCOVERY 01:35:32Z 首记录（实际首次 NOT_VERIFIED）/ LOADER_ENUMERATION 01:35:32Z devices 2/1/1/-9 / DEVICE_AVAILABLE NOT_VERIFIED（vkCreateDevice 未行使）/ APPLICATION_USE 探针 01:35:32Z（引擎 Vulkan 应用 post-boot 未记录）。供应完成≠设备可用。writer NOT_IDENTIFIED。

## 临时状态剩余解释
对象清单逐项（harness 状态/generation 计数器/system ICD 对象/prev journal；缓存无、Vulkan 对象无跨 boot、home 持久完好）。分类：tmpfs 实例生命周期 CONFIRMED、进程内存 init CONFIRMED（skin_render.h:85 generation_=0，重置**为** 0）、overlay upper volatile CONFIRMED；实例替换共同原因 PARTIALLY_SUPPORTED；host 重启 vs 容器替换 INCONCLUSIVE；供应 writer NOT_VERIFIED；ICD 直接因果 REFUTED（封存）。未制造丢失。

## 11/11 与关闭证据
`BOOT_OBJECT_IDENTITY_MATCH=11/11` live 重算与 B169/B170 逐字一致（内容哈希+路径；system ICD 内容一致但对象重建）。不推导状态/可恢复/跨会话持久。跨会话 NOT_VERIFIED、CROSS_BOOT OPEN、系统级持久性 NOT_VERIFIED、SVGA 驱动层 OPEN。关闭所需：持久化契约对象、边界 ID、前后身份哈希状态、持久+恢复序列、真实加载（非重放重建）行为一致、可追溯日志。环境限制：guest nspawn 无 host 控制面、无真实重启授权，guest 启动/进程重建/文件存在不替代。duplicate_rows=0 仅文本层；DEP-09 直接 1/未确认 2；区间 13–16，总体率 `NOT_DEFINED`；正式字段 `THREE_SOURCE_NONSTANDARD_FNV1A_VARIANT_MATCH=7/7` 保全。整体 V7/O2/B1=10 NOT_GRANTED，模板整体 0/7，载体 0/4，资产 0/4，音频设备 NOT_VERIFIED，09/10/O4 保全。
