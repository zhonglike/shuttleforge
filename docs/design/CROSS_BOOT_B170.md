# CROSS_BOOT B170 — ICD 延迟供应与临时状态丢失因果审计
GPT 裁决 B169 PASS WITH CONDITIONS（guest 实例身份/11/11 对象一致接受、跨会话与 CROSS_BOOT 不关闭），批准 B170。基线 bf242a5。零删除。外部线冻结 PENDING_EXTERNAL=3、AVAILABLE=0、新增 0。探针 01:41:00Z exit0 boot f6a0e2de-dcc1-4bf8-bd0d-844575b4cf8c，system/user VALID、Loader 2/1/1/-9、hook 本 boot 0。

## Guest 启动时间线（十事件）
btime 01:32:10Z（/proc/stat）→ journal 首条 01:32:27Z、/tmp/.ICE-unix birth 01:32:27.927Z（fresh tmpfs）→ system ICD 供应 lib birth 01:34:08.733Z（boot+118.7s）、manifest birth 01:34:09.037Z（boot+119.0s）→ 首次记录发现/loader 枚举/实例创建/设备枚举 01:35:32Z（B168 探针，devices 2/1/1/-9）→ 应用首次使用为探针本身，引擎 Vulkan 应用 post-boot 未记录。文件存在≠发现≠枚举≠实例≠设备创建（未行使）≠应用使用，五阶段时间分开登记（证据 guest_timeline/icd_supply）。

## ICD 119s 分解
8 个 manifest（asahi/gfxstream/intel_hasvk/intel/lvp/nouveau/radeon/virtio）birth 窗口 <1ms、mtime 全保留 2026-10-26 包时间、dpkg 归属 mesa-vulkan-drivers：整包层一次供应，非 lvp 单文件。birth 为 overlay upper 创建时刻，此前文件在本实例不存在（lower /sysroot 无 icd.d，B85/B123）；journal 无 vulkan/icd/mesa 条目，供应窗附近仅 home-assistant/adduser/systemctl reload，writer 未识别（host 侧供应不在 guest journal）。供应前 loader 尝试无记录，不能推断未发生。`ICD_SUPPLY_PHASE=VERIFIED_FILE_PROVISIONING`，机制/writer NOT_VERIFIED。user ICD（birth 2026-12-14、btrfs）全程存在，为供应空窗唯一跨 boot 自足路径。

## 临时状态与因果
丢失对象：/tmp/wf-b167 harness 状态（tmpfs，写完成且 B167 procB 已读、sha e95494a3…，post-boot NOT_FOUND，B170 复核仍缺失）；进程内存 generation_ 重置**为** 0；system ICD 对象重供应。A–H 分类分开登记，`TEMP_STATE_LOSS_SCOPE=VERIFIED`（tmpfs+进程内存+overlay upper；home/btrfs 11/11 完好）。因果：丢失在实例替换时（≤01:32:27Z）先于 ICD 供应（01:34:09Z）约 101s，harness 状态无 Vulkan 依赖；user ICD 全程可用而 /tmp 仍丢、home 状态无 system ICD 仍存——持久性由存储层决定。七假设审计后 `ICD_TEMP_STATE_CAUSALITY=REFUTED_DIRECT`，共同原因=实例替换（hypothesis 3/4/5 支持）。

## 保全
`BOOT_OBJECT_IDENTITY_MATCH=11/11`（B170 live 重算与 B169 记录逐字一致）；跨会话 NOT_VERIFIED、CROSS_BOOT OPEN、系统级持久性 NOT_VERIFIED、SVGA 驱动层 OPEN。duplicate_rows=0 仅登记文本层；DEP-09 直接 1/未确认 2；区间 13–16，总体率 `NOT_DEFINED`；外部冻结。正式字段 `THREE_SOURCE_NONSTANDARD_FNV1A_VARIANT_MATCH=7/7` 保全。整体 V7/O2/B1=10 NOT_GRANTED，模板整体 0/7，载体 0/4，资产 0/4，音频设备 NOT_VERIFIED，09/10/O4 保全。
