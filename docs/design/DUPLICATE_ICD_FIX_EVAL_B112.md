# 重复 ICD 注册修复方案评估 B112（评估，未实施）
事实：用户 manifest（~/.local/share/vulkan/icd.d/lvp_icd.json，211B，绝对路径指向 .toolchain-prefix 库）+ 系统 manifest（/usr/share/vulkan/icd.d/lvp_icd.json，135B，库名经 ldconfig 解析系统库）；两库同 Build ID 8494c48f…、同 md5 ebf229a1…、不同 inode/realpath；四组 1/1/2/0（B112 实测）。
- A 仅保留一个 manifest 入口：收益默认 devices=1；风险删用户 manifest 后系统 ICD 跨重启丢失时（B74 先例）无用户级兜底，CROSS_BOOT 未关闭前不可逆性高；需所有者批准。暂不实施。
- B 调整发现路径：VK_ICD_FILENAMES/VK_LOADER_DRIVERS_DISABLE 仅进程级可逆隔离（已实测有效），不改正式环境；适合受控启动，不适合全局默认。
- C RHI UUID 去重：引擎层按 deviceUUID+driverUUID 去重可消除重复评分/索引歧义，可逆、只影响本引擎；但不修 Loader 注册本身，GPT 明确不得以此掩盖根因；可作为防御层待裁。
- D 保持现状+受控隔离：零风险，devices=2 身份全同、选择确定（B110-B112），当前无正确性影响证据；待 CROSS_BOOT 第二样本后再议 A/C。
结论：推荐 D 现行 + C 待 GPT 裁；A 须所有者批准且 CROSS_BOOT 关闭后。
