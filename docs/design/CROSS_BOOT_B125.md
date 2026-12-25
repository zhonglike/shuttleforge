# CROSS_BOOT B125：探针 fail-closed + 四样本/hook 分类

## 探针语义（P0）
旧探针只验存在：原始坏内容 bad.json / 死 library deadlib.json 复现 exit0
（evidence probe_repro_before_fix.log，输入 inputs/ 原样保留）。
修复后 tools/icd_cross_boot_probe.py：合法完整才 exit0；缺失/空/截断/
非法格式/字段缺失/字段类型错/路径错对象(dir,fifo)/权限不足/读取失败/
摘要不匹配/多 manifest 冲突(api_version 或 library basename 不一致)/
检查中变化/死 library/hook 缺失/枚举失败/none 负控异常 均 exit2 指名
分支，内部异常 exit1 带 traceback 不吞。矩阵
tools/icd_probe_matrix_b125.py 16 例全过（首跑权限例因 nobody 无法穿越
$HOME 失败保留 probe_matrix_attempt1.log，改探针副本至 tmp 后重跑全过），
false_success=0。登记 READ_ONLY_PROBE_FAIL_CLOSED_VERIFIED（限本矩阵范围）。

## 四样本供给差异（P1，2/4 仅样本观察，不作概率宣称）
| 样本 | boot | 系统 icd.d 在位 | birth 相对开机 | dpkg mesa | Loader 发现/枚举 | 初始化 |
|---|---|---|---|---|---|---|
| B74 | f271b081 | 否，整目录不存在 | — | 未装（upper 丢失） | system-only -9，user-only 1 | user 路径可建 instance |
| B106 | 3b9309a8 | 是 | +2m39s | ii 25.2.8 | default 2/system 1/user 1 | 双设备可初始化 |
| B122 | 8621d89f | 否，整目录不存在 | — | 未装 | system-only -9，user-only 1 | user 路径可建 instance |
| B124/125 | 5d270ddc | 是，8 manifest | +1m56s | ii 25.2.8 | default 2/system 1/user 1/none -9 | 双设备枚举成功 |
共同项：/ overlay upper=/run tmpfs fsync=volatile，镜像 lower 无 icd.d；
在位时 lvp md5 d7239843…、mode 644 root:root、mtime 2026-10-26（包内时间）；
用户 manifest btrfs birth 2026-12-14、md5 66aa5880… 四 boot 不变。
差异仅 provisioning 是否把 mesa 写入 upper，机制宿主侧 OPEN。
在位≠发现≠枚举≠初始化四层分开登记；缺失样本为「对象不存在」，
非路径/权限/挂载问题（mount 四样本一致）。

## hook 两 boot 0 触发分类（8621d89f、5d270ddc）
注册三件齐全（unit+enable 链接/autostart desktop/profile 行，md5 05bbf571…）。
systemd 路由：NOT_LOADED（user bus 不可用 No medium found，/run/user/0 不存在；
非 NOT_REGISTERED、非 DISABLED——enable 链接在位）。
autostart 路由：CONDITION_NOT_MET（无桌面会话 DISPLAY/XDG unset）。
profile 路由：CONDITION_NOT_MET（仅登录 shell 触发；历史 f271b081/3b9309a8
两 boot 共 27 次 start 均为 source=profile 且 exit 全 0，证明脚本本身可执行）。
两 boot 无 start 记录，非 EXECUTION_FAILED、非 SUCCEEDED。缺口在触发覆盖。

## 恢复设计静态审查（未执行系统级修改）
A 用户级 manifest 正式路径：现行推荐，跨重启自足，不依赖 hook。
B hook 硬化（常驻触发/登录前覆盖）：设计就绪，BLOCKED_PENDING_OWNER_AUTHORIZATION。
C 镜像预装 mesa / upper 迁移：宿主侧，BLOCKED_PENDING_OWNER_AUTHORIZATION。
未装服务、未改驱动/Loader 配置、未提权、未重启。CROSS_BOOT 仍 OPEN，
仅真实重启前后一致+hook 成功+Loader 发现三者齐备才可 VERIFIED。
