# Agent 遍历规则

1. L0 读 `index.md`，确认 family。
2. L1 读 family、patterns、graph，最多选 5 个候选。
3. L2 读最多 3 个 `SAMPLE_CARD.md`。
4. L3 读 1 个主参考和 1 个辅参考的 `outline.json` 与对应入口源码。
5. 回到 `tests/validate.py`、`CMakeLists.txt`、`sample_runner.h`、profile 与任务 spec 核对适用性。

不要先全库 grep，也不要把样例当作算子契约。没有匹配时记录 `no_match` 和缺口。
