# 持久化 237 bytes 谁写谁读分层（B204）

## 谁写
进程 1：SkinRenderSession（fallback_default_skin("cross-process") 后 generation=1、fallbacks=1）→ save_state(path) → serialize_state() 经 BinaryWriter 写 header(WFSK,1)+字段+CRC32 → temp 文件 fsync 后 rename 到目标。实测 WRITE ok=1 bytes=237，文件 237B，sha256 4a2f45b5…b6b0cb（本批探针样本，字符串内容决定哈希，非格式常量）。

## 谁读
进程 2（独立进程）：新 SkinRenderSession → load_state(path) 读文件字节 → restore_state：verify_crc → read_header(WFSK,1,1) → 字段校验 → 全过才提交 binding/generation/released/fallbacks/reason。实测 READ ok=1 generation=1 fallbacks=1 reason=cross-process，exit0。失败路径保留读进程现状态（B203 补充登记）。

## 237 字节布局
固定 204B：header 8 + design 4 + 颜色 4×4×f64=128 + font 长度前缀 4 + 三 f64 24 + source 长度前缀 4 + 三 u64 24 + reason 长度前缀 4 + CRC 4。变长 33B：font "MiSans" 6 + source "builtin:modern" 14 + reason "cross-process" 13。204+33=237。237 是本样本长度，不是格式固定长度；字符串变化长度随之变化。

## 分层归属
core：字节编码/CRC/版本门。格式层：WFSK v1 字段顺序与校验。会话层：generation/fallbacks/reason 语义与提交/保留。存储层：原子写与文件读。跨会话连续性仅皮肤会话范围实测，不传播载体/模板整体。
