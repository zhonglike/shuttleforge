# 版本契约 API 分层（B204）

## 三层
1. **core 通用层** `BinaryReader::read_header(expected_magic,min,max)`（src/core/serialization.cpp）：只执行调用者声明的范围；magic 不符/缺失、version<min（legacy 具名）、version>max（future/unknown 具名）一律 ParseError 显式拒绝；空范围 InvalidArgument。core 不拥有任何格式的支持版本集。
2. **格式层**（各格式自有常量）：皮肤状态 `kStateMagic=WFSK,kStateVersion=1`，restore 调用 read_header(WFSK,1,1)，支持集={1} 唯一。其他格式须自定 magic/范围，禁止借用皮肤范围。
3. **会话/存储层** SkinRenderSession：serialize/restore（字节）与 save/load（文件，原子 temp+fsync+rename）；字段校验、尾随字节拒绝、对比度下限、失败保留现状态均在本层，core 不感知。

## 顺序契约
restore 先 verify_crc 后 read_header：损坏/截断先 CRC 具名拒绝，未知版本在 CRC 有效时由版本门拒绝。CRC 防损坏不防未知版本，两门独立。

## 旧路径
手工 read_u32 magic/version 旧路径仍存在于 API 表面（read_u32 本身合法），但任何持久化格式禁止用它绕过 read_header；B203 静默接受缺陷仅在 read_header 路径闭合，调用者迁移责任在格式层。

## 13 案→7 案映射（B204 真跑 exit0）
13 案经新路径：ACCEPT=1（T02 v1）、REJECT=12（版本门 8：T01/T03 v3、T04 v0、T05 v4、T06/T12 v999、T07 错位 42、T10 max；CRC 门 4：T08 空、T09/T11 stale、T13 999 损坏）。
7 案矩阵（版本值维度）：v1 ACCEPT，v0/v2/v3/v4/v999/max REJECT，ACCEPT=1 REJECT=6。13 案折叠为 6 个版本值（1/0/3/4/999/max）+错位类+CRC 类；7 案新增 v2（13 案未含）。通用层验证：read_header 范围 3..3 时 v3 ACCEPT，证明范围归格式层声明、core 不硬编码。
