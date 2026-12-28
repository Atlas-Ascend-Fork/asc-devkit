# Agent 遍历规则（渐进式披露）

1. **L0 读地图**：读 `index.md`（≤ 60 行）确定算子族与库覆盖边界；从 `index/agent.json` 取 `fingerprint` 作为 `index_fingerprint`。若算子明显不在库覆盖领域内，在 L0/L1 提前停止并记录 `no_match`。
2. **L1 筛候选（上限 5 个）**：按算子族直接读 `index/families/<family>.json`（一次拿到 `dtypes`/`core_type`/`variants`/`card_sha256`），按需辅以 `index/patterns.md`、`index/graph.md` 或 `index/apis.md`（已知硬件原语时）。
3. **L2 读短卡（上限 3 个）**：读候选 `SAMPLE_CARD.md`（≤ 80 行），比较适用条件、数据流与已知限制。若均不满足核心语义，在 L2 提前停止并交付 `no_match` 与缺口。
4. **L3 定点源码（1 主 + 最多 1 辅）**：读 `outline.json`，按 `main_line`、`tiling_entries`、`vf_entries` 及 `entries[]`（含 `line`/`launch` 与可选 `template_args`）定点读源码章节，避免整文件盲读。
5. **L4 核对契约**：回到 `sample.json`（含 `build.profiles`）、`CMakeLists.txt`、`sample_runner.h`、`tests/validate.py`、`tests/golden.py` 与任务 spec 核对 ABI、layout、dtype、同步与 workspace。

严禁先全库 grep，也不要把样例当作算子契约；无匹配时如实记录 `no_match`、已查候选与缺口。
