# 合成夹具覆盖质量审计 B103

对象 tools/asset_fixture_test.py（SYNTHETIC TEST FIXTURE，cases=8 fails=0，exit 0）。语义断言非仅退出码：正向 errs=[] 且 ext 全 None；6 负向逐一断言预期具名错误在 errs 中；external_uri 断言 URI 被检出。无共享状态假阳性：每 mutation 深拷贝 BASE 独立 parse/check。干净环境（/tmp 仅 tools+样本）复现 fixture exit 0、glb_regression exit 0。

覆盖矩阵：
- 已覆盖：bufferView 越界、accessor→bufferView 引用、texture→image、属性→accessor、primitive→material、node→mesh、外部 URI 检出、正向引用链。
- 部分覆盖：材质/纹理关联（仅 index 边界，无语义/采样器）、生命周期（无分配/释放检查，纯内存结构）。
- 未覆盖：真实格式变体（动画/蒙皮/稀疏 accessor）、GPU 上传、资源释放残留、并发加载。
- 依赖正式样本：四载体逐类正式资产完整验收（0/4 BLOCKED）。

合成通过只计工程测试，不计正式样本，不折算 VERIFIED。
