# 计算流与性能用例契约（Schema）

本文件定义 `scripts/perf.py` 与 Roofline 引擎消费的三类 JSON 契约：`<op>_cases.json`、`<op>_flow.json` 以及可选的调用方外存带宽档案 `--hardware-json`。

## 1. `<op>_cases.json`（算子用例清单）

```json
{
  "operator": "add",
  "hardware_variant": "ascend950pr_9589",
  "attrs": {"dtype": "fp16"},
  "cases": [
    {
      "case_id": "add_16m_fp16",
      "inputs": [
        {"name": "x", "shape": [4096, 4096], "dtype": "fp16"},
        {"name": "y", "shape": [4096, 4096], "dtype": "fp16"}
      ],
      "outputs": [{"name": "z", "shape": [4096, 4096], "dtype": "fp16"}]
    }
  ]
}
```

- `hardware_variant`：须为 `hardware_bundle` 中存在的 DAV_3510 SKU 小写标识（如 `ascend950pr_9589`、`ascend950dt_9582`）。
- `mode`（可选）：`simd`（默认）、`simt` 或 `hybrid`，须与 `<op>_flow.json` 一致。
- 禁止在用例里写死与硬件真相冲突的容量值；`ctx.ub_bytes` 由 `facts_adapter.py` 从调用方传入的 `find-hardware-facts` 公开 JSON（`--specs-json` / `--identity-json`）实时解析，不直接读取 SQLite。

## 2. `<op>_flow.json`（算子多模板计算流）

- **SIMD 模式**：声明 `templates`（带 `when` 路由条件）、`variables`（安全算术表达式）、`copy_in` / `copy_out` 字节流、`vf.instructions`（`op`、`dtype` 或 `src_dtype`/`dst_dtype`、`elements`）以及 `tiling`（UB 预算与核划分）。
- **SIMT / Hybrid 模式**：使用有序 `stages` 列表，每阶段声明 `id`、`kind`（`copy_in` / `copy_out` / `simd_vf` / `simt_vf` / `sync`）、显式前置依赖 `after` 与读写区 `reads`/`writes`，并在顶层声明 `ub: {shared_bytes, dcache_bytes, reserved_bytes}`（总和 ≤ 256 KiB，DCache 32..128 KiB，reserved ≥ 8 KiB）。
- 所有 `op` + `dtype` 组合均会对照调用方传入的 `find-hardware-facts` 吞吐 JSON（`--throughput-json`）做合法性校验，未支持组合直接报错。

## 3. 调用方外存带宽输入（`--gm-bw-tbps` / `--hardware-json`）

因 GM/HBM/L2 实测带宽随工作集大小、读写比例与访存模式大幅变化，`hardware_bundle` 明确不收录外存实测带宽。运行 `perf.py` 时二选一显式提供：

1. **轻量命令行参数**：`--gm-bw-tbps 1.5 [--l2-bw-tbps 3.8] [--fixed-overhead-us 1.6]`（采用 `chip_peak` 带宽模型，适合快速方案对比）。
2. **完整调用方标定档案（`--hardware-json profile.json`）**：按需提供 `variants.<sku>.peak.gm_bandwidth_bytes_per_s`、`l2_bandwidth_bytes_per_s` 及可选的 `common.gm_bandwidth_l2_aware` / `common.gm_bandwidth_measured` / `common.overheads` 覆盖项，片上容量、核数与主频仍由 `hardware_bundle` 自动补齐。
