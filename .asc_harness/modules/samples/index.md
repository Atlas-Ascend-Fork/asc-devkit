# C API 样例库（Agent 入口）

范围：1 个样例 / 1 个 profile / 1 个算子族 / Ascend950 (`dav-3510`) / CANN >= 9.3.0。
当前已收录算子族：`vector_indexing`（逐元素、门控、RMSNorm、动态量化与离散 Gather/Scatter）；暂不含 Conv2D/Conv3D/Pooling 类样例。样例仅作参考实现，不是算子契约。

## 三步使用

1. 读本页 family 表确认算子族（超出覆盖范围时直接早停记 `no_match`）；
2. 读 `index/families/<family>.json`（一次获全量筛选字段与 `card_sha256`），辅以 `patterns.md` / `graph.md` / `apis.md`，选 ≤ 5 个候选；
3. 读 ≤ 3 张 `SAMPLE_CARD.md`，再用 1 主 + ≤ 1 辅的 `outline.json` 定点读源码。

## Family

| family | 样例数 | 代表样例 | 说明 |
| --- | ---: | --- | --- |
| [vector_indexing](index/families/vector_indexing.json) | 1 | `engram_gate` | 逐元素、门控、RMSNorm、动态量化与离散 Gather/Scatter |

## 其他入口

- 总清单与索引指纹：[`index/agent.json`](index/agent.json)
- 按计算模式：[`index/patterns.md`](index/patterns.md) · 按 API/原语：[`index/apis.md`](index/apis.md) · 按相似/对比关系：[`index/graph.md`](index/graph.md)
- 渐进遍历规则：[`index/traversal.md`](index/traversal.md) · 字段速查：[`index/glossary.md`](index/glossary.md)
