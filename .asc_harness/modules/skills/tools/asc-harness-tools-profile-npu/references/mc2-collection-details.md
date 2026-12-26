# MC² 多 rank 采集与取样

## 性能采集方法

MC² 算子是多 rank 协同的通算融合算子，其性能采集与单卡算子有本质区别——通信开销需要跨卡交互才能真实体现，且多 rank 间的同步（BarrierAll / CrossCoreFlag）使整体性能受制于最慢的 rank。

> ⚠️ **禁止使用 host 侧计时（std::chrono / gettimeofday 等）替代 msprof 采集**。MC² 算子的所有性能数据（基线、隔离测试、方案对比）**必须**通过 msprof 采集，从 `op_summary_*.csv` 的 `Task Duration(us)` 字段提取。host 侧计时包含 launch 开销且精度不足，不得作为性能指标。

### 采集工具：msprof 多 rank 采集

msprof 包裹 fork 多 rank 程序时，会自动为每个活跃设备分别产出 profiling 数据。每个设备一个 `PROF_` 目录，各自含独立的 `op_summary_*.csv`。

```bash
# 采集命令（程序内部 fork 多 rank，msprof 自动采集所有设备）
msprof --output={prof_dir} \
       --ai-core=on \
       --aic-mode=task-based \
       --aic-metrics=PipeUtilization \
       --task-time=on \
       --ascendcl=on \
       {code_dir}/build/{exe} {m} {k} {n} {rankNum} perf {tileCnt}
```

### 多 rank 并行采集

每个 rank 绑定一张 NPU 卡，所有 rank **并行启动**（如 fork 子进程），各自运行完整的算子逻辑。msprof 自动为每个设备产出独立的 `PROF_` 目录。

### 稳态取值

perf 模式下循环执行至少 10 次算子调用，**前 5 次为 warm-up**（L2 cache 预热、DVFS 频率爬升），**取后 5 次 Task Duration 的均值**作为该 rank 的稳态性能。

**Task Duration 提取方法**：从每个设备的 `PROF_*/mindstudio_profiler_output/op_summary_*.csv` 中，读取 `Task Duration(us)` 列。该 CSV 中每行对应一次 kernel launch（10 轮 = 10 行），丢弃前 5 行（warm-up），取后 5 行均值。

### 跨 rank 取最大值

多 rank 协同算子存在**木桶效应**——所有 rank 通过 BarrierAll / CrossCoreFlag 同步，整体性能由**最慢的 rank** 决定。因此最终性能指标取所有 rank 稳态均值的**最大值**，而非平均值。

```
T_task = max(rank_0_steady_avg, rank_1_steady_avg, ..., rank_N_steady_avg)
```

> 此采集方法适用于 MC² 算子的所有性能测试场景：基线 profiling、隔离测试（COMM_ONLY / COMPUTE_ONLY）、方案对比测试。隔离测试时每个 rank 分别注释通信或计算 process，再按同样方式取各 rank 稳态均值的最大值。

---
