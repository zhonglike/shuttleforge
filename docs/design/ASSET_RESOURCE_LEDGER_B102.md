# 四类正式资产资源交接台账 B102

状态口径：REQUESTED/PENDING/RECEIVED/VALIDATED/VERIFIED 严格区分，前四者不等于 VERIFIED。

| 载体 | 所需样本 | 请求状态 | 交付状态 | 来源/授权 | 缺失项 | 验收入口 | 解除条件 |
|---|---|---|---|---|---|---|---|
| racing | 逐类正式模型/纹理/材质/音频样本 | REQUESTED（B101 缺样本清单） | PENDING | 未提供 | 全部正式样本（包内仅代码资源 4） | tools/glb_regression_test.py + 逐类验收 | 资源方提供样本+来源/许可证 |
| full_3d | 同上 | REQUESTED | PENDING | 未提供 | 全部正式样本（包内仅代码资源 4） | 同上 | 同上 |
| platformer_2d | 同上 | REQUESTED | PENDING | 未提供 | 全部正式样本（包内仅代码资源 6） | 同上 | 同上 |
| arpg | 同上 | REQUESTED | PENDING | 未提供 | 全部正式样本（包内仅代码资源 8） | 同上 | 同上 |

本批实测：assets/ 仅 1 文件 DamagedHelmet.glb 3,773,916B（Khronos CC BY 4.0 样本，非逐类正式资产）；仓库音频文件 0。无新资源进展，不虚构交付日期。正式资产 0/4，类别验收 BLOCKED，10 资产 NOT VERIFIED。
合成夹具 tools/asset_fixture_test.py 明确标记 SYNTHETIC TEST FIXTURE，不计入正式样本。
