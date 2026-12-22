# 运行同步审计用例

使用 Python 3.10 或以上版本在主机运行，无需 NPU。下面两个 `.asc` 样例只相差一条 `asc_sync_notify`，适合检查审计器能否找到孤立的 wait。

## 从已部署的算子工作区运行

在工作区根目录 `$ASC_WORKSPACE` 执行两条命令。

```bash
python3 .agent/skills/asc-harness-optimize-audit-capi-sync/scripts/capi_sync_audit.py scan .agent/skills/asc-harness-optimize-audit-capi-sync/tests/fixtures/missing_notify.asc --mode gate
python3 .agent/skills/asc-harness-optimize-audit-capi-sync/scripts/capi_sync_audit.py scan .agent/skills/asc-harness-optimize-audit-capi-sync/tests/fixtures/paired_notify.asc --mode gate
```

## 从 asc-devkit 源码仓运行

在 `asc-devkit` 仓库根目录执行同一组样例。

```bash
python3 .asc_harness/modules/skills/optimize/asc-harness-optimize-audit-capi-sync/scripts/capi_sync_audit.py scan .asc_harness/modules/skills/optimize/asc-harness-optimize-audit-capi-sync/tests/fixtures/missing_notify.asc --mode gate
python3 .asc_harness/modules/skills/optimize/asc-harness-optimize-audit-capi-sync/scripts/capi_sync_audit.py scan .asc_harness/modules/skills/optimize/asc-harness-optimize-audit-capi-sync/tests/fixtures/paired_notify.asc --mode gate
```

| 样例 | JSON 预期结果 |
|---|---|
| `missing_notify.asc` | `decision` 为 `block`。`findings[0].rule` 为 `CAPI-SYNC-003`，`line` 为 `13`，`event` 为 `["PIPE_MTE2", "PIPE_S", "EVENT_ID0"]` |
| `paired_notify.asc` | `decision` 为 `continue`，`findings` 为空数组，`coverage.observed_sync_sites` 为 `2` |

两条命令生成报告时都返回退出码 `0`。判断是否拦截候选请读 JSON 的 `decision`。省略 `--mode gate` 时使用默认 `shadow` 模式，孤立 wait 的 `would_decide` 为 `block`，实际 `decision` 为 `review`。

## 运行自动回归

从 `asc-devkit` 仓库根运行标注用例。测试读取 `cases.json`，失败时通过 `subTest(case=...)` 显示对应的用例 ID。

```bash
python3 -m unittest discover -s .asc_harness/modules/skills/optimize/asc-harness-optimize-audit-capi-sync/tests -p test_capi_sync_audit.py -k test_labeled_capi_corpus -v
```

运行完整专项回归时去掉 `-k` 过滤条件。该命令还检查同步缺陷变异、跨核同步绑定、输入错误和报告差异。成功时末尾显示 `OK`。

```bash
python3 -m unittest discover -s .asc_harness/modules/skills/optimize/asc-harness-optimize-audit-capi-sync/tests -p test_capi_sync_audit.py -v
```
