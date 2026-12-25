# 双 Manifest 共存与进程级隔离策略 B114

基线（baseline.log）：Loader 1.3.275；用户 manifest ~/.local/share/vulkan/icd.d/lvp_icd.json
211B md5 66aa5880…（B46 兜底、home 持久、dpkg 无归属）；系统 manifest
/usr/share/vulkan/icd.d/lvp_icd.json 135B md5 d7239843…（mesa-vulkan-drivers
25.2.8、overlay tmpfs）。默认 Found 9 manifest（lvp 相关 2），devices=2，
两项身份全同（deviceUUID/driverUUID、queueFamilies=1、extensions=161）。

## 进程级隔离（process_isolation.log，实测）
- VK_ICD_FILENAMES=<单 manifest> 仅作用于该进程及子进程：子进程实收 env、
  Loader debug 仅 Found 该 1 份 manifest、devices=1 exit 0；孙进程继承
  devices=1；无 env 兄弟进程 devices=2（全局未受影响）；去 env 回滚
  devices=2；两 manifest md5 前后不变。VK_DRIVER_FILES 同效（system/user
  各 devices=1）。机制 SUPPORTED 且可逆，不改任何正式配置。

## 共存安全（coexistence.log，tools/dual_device_init_probe.cpp）
默认 devices=2：dev[0]/dev[1] 各自 vkCreateDevice/Fence/QueueSubmit(empty)/
WaitForFences 全 =0；两逻辑设备同时存活 simultaneous_both_alive=1；
重复 5/5 DUAL_INIT PASS。隔离单来源同样 PASS。当前环境无功能故障样本；
不扩大为全平台安全保证，真实渲染/资源生命周期异常未观察到≠不存在。

## 跨应用（cross_app.log）
vulkaninfo 默认 GPU0+GPU1、隔离单份，均 exit 0；weftforge_smoke 默认/隔离
均 WEFTFORGE_SMOKE_OK exit 0（引擎进程双环境可跑，不冒充 RHI 全初始化）；
vkcube 双环境均因 DISPLAY 缺失 exit 1（与隔离无关，保留原文）。
其他消费者未盘点，CROSS_APPLICATION_COMPATIBILITY_NOT_VERIFIED。

## RHI 防御性去重评估（未实施）
身份键优先级：deviceUUID+driverUUID（双条件）> PCI BDF（软件设备缺失）>
vendor/deviceID（不足）> deviceName（不可作键）。UUID 缺失/冲突时不去重、
保留枚举并记录。误合并真双卡风险：同型号双卡 deviceUUID 应不同，双条件
+能力一致才合并。去重仅防御层，不替代 Loader 来源管理，未合入待 GPT 裁。

## 方案分类
A 系统默认双来源保留：现行默认，共存实测无故障，可保留。
B WEFTFORGE 进程级单来源隔离：实测可逆、零全局影响，推荐需要单设备
  枚举确定性时启用（启动 env 设置即可，回滚=去 env）。
C RHI UUID 去重：防御候选，未实施待裁。
D 暂不修复持续观察：与 A 等价现状。
永久删除/屏蔽任一 manifest：不批准（所有权独立，B113）。
