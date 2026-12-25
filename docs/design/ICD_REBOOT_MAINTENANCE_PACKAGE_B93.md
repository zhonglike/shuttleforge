# ICD 真实重启维护包（B93 冻结）

状态：准备完成 / 等待所有者授权 / 等待维护
窗口 / 真实重启尚未执行。维护包完成不等于
跨重启验证通过。

- 目标环境：Muse Ubuntu VM（宿主托管 agent
  环境），boot_id f271b081-e293-4931-aad5-
  444d6a31d401，boot_time 2026-12-16 03:16:07。
- 系统 ICD /usr/share/vulkan/icd.d/lvp_icd.json
  md5 d7239843299ba8bb644dd3fccbb18eef（overlay
  upper 在 /run tmpfs，重启整层丢失，B85 根因）。
- 用户清单 ~/.local/share/vulkan/icd.d/
  lvp_icd.json md5 66aa58808cb4247aa7064d1277efe033
  （btrfs 家目录），api 1.4.318，library_path
  指向 .toolchain-prefix libvulkan_lvp.so
  （11,929,384B）。
- Restore 钩子 ~/.local/bin/wf-icd-restore-hook.sh
  md5 05bbf571fcbef931483638936405ac4d，flock
  串行，三路入口（systemd user/XDG/profile）
  同一实现（B88 并发 x6 等待 2–61ms）。
- Loader 实例版本 1.3.275；llvmpipe 软件实现，
  真实 GPU NOT VERIFIED。
- WEFTFORGE 启动：agent 登录 shell，profile
  钩子先行（B89 登录前消费者实测 0）。

## 执行顺序（获授权+窗口后）

1. 提交保护：工作区改动全部提交，记录 boot_id。
2. 宿主重启；首登录核对 boot-hook.log 出现新
   boot_id 的 profile 记录（action/exit/flock）。
3. check-first（不先 restore）：系统 icd.d
   预期缺失（B74 exit 1 形态），用户清单预期
   在位；Loader 发现、vkCreateInstance、设备
   枚举、[b17] smoke、state_check。
4. 回滚：用户路径异常时以 btrfs 源手动 restore，
   保留失败日志不覆盖。

## 风险

重启终止全部会话；overlay upper 整层丢失
（apt 包等需按 docs/STATE.md 恢复）；预计
维护时间以宿主重启+首登录核对为准，未实测
不承诺。无授权不执行、不模拟 boot_id。
