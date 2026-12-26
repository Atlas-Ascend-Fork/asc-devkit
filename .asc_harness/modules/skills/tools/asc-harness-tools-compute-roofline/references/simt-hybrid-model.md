# SIMT 与 SIMD+SIMT 混合理论性能模型

本文件说明 `scripts/evaluate_simt_roofline.py` 与 `scripts/evaluate_hybrid_roofline.py` 的核心公式、调度语义与模型边界（仅面向 DAV_3510 / Ascend 950）。

## 1. SIMT 单指令理论下界

- **公开吞吐来源**：全部 SIMT 指令吞吐率（`elements/cycle/Vector Core`）从 `hardware_bundle` SQLite 的 `v_instruction_throughput (api_layer='simt_api')` 动态读取，不乘以 RegBase 双发射系数。
- **计数单位**：`elements` 严格按 API 类型化的有效 lane 元素数计数（`counting_unit = "api_value"`），不以 Warp 数替代。
- **单指令耗时**：
  $$\text{floor\_us} = \frac{\text{elements} \times \text{count}}{\text{elements\_per\_cycle} \times \text{active\_cores} \times f_{\text{vec}}} \times 10^6, \qquad \text{time\_us} = \frac{\text{floor\_us}}{\text{efficiency} \times \text{active\_fraction} \times \text{lane\_efficiency}}$$

## 2. SIMD+SIMT 混合 VF 队列与依赖调度

- **共享 Vector 队列**：同一 Vector Core 上 `simd_vf` 与 `simt_vf` 共享 Vector 执行流水，按阶段顺序依次排队，不假设两者并发双发。
- **跨流水重叠**：`copy_in`（MTE2）、`copy_out`（MTE3）与 Vector 阶段仅在 `overlap_model = "dependency"` 且无 `after` / `sync` / UB 读写冲突时允许重叠；`overlap_model = "serial"` 时全阶段严格串行累加。
- **显式 UB 分区校验**：`shared_bytes + dcache_bytes + reserved_bytes <= 262144`（256 KiB），其中 `32 KiB <= dcache_bytes <= 128 KiB` 且 `reserved_bytes >= 8 KiB`。

## 3. 模型状态与使用边界

- SIMT 与混合引擎输出的 `model_status` 明确标记为**未上板标定的条件估计**，不套用 SIMD 标定的 `max_pipe` 稳态假设、L2 copy 拟合曲线或固定启动下限。
- 未覆盖的辅助开销（如原子冲突排队、复杂控制流发散、同步等待抖动）必须在报告中单列；未知指令或软件高精度模拟不得手工伪造吞吐值。
