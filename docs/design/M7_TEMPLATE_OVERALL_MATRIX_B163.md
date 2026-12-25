# M7 模板整体验收前置矩阵 B163
GPT B162 任务书要求：七单元与模板整体验收要求映射，十项逐项标注 VERIFIED/NOT VERIFIED/OPEN/BLOCKED/NOT APPLICABLE（附理由）。单元级 DELIVERED 不自动推导整体通过。结论：`TEMPLATE_OVERALL_VERIFICATION_NOT_GRANTED`，模板整体 VERIFIED 0/7、DELIVERED 0/7 保全。

## 七单元身份与版本
| 单元 | unit | version | 状态 |
|---|---|---|---|
| modern | WF-M7-TEMPLATE-MODERN-001 | b156-1bb0a56 | 单元 DELIVERED（B157） |
| anime | WF-M7-TEMPLATE-ANIME-001 | b158-0470477 | 单元 DELIVERED（B158） |
| sci_fi | WF-M7-TEMPLATE-SCIFI-001 | b159-eebc9fc | 单元 DELIVERED（B159） |
| military | WF-M7-TEMPLATE-MILITARY-001 | b160-1db068c | 单元 DELIVERED（B160） |
| horror | WF-M7-TEMPLATE-HORROR-001 | b161-9745996 | 单元 DELIVERED（B161） |
| retro_pixel | WF-M7-TEMPLATE-RETRO_PIXEL-001 | b162-5ec856e | 单元 DELIVERED（B162） |
| cinematic_minimal | WF-M7-TEMPLATE-CINEMATIC_MINIMAL-001 | b163-59f7201 | 候选，申请单元级状态待 GPT |

每单元 17 文件、checksum 16/16（第 17 清单自引用）、运行依赖 11/11、闭包 10 资源哈希逐项登记、仓库外 diff=0/失败 PASS/篡改缺失 exit1（证据 docs/evidence/m7_batch156–163）。

## 十项前置审查
| # | 前置条件 | 标注 | 依据/理由 |
|---|---|---|---|
| 1 | 七单元身份和版本冻结 | VERIFIED（六）/OPEN（第七） | 六单元 version 冻结且逐批 17/17 复核；cinematic_minimal 待 GPT 签收后冻结 |
| 2 | 七单元交付清单完整 | VERIFIED（六）/OPEN（第七） | 每单元 17 文件逐项清单+SHA256；第七同法已建，待签收 |
| 3 | 依赖闭包完整无未解释冲突 | VERIFIED（单元范围） | 七单元共享同一 10 资源闭包，哈希逐项一致、遗漏 0、包外三项（g++/stdlib/资产缺失）已登记；冲突 0 |
| 4 | 单元间接口与组合关系明确 | OPEN | 单元间仅共享 template_infra/skin_render 接口，无组合契约/切换语义验收（皮肤切换原子性属 skin S2，未对七模板整体验） |
| 5 | 正逆序组合链接可复现 | NOT VERIFIED（模板范围） | 正逆序 COMBINED_LINK_OK 为四切片证据；七模板单元合并链接未做，不借用切片证据 |
| 6 | 实际组合运行证据 | NOT VERIFIED | 无七模板同进程组合运行（注册/切换/回退跨模板）；单单元失败 harness 含显式回退 modern 一项，不等于整体组合 |
| 7 | 原始模板整体测试 | OPEN | 56/56（7×8）为注册/覆盖原始范围，非整体交付测试；五闭环门 gate_ok=0 如实拒绝（playable/save 循环未闭） |
| 8 | 失败路径覆盖整体组合边界 | NOT VERIFIED | 失败 harness 为单单元边界；跨模板组合失败（重复注册跨单元/切换中失败/回退链）未覆盖 |
| 9 | 资产/音频/平台门禁阻塞 | BLOCKED | 逐类正式皮肤资产包 0/7、音频证据 0、09 真 GPU NOT VERIFIED、逐类 Win32 NOT VERIFIED，不可豁免 |
| 10 | 整体交付验收对象/范围/版本明确 | OPEN | 尚无模板整体交付对象定义（组合包/版本/范围未冻结），待 GPT 定义后建立 |

## 结论
十项中 VERIFIED 仅单元范围 3 项（第七待签收），OPEN 4、NOT VERIFIED 3、BLOCKED 1。`TEMPLATE_OVERALL_VERIFICATION_NOT_GRANTED`；模板整体 VERIFIED 0/7、DELIVERED 0/7。最小补证顺序：第七单元签收 → 整体交付对象定义（GPT）→ 七模板合并链接+组合运行+跨模板失败边界 → 五闭环 playable/save → 资产/音频/09/Win32（保留项）→ 整体申请。本地可完成项（合并链接/组合运行/跨模板失败）为下一批候选，不触碰保留项。
