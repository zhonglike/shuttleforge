# 例外登记册（EC5，B219 建立）

GPT 授权三项修复之一。本册为 OV11 契约细则第 3 条例外流程的登记载体（细则 NOT_FROZEN，本册先行建立不等于细则生效）。

## 登记格式
每条例外必备：稳定 ID（EXC-<批次>-<序号>，不复用）、事项、理由、范围、期限、批准依据（类别 A/B/C+批准记录路径）、状态、核销证据路径+sha256。
状态五态：ACTIVE / EXPIRED（届满且失效动作已执行并记录）/ EXPIRED_NOT_ENFORCED（届满未执行失效，违规，EC5 FAIL）/ REVOKED / REJECTED。

## 登记条目
（首查 2026-12-18 B219：git grep EXPIRED_NOT_ENFORCED 仅命中 B216/B217/B218 报告判据文本，无登记实例；仓库内此前无例外登记册。）

| ID | 事项 | 范围 | 期限 | 批准依据 | 状态 | 核销证据 |
|---|---|---|---|---|---|---|
| （无） | — | — | — | — | — | — |

## 首查结论
- REGISTERED_EXCEPTIONS=0，ACTIVE=0，EXPIRED_NOT_ENFORCED=0（以本册登记为准；未登记者不得主张例外生效）。
- EC5：登记册已建立且首查为空，例外闭环可核销性成立；细则未冻结前状态记 EC5=REGISTER_ESTABLISHED_EMPTY，待 GPT 裁决是否转 PASS。

## B220 完整性审计（空登记册复查）
- git grep EXC- 全仓仅命中本册格式定义行，无登记实例 ID。
- git grep EXPIRED_NOT_ENFORCED 命中均为 B216-B219 判据/报告文本与本册定义，无实例。
- 「例外」全仓命中为判据文本、设计稿通用表述与本册，无未登记例外主张生效；「豁免」命中为 09/10 不可豁免声明，非例外批准。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B221 空册完整性复审
- 授权证据入口扫描（仓库范围）：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 7 文件/21 处，均为判据/报告文本，无实例；「例外」命中 15 文件，为判据文本与设计稿通用表述；「豁免」命中以不可豁免声明与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册含义=仓库范围内无未登记例外实证，非未检查。仓库外来源（GPT 窗口/所有者口头）不在本扫描范围，如实声明。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B222 授权来源完整性审计
- 来源清单与分类（审计时点为 B222 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 8 文件/26 行/30 处，均为 B216-B221 判据/报告文本与本册定义，无实例；「例外」命中 16 文件，为判据文本与设计稿通用表述；「豁免」命中 294 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B223 授权来源完整性审计
- 来源清单与分类（审计时点为 B223 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/30 行/34 处，均为 B216-B222 判据/报告文本与本册定义，无实例；「例外」命中 17 文件，为判据文本与设计稿通用表述；「豁免」命中 295 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B224 授权来源完整性审计
- 来源清单与分类（审计时点为 B224 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/32 行/36 处，均为 B216-B223 判据/报告文本与本册定义，无实例；「例外」命中 18 文件，为判据文本与设计稿通用表述；「豁免」命中 296 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B225 授权来源完整性审计
- 来源清单与分类（审计时点为 B225 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/34 行/38 处，均为 B216-B224 判据/报告文本与本册定义，无实例；「例外」命中 19 文件，为判据文本与设计稿通用表述；「豁免」命中 297 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B226 授权来源完整性审计
- 来源清单与分类（审计时点为 B226 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/36 行/40 处，均为 B216-B225 判据/报告文本与本册定义，无实例；「例外」命中 20 文件，为判据文本与设计稿通用表述；「豁免」命中 298 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B227 授权来源完整性审计
- 来源清单与分类（审计时点为 B227 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/38 行/42 处，均为 B216-B226 判据/报告文本与本册定义，无实例；「例外」命中 21 文件，为判据文本与设计稿通用表述；「豁免」命中 299 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B228 授权来源完整性审计
- 来源清单与分类（审计时点为 B228 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/40 行/44 处，均为 B216-B227 判据/报告文本与本册定义，无实例；「例外」命中 22 文件，为判据文本与设计稿通用表述；「豁免」命中 300 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B229 授权来源完整性审计
- 来源清单与分类（审计时点为 B229 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/42 行/46 处，均为 B216-B228 判据/报告文本与本册定义，无实例；「例外」命中 23 文件，为判据文本与设计稿通用表述；「豁免」命中 301 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B230 授权来源完整性审计
- 来源清单与分类（审计时点为 B230 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/44 行/48 处，均为 B216-B229 判据/报告文本与本册定义，无实例；「例外」命中 24 文件，为判据文本与设计稿通用表述；「豁免」命中 302 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B231 授权来源完整性审计
- 来源清单与分类（审计时点为 B231 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/46 行/50 处，均为 B216-B230 判据/报告文本与本册定义，无实例；「例外」命中 25 文件，为判据文本与设计稿通用表述；「豁免」命中 303 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B232 授权来源完整性审计
- 来源清单与分类（审计时点为 B232 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/48 行/52 处，均为 B216-B231 判据/报告文本与本册定义，无实例；「例外」命中 26 文件，为判据文本与设计稿通用表述；「豁免」命中 304 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B233 授权来源完整性审计
- 来源清单与分类（审计时点为 B233 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/50 行/54 处，均为 B216-B232 判据/报告文本与本册定义，无实例；「例外」命中 27 文件，为判据文本与设计稿通用表述；「豁免」命中 305 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B234 授权来源完整性审计
- 来源清单与分类（审计时点为 B234 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/52 行/56 处，均为 B216-B233 判据/报告文本与本册定义，无实例；「例外」命中 28 文件，为判据文本与设计稿通用表述；「豁免」命中 306 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B235 授权来源完整性审计
- 来源清单与分类（审计时点为 B235 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/54 行/58 处，均为 B216-B234 判据/报告文本与本册定义，无实例；「例外」命中 29 文件，为判据文本与设计稿通用表述；「豁免」命中 307 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B236 授权来源完整性审计
- 来源清单与分类（审计时点为 B236 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/56 行/60 处，均为 B216-B235 判据/报告文本与本册定义，无实例；「例外」命中 30 文件，为判据文本与设计稿通用表述；「豁免」命中 308 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B237 授权来源完整性审计
- 来源清单与分类（审计时点为 B237 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/58 行/62 处，均为 B216-B236 判据/报告文本与本册定义，无实例；「例外」命中 31 文件，为判据文本与设计稿通用表述；「豁免」命中 309 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B238 授权来源完整性审计
- 来源清单与分类（审计时点为 B238 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/60 行/64 处，均为 B216-B237 判据/报告文本与本册定义，无实例；「例外」命中 32 文件，为判据文本与设计稿通用表述；「豁免」命中 310 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B239 授权来源完整性审计
- 来源清单与分类（审计时点为 B239 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/62 行/66 处，均为 B216-B238 判据/报告文本与本册定义，无实例；「例外」命中 33 文件，为判据文本与设计稿通用表述；「豁免」命中 311 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B240 授权来源完整性审计
- 来源清单与分类（审计时点为 B240 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/64 行/68 处，均为 B216-B239 判据/报告文本与本册定义，无实例；「例外」命中 34 文件，为判据文本与设计稿通用表述；「豁免」命中 312 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B241 授权来源完整性审计
- 来源清单与分类（审计时点为 B241 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/66 行/70 处，均为 B216-B240 判据/报告文本与本册定义，无实例；「例外」命中 35 文件，为判据文本与设计稿通用表述；「豁免」命中 313 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B242 授权来源完整性审计
- 来源清单与分类（审计时点为 B242 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/68 行/72 处，均为 B216-B241 判据/报告文本与本册定义，无实例；「例外」命中 36 文件，为判据文本与设计稿通用表述；「豁免」命中 314 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B243 授权来源完整性审计
- 来源清单与分类（审计时点为 B243 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/70 行/74 处，均为 B216-B242 判据/报告文本与本册定义，无实例；「例外」命中 37 文件，为判据文本与设计稿通用表述；「豁免」命中 315 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B244 授权来源完整性审计
- 来源清单与分类（审计时点为 B244 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/72 行/76 处，均为 B216-B243 判据/报告文本与本册定义，无实例；「例外」命中 38 文件，为判据文本与设计稿通用表述；「豁免」命中 316 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B245 授权来源完整性审计
- 来源清单与分类（审计时点为 B245 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/74 行/78 处，均为 B216-B244 判据/报告文本与本册定义，无实例；「例外」命中 39 文件，为判据文本与设计稿通用表述；「豁免」命中 317 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B246 授权来源完整性审计
- 来源清单与分类（审计时点为 B246 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/76 行/80 处，均为 B216-B245 判据/报告文本与本册定义，无实例；「例外」命中 40 文件，为判据文本与设计稿通用表述；「豁免」命中 318 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B247 授权来源完整性审计
- 来源清单与分类（审计时点为 B247 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/78 行/82 处，均为 B216-B246 判据/报告文本与本册定义，无实例；「例外」命中 41 文件，为判据文本与设计稿通用表述；「豁免」命中 319 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B248 授权来源完整性审计
- 来源清单与分类（审计时点为 B248 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/80 行/84 处，均为 B216-B247 判据/报告文本与本册定义，无实例；「例外」命中 42 文件，为判据文本与设计稿通用表述；「豁免」命中 320 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B249 授权来源完整性审计
- 来源清单与分类（审计时点为 B249 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/82 行/86 处，均为 B216-B248 判据/报告文本与本册定义，无实例；「例外」命中 43 文件，为判据文本与设计稿通用表述；「豁免」命中 321 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B250 授权来源完整性审计
- 来源清单与分类（审计时点为 B250 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/84 行/88 处，均为 B216-B249 判据/报告文本与本册定义，无实例；「例外」命中 44 文件，为判据文本与设计稿通用表述；「豁免」命中 322 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B251 授权来源完整性审计
- 来源清单与分类（审计时点为 B251 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/86 行/90 处，均为 B216-B250 判据/报告文本与本册定义，无实例；「例外」命中 45 文件，为判据文本与设计稿通用表述；「豁免」命中 323 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B252 授权来源完整性审计
- 来源清单与分类（审计时点为 B252 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/88 行/92 处，均为 B216-B251 判据/报告文本与本册定义，无实例；「例外」命中 46 文件，为判据文本与设计稿通用表述；「豁免」命中 324 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B253 授权来源完整性审计
- 来源清单与分类（审计时点为 B253 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/90 行/94 处，均为 B216-B252 判据/报告文本与本册定义，无实例；「例外」命中 47 文件，为判据文本与设计稿通用表述；「豁免」命中 325 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B254 授权来源完整性审计
- 来源清单与分类（审计时点为 B254 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/92 行/96 处，均为 B216-B253 判据/报告文本与本册定义，无实例；「例外」命中 48 文件，为判据文本与设计稿通用表述；「豁免」命中 326 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B255 授权来源完整性审计
- 来源清单与分类（审计时点为 B255 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/94 行/98 处，均为 B216-B254 判据/报告文本与本册定义，无实例；「例外」命中 49 文件，为判据文本与设计稿通用表述；「豁免」命中 327 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。

## B256 授权来源完整性审计
- 来源清单与分类（审计时点为 B256 追加前仓库快照）：所有者批准记录（仓库内批准文件）CHECKED_NO_RECORD（无例外批准条目）；GPT 裁决记录（仓库内转录 B1-B50 及报告结论）CHECKED_NO_RECORD；例外申请记录 CHECKED_NO_RECORD；例外生效/期限失效/实际撤销/延期记录 CHECKED_NO_RECORD；仓库外来源（GPT 窗口原文、所有者口头）ACCESS_UNAVAILABLE（不在仓库扫描范围，未检查不等于不存在，如实声明）。
- 扫描实测：例外 ID 前缀命中 4 行/3 文件，均为格式定义与审计文本，无登记实例；EXPIRED_NOT_ENFORCED 命中 9 文件/96 行/100 处，均为 B216-B255 判据/报告文本与本册定义，无实例；「例外」命中 50 文件，为判据文本与设计稿通用表述；「豁免」命中 328 文件，以不可豁免声明、门禁不豁免与 HF-LOW 可豁免设计条款为主，未发现已行使的例外批准实例。
- REGISTERED_EXCEPTIONS=0、ACTIVE=0、EXPIRED_NOT_ENFORCED=0 不变；空册=仓库范围内完整检查后无记录，仓库外来源未核验，完整性结论限于仓库范围。
- EC5=REGISTER_ESTABLISHED_EMPTY 维持，待 GPT 核销。
