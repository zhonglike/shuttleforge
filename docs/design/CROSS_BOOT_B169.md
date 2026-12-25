# CROSS_BOOT B169 — Boot 边界证据审计
GPT 裁决 B168 PASS WITH CONDITIONS（非标准变体命名/独立复算/generation 纠正接受、跨会话 NOT_VERIFIED、新 boot f6a0e2de 登记不关闭），批准 B169。基线 fc314d3。零删除。外部线冻结 PENDING_EXTERNAL=3、AVAILABLE=0、新增 0。探针 01:38:10Z exit0 boot f6a0e2de-dcc1-4bf8-bd0d-844575b4cf8c，system/user VALID、Loader 2/1/1/-9、hook 本 boot 0。

## Boot 来源
boot_id 源 /proc/sys/kernel/random/boot_id 全值如上；btime 01:32:10Z（/proc/stat）；journal 仅当前 boot 首条 01:32:27Z，前 boot 90531dc4（B167 探针 01:29:09Z）journal 不可得；systemd-nspawn guest，PID1 systemd，host 重启与容器实例替换不可区分。`BOOT_ID_PROVENANCE=VERIFIED_GUEST_INSTANCE`，`HOST_RESTART=NOT_VERIFIED`，转换机制 CAUSE_UNKNOWN，R1–R7 冻结，`NO_NEW_EXTERNAL_EVIDENCE`。

## 对象连续性（boot 前记录 vs boot 后实测）
home/btrfs：闭包 10/10 sha 与 B167 基线逐字一致、GLB sha 一致（11/11）、user ICD md5 66aa5880… 一致（birth 2026-12-14、mtime boot 前）、git b0edb68 可达。未持久：system ICD 内容 md5 相同但 birth 01:34:09Z=boot+119s 为重供应新对象（writer 未知）；/tmp/wf-b167 harness 状态已清（tmpfs）。`BOOT_OBJECT_CONTINUITY=VERIFIED_SCOPED_HOME_BTRFS`，系统级持久性 NOT_VERIFIED，CROSS_BOOT OPEN+BLOCKED 保全。

## 跨会话/generation
事件链 A–I 见证据 cross_session_events.log：两进程恢复≠新会话≠新 boot 实例≠系统重启持久；引擎无持久化 API，generation_ 内存计数新进程/新 boot 重置**为** 0（非 reset count 0，纠正保留），`CROSS_SESSION_CONTINUITY=NOT_VERIFIED`、`GENERATION_CONTINUITY=NOT_VERIFIED`（会话内 1→7→10 VERIFIED 不变）。

## 历史与统计保全
duplicate_rows=0 仅登记文本层；DEP-09 直接 1/未确认 2；区间 13–16，总体率 `NOT_DEFINED`；外部冻结。正式字段 `THREE_SOURCE_NONSTANDARD_FNV1A_VARIANT_MATCH=7/7` 保全。整体 V7/O2/B1=10 NOT_GRANTED，模板整体 0/7，载体 0/4，资产 0/4，音频设备 NOT_VERIFIED，09/10/O4 保全。
