# M7 B50 ICD 系统级 present=0 根因与修复设计（P3）

## 登记（GPT B49 口径）
- USER_LEVEL_MANIFEST_PERSISTENCE =
  VERIFIED LOCALLY (2/2)。适用范围：本 VM、
  本 HOME（~/.local/share/vulkan/icd.d/lvp_icd.json，
  library_path 绝对指向 workspace 固定前缀
  .toolchain-prefix 内 libvulkan_lvp.so）、
  B49 两次真实重启存续样本。不外推到其他
  机器/用户/前缀路径；前缀移动即失效
  （B47 missing/corrupt/wrong-path 失败关闭）。
- 系统级持久性 OPEN。不再刷存续样本。

## 根因（结构性证据，B50 实测）
- `/` 为 overlay：lowerdir=/sysroot，
  upperdir=/run/hatch/overlay/upper，
  fsync=volatile。
- `/run` 为 tmpfs（1.6G）：overlay upper 位于
  tmpfs 之上，VM 重启/替换即整体丢失。
- `~`（<local-path>）为 /dev/mapper/rv 150G
  持久盘：HOME 与 workspace 跨重启存续。
- 因此系统级 /usr/share/vulkan/icd.d/lvp_icd.json
  的任何写入（apt 安装或 icd_restore.sh 拷贝）
  只进 overlay upper，重启后 present=0 是
  平台文件系统语义，不是文件被删、不是
  Mesa/loader 缺陷。dpkg 归属
  mesa-vulkan-drivers；当前 present=1 是
  本次开机后 restore 的结果（证据
  docs/evidence/m7_batch50/icd_system.txt）。
- 同理 ninja/glslang 等 apt 包跨重启丢失
  （STATE.md 恢复流程），同一根因。

## 修复设计（按可行性排序）
1. 用户级 manifest（已实施，VERIFIED LOCALLY
   2/2）：loader 标准搜索路径
   ~/.local/share/vulkan/icd.d，落在持久盘。
   这是本平台语义下唯一真正的持久层。
2. 会话自愈（已实施）：tools/icd_restore.sh
   幂等恢复系统副本 + md5 + 枚举验证；
   env_check.sh 检查前缀 ICD。重启后先跑
   restore 再跑图形测试，失败关闭不假绿。
3. 显式环境（备选，未采用为默认）：
   VK_ICD_FILENAMES 指向前缀 manifest，
   适合 CI/隔离跑；默认路径仍走 loader
   搜索，避免掩盖 manifest 失效。
4. 平台层持久 /usr（不可行）：需平台把
   overlay upper 放持久盘，超出本项目权限；
   不申请、不假设。
- 结论：系统级债务保持 OPEN 登记（平台语义
  限制），工程上以 (1)+(2) 闭环；关闭系统级
  债务需平台语义变更或 GPT 接受以用户级+
  自愈替代的口径，本批不自宣称关闭。
