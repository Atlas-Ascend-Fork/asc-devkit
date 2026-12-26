# msprof op 采集与分析

> 完整指标配置的示例包含 8 份 CSV。实际文件取决于 SoC、工具版本和所选指标组。

---

## 前提

- 在 NPU 执行端使用 `msprof op --help` 或 `msopprof --help` 确认入口和支持的指标。独立程序也可通过 CANN 安装目录中的 `tools/msopprof/bin/msopprof` 调用。
- 推荐用法包含 `--warm-up` 以规避 DVFS

---

## Step 1：构建算子

**直调算子**：

```bash
cd ops/{operator_name} && mkdir -p build && cd build && cmake .. && make -j
```

**aclnn 算子**：

```bash
bash build.sh --pkg --soc=ascend950 --ops={operator_name} --vendor_name=custom -j16
./build_out/*.run --install-path=$CANN
bash build.sh --run_example {operator_name} eager cust --vendor_name=custom
```

---

## Step 2：采集

```bash
# 基本用法
msprof op ./demo

# 推荐用法（含预热 + 指定输出）
msprof op --warm-up=10 --output=./msprof_output ./demo

# 多次运行取均值
msprof op --warm-up=10 --launch-count=5 --output=./msprof_output ./demo
```

独立程序示例取自 asc-tools `7dfc222c` 的 `skills/tool-perf-analysis/references/input-contract.md`，使用前按该版本契约核对目标设备是否在示例的适用范围内。把 `./demo` 换成调用目标 kernel 的可执行文件。

```bash
msopprof --application=./demo --aic-metrics=PipeUtilization --output=./msopprof_output
```

随结果记录实际命令、工具和 CANN 版本、SoC、目标 kernel 与指标组。按 `OpBasicInfo.csv` 中的 Op Name 核对目标，再检查同一采集下是否有 `PipeUtilization.csv`。缺少请求的指标时，记录本机帮助是否列出该指标、采集日志以及实际文件。

### 关键参数

| 参数 | 说明 | 何时使用 |
|------|------|---------|
| `--warm-up=N` | 预热 N 次后再采集 | **始终建议**，避免 DVFS（动态调频）影响首次运行 |
| `--launch-count=N` | 运行 N 次取均值 | 需要统计稳定性时 |
| `--output=<dir>` | 指定输出目录 | 避免结果散落 |
| 无需 `--soc-version` | 上板自动检测硬件 | — |

下述归档示例针对生成 OPPROF 目录的配置。此时在指定目录或当前目录下生成 `OPPROF_{timestamp}_XXX/` 文件夹。

---

## Step 3：归档 + 统计摘要

```bash
# 找到最新 OPPROF 目录
OPPROF_DIR=$(ls -td <output_dir>/OPPROF_* | head -1)

# 归档 CSV + 生成摘要（自动创建 docs/perf/round_NNN/）
python3 {skill_path}/scripts/perf_summary.py $OPPROF_DIR ops/{operator_name}
```

脚本会：

1. 在 `ops/{operator_name}/docs/perf/round_NNN/` 创建归档目录（轮次自动递增）
2. 复制实际发现的 CSV 原始文件到归档目录
3. 生成 `summary.txt`（各指标 min/avg/max，**不做达标判定**）

---

采集摘要随原始指标交给调用方，供后续性能分析。

## Step 6：验证优化效果

每次优化后重新执行 Step 2–3，数据自动归档为 `round_NNN+1`。

```bash
# 对比两轮摘要
diff ops/{operator_name}/docs/perf/round_001/summary.txt ops/{operator_name}/docs/perf/round_002/summary.txt

# 或直接读两个 summary.txt 进行对比分析
```

**对比要点**：

1. Task Duration 是否下降
2. 瓶颈单元的 ratio 是否改善
3. 核间均衡是否改善（aiv_time min/max 差距）
4. 是否引入新的瓶颈

---

## 数据目录结构

### 临时输出（采集后、归档前）

```
OPPROF_{timestamp}_XXX/
├── dump/                       # 原始性能数据（无需关注）
├── OpBasicInfo.csv             # 算子基本信息（名称、核数、总耗时、频率）
├── PipeUtilization.csv         # 各流水线单元耗时和占比（最重要）
├── ArithmeticUtilization.csv   # Cube/Vector 指令 cycle 占比和计算量
├── Memory.csv                  # 内存读写带宽和数据搬运量
├── MemoryL0.csv                # L0A/L0B/L0C 读写带宽
├── MemoryUB.csv                # UB 读写带宽（Vector/Scalar）
├── L2Cache.csv                 # L2 Cache 命中率
├── ResourceConflictRatio.csv   # Bank conflict 和资源冲突占比
└── visualize_data.bin          # MindStudio Insight 可视化文件
```

### 持久归档

```
ops/{算子名}/docs/perf/
├── round_001/
│   ├── OpBasicInfo.csv
│   ├── PipeUtilization.csv
│   ├── Memory.csv
│   ├── ResourceConflictRatio.csv
│   ├── L2Cache.csv
│   ├── ArithmeticUtilization.csv
│   ├── MemoryUB.csv
│   ├── MemoryL0.csv
│   └── summary.txt            # 统计摘要（min/avg/max，不含判定）
├── round_002/
└── ...
```

字段含义详见 [`csv_fields_reference.md`](csv_fields_reference.md)。

---

## 上板 vs 仿真选择

| 维度 | 上板 (msprof op) | 仿真 (msprof op simulator) |
|------|-----------------|---------------------------|
| 需要 NPU | 是 | 否 |
| 时序精度 | 真实硬件时序 | 周期级模型估算 |
| 输出 | 8 个 CSV 文件 | CSV + trace.json |
| 指令级流水图 | 需加参数或单独仿真 | 默认输出 |
| **资源冲突数据** | **有**（ResourceConflictRatio.csv） | 无 |
| **L2 Cache** | **真实命中率** | 估算 |
| DVFS 影响 | 有（需 warm-up） | 无 |
| 适合阶段 | 性能验收、生产调优 | 早期开发、指令级调试 |

**建议**：开发阶段用仿真快速迭代，验收阶段用上板确认真实性能。

---

## 注意事项

1. **必须 warm-up**：首次运行受 DVFS 影响，耗时偏高。始终使用 `--warm-up=10`
2. **频率检查**：读取 `OpBasicInfo.csv` 的 `Current Freq` 和 `Rated Freq`，若 Current < Rated，说明芯片未满频运行
3. **MTE2/MTE3 带宽共享**：同时读写 GM 时总带宽共享，评估搬运段负载时宜按 MTE2、MTE3 合并字节量与平台带宽对照
4. **小数据量场景**：数据量很小时头开销占比会很高，这不一定是算子问题，而是数据量不足
5. **多核同地址访问**：多核同时读同一 512B 地址范围会被串行化，导致 MTE2 耗时异常

---

## 相关资源

| 文件 | 内容 |
|------|------|
| [`csv_fields_reference.md`](csv_fields_reference.md) | 8 个 CSV 文件的完整字段定义和阈值 |
| 交给调用方的采集证据 | 用例、原始指标、单位、工具版本、统计范围与归档路径 |
| `scripts/perf_summary.py` | 统计摘要生成 + CSV 归档（Step 3 调用） |
