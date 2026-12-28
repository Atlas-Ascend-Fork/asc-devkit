# vector_indexing family（1 个样例）

> 逐元素、门控、RMSNorm、动态量化与离散 Gather/Scatter。完整字段（`aliases`/`tags`/`variants`/`card_sha256`）见 [`vector_indexing.json`](vector_indexing.json)。

| sample | core_type | dtypes | description | patterns |
| --- | --- | --- | --- | --- |
| [`engram_gate`](../../engram_gate/SAMPLE_CARD.md) | `aiv` | bfloat16, float32 | 归一化点积生成门控，将 value 融合到输入，并支持 mask 透传。 | gating, masking, elementwise |
