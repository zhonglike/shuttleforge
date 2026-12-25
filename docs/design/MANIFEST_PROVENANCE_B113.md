# MANIFEST_PROVENANCE_MATRIX B113（实测，provenance.log）
| 项 | Manifest-用户 | Manifest-系统 |
|---|---|---|
| 绝对路径 | ~/.local/share/vulkan/icd.d/lvp_icd.json | /usr/share/vulkan/icd.d/lvp_icd.json |
| size/inode/mode | 211B / 3741659 / 0660 root:nogroup | 135B / 3442 / 0644 root:root |
| birth/mtime | 2026-12-14 23:02 UTC / 2026-12-16 05:24 UTC | 2026-12-16 07:28:18 UTC（本 boot 开机后约2分39秒）/ 2026-10-26（包内时间） |
| library_path | 绝对路径 .toolchain-prefix/.../libvulkan_lvp.so | 库名 libvulkan_lvp.so（ldconfig→/lib/x86_64-linux-gnu/） |
| 所属/生成机制 | dpkg 无归属；tools/icd_persist_install.sh（B46）写入，home btrfs 持久；钩子 wf-icd-restore-hook.sh 维护恢复 | mesa-vulkan-drivers:amd64 25.2.8-0ubuntu0.24.04.5（dpkg -S 实测）；overlay upper tmpfs，重启可丢失（B74 先例） |
| 驱动库 | inode 3542569，11,929,384B，md5 ebf229a1…，Build ID 8494c48f… | 同 size/md5/Build ID，不同 inode/realpath |
| 维护责任 | WEFTFORGE 自维护（离线前缀钉版，升级手动） | Ubuntu 包管理（随 mesa 升级自动更新，镜像供给） |
| 独立存在价值 | 系统 ICD 跨重启丢失时的兜底（B46 立项原因，未关闭） | 正式系统来源，其他应用默认依赖 |
结论：两 manifest 由不同安装机制生成、维护责任独立，非兼容副本；删任一均有真实风险——删用户份失去跨重启兜底（CROSS_BOOT OPEN），删系统份破坏包管理与其他应用。永久单来源须所有者批准且 CROSS_BOOT 关闭后。

# 单来源候选与回滚（candidates.log/cross_app.log 实测）
- A system-only（进程 VK_ICD_FILENAMES=系统 manifest）：devices=1 exit 0；vulkaninfo GPU0 单份 exit 0。全局化=删/屏蔽用户 manifest，权限所有者，当前不批准。
- B user-only：devices=1 exit 0；vulkaninfo 单份 exit 0。全局化=屏蔽系统 manifest，破坏包管理，不批准。
- C 配置单发现路径：Loader 无全局单来源开关实测证据（loader_settings 无，B112）；NOT VERIFIED，不虚构。
- D 进程隔离（仅 WEFTFORGE 进程 env）：devices=1 exit 0，配置快照前后 md5 不变（66aa5880…/d7239843…），去 env 回滚默认 devices=2 exit 0。可逆、零全局影响，现行推荐。
跨应用：独立消费者 vulkaninfo 默认 GPU0+GPU1 双份、单来源各单份 exit 0；其他系统/用户应用未盘点，CROSS_APPLICATION_COMPATIBILITY_NOT_VERIFIED（vulkaninfo 一例不扩大为全系统）。

# RHI 设备身份去重评估（未实施）
deviceUUID+driverUUID 在本环境可区分重复注册（两项全同）；vendor/deviceID 不足（同型号真双卡会撞）；PCI BDF 虚拟/软件设备常缺失（llvmpipe 无）；deviceName 不可作身份键。误合并风险：真双同型号 GPU 若 UUID 实现缺陷相同会被误合并——须 UUID 全同+能力全同双条件且保留日志。去重只防引擎重复评分/索引歧义，不修 Loader 注册，不得掩盖根因。建议：防御层可选，待 GPT 裁实施与否，未合入正式代码。
