# Tensor API RMSNorm 高性能优化样例

## 概述

本样例以 RMSNorm 为例，介绍如何使用 Ascend C Tensor API 优化行归约和归一化计算。通过 7 个 Case 对比权重复用、多核并行、寄存器累加和搬运流水对算子耗时的影响。

**优化路径**

- Case 0: [单核逐行计算（基准）](rms_norm_naive.asc)
- Case 1: [预加载并跨行复用 gamma](rms_norm_preload_gamma.asc)
- Case 2: [按行切分，启用 64 个向量核](rms_norm_multi_core.asc)
- Case 3: [在寄存器中累加平方值](rms_norm_vf_fusion.asc)
- Case 4: [使用双缓冲重叠搬运与计算](rms_norm_double_buffer.asc)
- Case 5: [每块处理两行，复用权重](rms_norm_ub_utilization.asc)
- Case 6: [四路累加、二分合并与归一化融合](rms_norm_binary_sum.asc)

## 本样例支持的产品及CANN软件版本

| 产品 | CANN 软件版本 | 架构 |
| --- | --- | --- |
| Ascend 950PR&950DT 系列产品 | ≥ 9.3.0 | dav-3510 |

## 目录结构介绍

```text
rms_norm_tensor_high_performance
├── CMakeLists.txt          // 编译配置
├── README.md
├── README_en.md
├── data_utils.h
├── rms_norm.asc            // Host 调用和 Case 选择
├── rms_norm_common.h       // 公共常量、布局和类型转换
├── rms_norm_naive.asc
├── rms_norm_preload_gamma.asc
├── rms_norm_multi_core.asc
├── rms_norm_vf_fusion.asc
├── rms_norm_double_buffer.asc
├── rms_norm_ub_utilization.asc
├── rms_norm_binary_sum.asc
└── scripts
    ├── gen_data.py         // 生成输入和真值
    └── verify_result.py    // 校验输出
```

主文件负责设备资源管理和内核调用。[rms_norm_common.h](rms_norm_common.h) 定义固定规格、静态布局和公共类型转换函数。编译时仅包含与所选阶段对应的实现，文件名按优化方案命名。

## 样例描述

**样例功能**　RMSNorm 沿最后一维对每行输入做均方根归一化，再乘以各列的可学习权重 gamma。

**应用场景**　Transformer 中的注意力层和前馈网络可使用 RMSNorm 对每个 token 的隐藏向量做归一化。

**计算公式**　设输入有 $a$ 行，每行有 $r$ 个元素。

$$
\mathrm{RMS}_i=\sqrt{\frac{1}{r}\sum_{j=0}^{r-1}x_{ij}^2+\varepsilon}
$$

$$
y_{ij}=\frac{x_{ij}}{\mathrm{RMS}_i}\cdot\gamma_j
$$

其中，$a=4096$，$r=8192$，稳定项 $\varepsilon=10^{-6}$ 为 FP32 常量，用于避免全零行出现除零。

**样例规格**

<table border="2">
<tr><td align="center">样例类型（OpType）</td><td colspan="4" align="center">RMSNorm</td></tr>
<tr><td rowspan="3" align="center">样例输入</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
<tr><td align="center">x</td><td align="center">[4096, 8192]</td><td align="center">float16</td><td align="center">ND</td></tr>
<tr><td align="center">gamma</td><td align="center">[8192]</td><td align="center">float16</td><td align="center">ND</td></tr>
<tr><td align="center">样例输出</td><td align="center">y</td><td align="center">[4096, 8192]</td><td align="center">float16</td><td align="center">ND</td></tr>
<tr><td align="center">核函数名</td><td colspan="4" align="center">rms_norm</td></tr>
</table>

## 样例实现

### 性能指标说明

**表1 AI Vector Core 性能指标字段说明表**

| 字段名 | 字段含义 |
| --- | --- |
| Block Dim | 内核启动的向量 block 数量。 |
| Task Duration(μs) | 单次算子任务的总耗时。 |
| aiv_vec_time(μs) | 向量计算指令耗时，包括类型转换、归约和归一化。 |
| aiv_scalar_time(μs) | 标量指令耗时，包括地址计算和循环控制。 |
| aiv_mte2_time(μs) | 从全局内存（GM）搬入统一缓冲区（UB）的指令耗时。 |
| aiv_mte3_time(μs) | 从 UB 写回 GM 的指令耗时。 |

### 数据布局与计算流程

每个向量核独立完成所分配行的全部计算。以 Case 3 为例，向量计算需要两次读取 x。第一次将 half 转为 FP32 并求整行 RMS，第二次直接读取 FP32 副本做归一化和权重乘法。两次读取都在统一缓冲区（UB）内完成，x 只从全局内存（GM）搬入一次。

```text
GM                       UB                       向量寄存器
gamma ── MTE2 ──► gammaIn ── CastRow ──► gammaFp32 ───────────┐
                                                            │
x ────── MTE2 ──► xUb ── 第一遍 ──► 转 float、缓存并累加平方 → RMS   │
                    └── 第二遍 ──► 读 FP32 副本 → 除以 RMS → 乘 gamma
                                                            │
y ◄───── MTE3 ── yUb ◄────────────── 打包写入 UB ◄── 转 half ─┘
```

- **搬入与搬出**。用 `asc::te::make_tensor` 描述 GM 和 UB 的数据布局，通过 `asc::te::copy_gm_to_ub` 和 `asc::te::copy_ub_to_gm` 搬运。各流水通过 `asc::te::mutex` 交接同一缓冲槽。
- **向量计算**。每组读取 64 个 half，转换为 float 后再平方。累加、归约、归一化和权重乘法均使用 float32。
- **输出转换**。乘 gamma 后按最近偶数舍入转为 half。使用 pack 存储模式直接写出偶数通道中的 64 个 half。写入坐标按 float 计，为 half 偏移的一半。每行输出 16384 字节。

**实现约束**

所有阶段使用相同的编译期常量。每行正好有 128 组，每组 64 个 FP32 元素。输入、权重和输出的列循环使用全掩码。少于 64 个元素的归约结果和行统计量仍需按有效元素数计算。通过 `FixedLayout<N>()` 将长度编码到 Tensor 布局类型中，行均值直接乘以常量 `1.0F / 8192`。

### Case 0: 单核逐行计算（基准）

**实现方式**　[rms_norm_naive.asc](rms_norm_naive.asc) 对每行分别搬入 x 和 gamma。`CastAndSquare` 将 x 转为 FP32，向 UB 写入转换结果和平方值。`ReduceRow` 做三级归约（8192 → 128 → 2 → 1）。前两级处理完整向量，最后一级仅累加两个有效值。`NormalizeRow` 计算归一化结果并乘以权重，`StoreRow` 转为 half 后写出。

x、gamma 和 y 各搬运 4096 次，每次 16 KiB，合计 192 MiB。所有行共享相同权重，因此可以消除重复的 gamma 搬运和转换。

**关键代码**

```cpp
gammaCompute.lock();
CastRow(gammaUb, gammaFp32);
gammaCompute.unlock();
CastAndSquare(xUb, xFp32, scratch);
readInput.unlock();
ReduceRow(scratch, work, total);
NormalizeRow(xFp32, gammaFp32, scratch, total);
writeOutput.lock();
StoreRow(scratch, packed);
writeOutput.unlock();
```

**性能数据**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 4942.531 | 2563.103 | 64.795 | 2318.844 | 955.283 |

**优化效果分析**　单核处理全部 4096 行，gamma 重复搬入 4096 次，仅权重读取就占 64 MiB。MTE2 和 Vector 耗时分别为 2318.844 μs 和 2563.103 μs。

**下一步优化方向**　将所有行共享的 gamma 搬入和转换移到行循环之前。

---

### Case 1: 预加载并跨行复用 gamma

**实现方式**　[rms_norm_preload_gamma.asc](rms_norm_preload_gamma.asc) 将 gamma 的搬入和转换移到行循环之前。转换后的 32 KiB FP32 权重常驻 UB，部分和使用独立的 512 B 工作区，与 Case 0 保持相同的 UB 布局。gamma 的 GM 读取量降至 16 KiB，单核仍需处理全部 4096 行。

**关键代码**

```cpp
gammaInput.lock();
asc::te::copy(asc::te::make_copy(asc::te::copy_gm_to_ub{}), gammaUb, gammaGm);
gammaInput.unlock();
gammaCompute.lock();
CastRow(gammaUb, gammaFp32);
gammaCompute.unlock();
```

**性能数据**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 4164.168 | 2192.939 | 52.411 | 1913.069 | 957.513 |

**优化效果分析**　将 gamma 搬入和转换移出行循环，MTE2 耗时从 2318.844 μs 降至 1913.069 μs，任务耗时下降 15.75%。

**下一步优化方向**　按行分核，让不同向量核独立完成归一化。

---

### Case 2: 按行切分，启用 64 个向量核

**实现方式**　[rms_norm_multi_core.asc](rms_norm_multi_core.asc) 利用不同行相互独立的特点分核。每个核预加载一次权重，处理连续的一段行。4096 行均分为 64 份，编号为 i 的 block 从第 64 × i 行开始，连续处理 64 行（行号从 0 开始）。

核间无需合并部分和。核内仍需将每行 32 KiB 的平方结果写入 UB，再读回进行归约。

**关键代码**

```cpp
const uint32_t first = block_idx * CORE_ROWS;
// ...
for (uint32_t row = 0; row < CORE_ROWS; ++row) {
    uint32_t start = (first + row) * COLS;
    auto xGm = asc::te::make_tensor(asc::te::make_mem_ptr(x + start), layout);
    auto yGm = asc::te::make_tensor(asc::te::make_mem_ptr(y + start), layout);
    // ...
}
```

**性能数据**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 73.592 | 34.791 | 1.283 | 34.703 | 15.826 |

**优化效果分析**　从 1 个 block 扩展到 64 个，每个 block 只处理 64 行，任务耗时下降 98.23%。此处的流水时间按 block 平均，不能直接用来比较全芯片工作量。

**下一步优化方向**　在寄存器中直接累加平方值，省去平方结果的 UB 读写。

---

### Case 3: 在寄存器中累加平方值

**实现方式**　[rms_norm_vf_fusion.asc](rms_norm_vf_fusion.asc) 使用单个寄存器向量累加 128 组平方值，最后只做一次横向归约。`ComputeRmsVf` 同时保留 FP32 输入副本，完成后即可释放输入槽。`ComputeNormVf` 从副本读取 x，完成除法、乘权重、转 half 和打包写出。该阶段仅使用一组输入输出槽。归一化阶段的 128 个向量组互不依赖，使用 `#pragma unroll 4` 展开循环。Case 4、5 继续使用这个展开方式。

**关键代码**

```cpp
auto sum = asc::te::experimental::fill(0.0F);
for (uint16_t group = 0; group < GROUPS; ++group) {
    uint32_t pos = base + group * LANES;
    auto value = asc::te::experimental::cast<float, TO_FLOAT>(
        asc::te::experimental::load<asc::te::experimental::load_sideband_mode::unpack>(
            x, asc::te::make_coord(pos))
            .with_mask(all));
    asc::te::experimental::store(converted, asc::te::make_coord(pos), value);
    sum = sum + value * value;
}
auto total = asc::te::experimental::reduce_sum<asc::te::experimental::reduce_scope::element, float>(sum);
uint32_t valid = 1;
total.with_mask(asc::te::experimental::update_mask<float>(valid));
auto result = asc::te::experimental::sqrt(total * INV_COLS + EPSILON);
```

**性能数据**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 68.929 | 28.487 | 1.171 | 35.911 | 15.871 |

**优化效果分析**　在寄存器中累加平方值，融合归一化与输出转换，Vector 时间从 34.791 降至 28.487 μs。

**下一步优化方向**　为输入和输出分别设置两个缓冲槽，减少相邻块对同一槽的等待。

---

### Case 4: 使用双缓冲重叠搬运与计算

**实现方式**　[rms_norm_double_buffer.asc](rms_norm_double_buffer.asc) 沿用 Case 3 的计算过程，将 x 和 y 各扩展为两个槽。每轮依次调用 `ProcessTile<0>` 和 `ProcessTile<1>`，把槽偏移和同步编号固定为编译期常量。32 轮处理 64 行。每次搬运仍为一行。

**关键代码**

```cpp
const uint32_t first = block_idx * CORE_ROWS;
static_assert(CORE_ROWS % (2 * TILE_ROWS) == 0);
for (uint32_t row = 0; row < CORE_ROWS; row += 2 * TILE_ROWS) {
    uint32_t pos = (first + row) * COLS;
    ProcessTile<0>(x + pos, y + pos, storage);
    ProcessTile<1>(x + pos + TILE_SIZE, y + pos + TILE_SIZE, storage);
}
```

**性能数据**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 51.085 | 28.421 | 1.106 | 44.336 | 16.174 |

**优化效果分析**　双缓冲后 Vector 时间基本不变，任务耗时下降 25.89%。这与搬运和计算重叠的预期一致，具体重叠区间需查看流水时间线。

**下一步优化方向**　利用剩余 UB 空间增大单次搬运量，减少同步次数。

---

### Case 5: 每块处理两行，复用权重

**实现方式**　[rms_norm_ub_utilization.asc](rms_norm_ub_utilization.asc) 将每槽容量扩展至两行。双缓冲的 x 和 y 各占 64 KiB，FP32 输入副本占 64 KiB，权重占 32 KiB，统计量预留 256 B，共 224.25 KiB。再增加一行需要额外 96 KiB，超过容量。

每核主循环执行 16 轮，每轮依次处理两个双行块，共 32 个完整块。每个方向的搬运调用数降至 64 × 32 = 2048。归一化时先加载一组 gamma，再对两行分别应用各自的 RMS。

**关键代码**

```cpp
uint32_t pos = group * LANES;
auto weight = asc::te::experimental::load(gamma, asc::te::make_coord(pos)).with_mask(all);
auto x0 = asc::te::experimental::load(converted, asc::te::make_coord(pos)).with_mask(all);
auto half0 = asc::te::experimental::cast<half, TO_HALF>((x0 / factor0) * weight);
auto& packed0 = (asc::te::experimental::reg_tensor<float>&)half0;
asc::te::experimental::store<asc::te::experimental::store_sideband_mode::pack>(
    y, asc::te::make_coord(pos / 2), packed0);
auto x1 = asc::te::experimental::load(converted, asc::te::make_coord(pos + COLS)).with_mask(all);
auto half1 = asc::te::experimental::cast<half, TO_HALF>((x1 / factor1) * weight);
auto& packed1 = (asc::te::experimental::reg_tensor<float>&)half1;
asc::te::experimental::store<asc::te::experimental::store_sideband_mode::pack>(
    y, asc::te::make_coord((pos + COLS) / 2), packed1);
```

**性能数据**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 49.848 | 25.685 | 0.744 | 45.140 | 10.771 |

**优化效果分析**　两行合批使写回次数减半，MTE3 时间从 16.174 降至 10.771 μs。两行共享 gamma，Vector 时间也有所下降。

**下一步优化方向**　拆分平方累加的依赖链，并在归一化时直接计算 RMS 倒数。

---

### Case 6: 四路累加、二分合并与归一化融合

**实现方式**　[rms_norm_binary_sum.asc](rms_norm_binary_sum.asc) 继承 Case 5 的分块和权重复用。`ComputeSumVf` 将每行分成四段，每段 2048 列。每轮从四段相同位置各读取 64 个元素，转换为 FP32 并缓存。四个寄存器分别执行 32 次 FMA，然后按 `(sum0 + sum2) + (sum1 + sum3)` 合并，最后对 64 个通道做一次横向归约。部分和无需写回 UB。

`ComputeNormVf` 直接从 UB 读取两个平方和，在寄存器中计算 `1 / sqrt(sum * INV_COLS + EPSILON)`。两次 `asc::te::experimental::gather` 分别广播第 0 和第 1 个通道的倒数，省去倒数写回 UB 和重新加载的步骤。归一化按四组手动展开，每轮先读取两行对应的四组数据及共享权重，再完成乘法、转换和打包写回。这里相邻读写的是归一化结果对应的列，平方和仍按四段独立累加。

**关键代码**

```cpp
auto sum = (sum0 + sum2) + (sum1 + sum3);
auto total = asc::te::experimental::reduce_sum<asc::te::experimental::reduce_scope::element, float>(sum);
asc::te::experimental::store<asc::te::experimental::store_sideband_mode::store_1st>(
    rms, asc::te::make_coord(row), total);
```

```cpp
uint32_t remaining = TILE_ROWS;
auto mask = asc::te::experimental::update_mask<float>(remaining);
auto sums =
    asc::te::experimental::load(rms, asc::te::make_coord(0)).with_mask(asc::te::experimental::all_mask<float>());
sums.with_mask(mask);
auto var = sums * INV_COLS + EPSILON;
auto one = asc::te::experimental::fill(1.0F, mask);
auto rstd = one / asc::te::experimental::sqrt(var);
auto inf = asc::te::experimental::fill(__builtin_inff(), mask);
auto zero = asc::te::experimental::fill(0.0F, mask);
rstd = asc::te::experimental::select(var == inf, zero, rstd);
rstd = asc::te::experimental::select(var == zero, inf, rstd);
// Broadcast the two inverse RMS values directly from the register.
auto factor0 = asc::te::experimental::gather(rstd, asc::te::experimental::fill(uint32_t{0}));
auto factor1 = asc::te::experimental::gather(rstd, asc::te::experimental::fill(uint32_t{1}));
```

**性能数据**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 49.608 | 18.960 | 0.745 | 45.253 | 11.220 |

**优化效果分析**　与 Case 5 相比，Case 6 的 Vector 耗时下降约 26.2%，但 MTE2 活跃时间仍约为 45 μs。两个 Case 的 GM→UB 搬运量相同。复测时，按 64 个 block 取平均，Case 5 和 Case 6 的 MTE2 活跃时间分别为 44.621 μs 和 44.787 μs，活跃占比分别为 95.7% 和 96.8%，GM→UB 读带宽仅从 21.270 GB/s 增至 21.437 GB/s。此次复测的任务耗时从 48.776 μs 降至 48.432 μs，降幅约为 0.71%。这些数据表明，MTE2 搬入很可能是限制整体性能的主要因素，因此缩短 Vector 计算时间带来的端到端收益有限。

## 性能对比总结

### Ascend 950 性能对比

加速比为 Case 0 的 Task Duration 均值除以当前 Case 的均值。降幅按相邻 Case 的 Task Duration 均值计算。

| Case | 优化策略 | Block Dim | Task Duration(μs) | aiv_vec_time(μs) | 较上一阶段降幅 | 相对 Case 0 加速比 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 0 | 单核逐行计算（基准） | 1 | 4942.531 | 2563.103 | — | 1.00x |
| 1 | 预加载并跨行复用 gamma | 1 | 4164.168 | 2192.939 | 15.75% | 1.19x |
| 2 | 按行切分，启用 64 个向量核 | 64 | 73.592 | 34.791 | 98.23% | 67.16x |
| 3 | 在寄存器中累加平方值 | 64 | 68.929 | 28.487 | 6.34% | 71.70x |
| 4 | 使用双缓冲重叠搬运与计算 | 64 | 51.085 | 28.421 | 25.89% | 96.75x |
| 5 | 每块处理两行，复用权重 | 64 | 49.848 | 25.685 | 2.42% | 99.15x |
| 6 | 四路累加、二分合并与归一化融合 | 64 | 49.608 | 18.960 | 0.48% | 99.63x |

> **注意**　Case 1 到 Case 2 的主要变化是从单核切换到多核。比较相同并行度下的优化效果时，建议以 Case 2 为基准。Case 6 相比 Case 2 的任务耗时下降约 32.6%。

### 优化要点总结

| 优化手段 | 核心原理 | 使用建议 |
| --- | --- | --- |
| 权重预加载 | 将跨行不变的搬入和类型转换移出循环 | 根据权重大小和复用次数评估 UB 占用 |
| 多核并行 | 沿独立的行切分，避免跨核归约 | 检查行数能否均分以及各核的结束时间 |
| 寄存器累加 | 在寄存器中保留部分和 | 对比 Vector 耗时和 UB 读写量 |
| 双缓冲 | 相邻块交替使用两个缓冲槽 | 结合时间线确认搬运和计算的重叠区间 |
| 多行分块 | 合并搬运并跨行共享权重 | 同时核算双缓冲和 FP32 副本的空间 |
| 四路累加 | 缩短累加依赖链，二分合并部分和 | 累加顺序变化后重新校验精度，同时比较总耗时 |

### 理论性能分析

目标平台每核提供 248 KiB UB。下表按源码统计每核静态工作区大小和全部 block 的搬运次数。

| 阶段 | 每核静态工作区（字节） | x 搬入次数 | gamma 搬入次数 | y 写回次数 |
| --- | ---: | ---: | ---: | ---: |
| 0 | 148000 | 4096 | 4096 | 4096 |
| 1 | 148000 | 4096 | 1 | 4096 |
| 2 | 148000 | 4096 | 64 | 4096 |
| 3 | 98560 | 4096 | 64 | 4096 |
| 4 | 131328 | 4096 | 64 | 4096 |
| 5～6 | 229632 | 2048 | 64 | 2048 |

#### 基本原理

设单核处理 $R$ 行，每块 $B$ 行，共 $K=\lceil R/B\rceil$ 块。用 $t_2,t_v,t_3$ 表示满块搬入、向量计算和写回的耗时。各阶段的输入和输出槽由独立的锁保护，稳态下相邻行的搬入与写回可以重叠。

Case 3 将计算分为转换与求 RMS、归一化与输出两段。转换结束并完成行归约后，输入槽可以复用。输出槽只在第二段占用。单槽下同一块的计算仍然有前后依赖，但下一块的搬入有机会与当前块的归一化重叠。

双缓冲下，不同块可以重叠执行。每条流水一次处理一个块，同一槽每隔两个块复用一次，因此稳态平均每块耗时满足以下理论下界。

$$
t_{\mathrm{steady}}\geq\max\left(t_2,t_v,t_3\right)
$$

实际还需考虑首块启动、末块排空和各核共享带宽的影响。多核内核的完成时间取决于最后完成的核。

#### 各流水理论耗时估算

**1. MTE2 搬运时间**

基线逐行搬入 x 和 gamma。预加载后，单核只搬入 R 行 x 和一行 gamma。若并发执行时每核有效读带宽为 $BW_r$，则纯传输时间约为

$$
T_{\mathrm{MTE2,0}}\approx\frac{4Rr}{BW_r},
\qquad T_{\mathrm{MTE2,1+}}\approx\frac{2r(R+1)}{BW_r}
$$

**2. VEC 计算时间**

以 Case 3 至 5 为例，记每组平方累加耗时为 $c_s$，每组归一化、乘权重和输出转换耗时为 $c_n$，每行归约、开方与广播耗时为 $c_r$。各项按相同时间单位计算。

$$
T_{\mathrm{VEC}}\approx R\left[128(c_s+c_n)+c_r\right]
$$

Case 6 将单路累加改为四路 FMA，在归一化 VF 内同时计算两行的 RMS 倒数，需要单独估算。除法、开方和水平归约的代价可用目标平台的向量执行时间校准。

**3. MTE3 搬出时间**

y 为 float16，每个元素写回 2 字节。若每核有效写带宽为 $BW_w$，则

$$
T_{\mathrm{MTE3}}\approx\frac{2Rr}{BW_w}
$$

**4. 固定成本**

预加载后，每核执行一次 gamma 转换、K 次 x 搬入和 K 次 y 搬出。每块还要构造张量视图、交接缓冲槽并调用向量函数。增加每块行数可摊薄这部分开销。

#### 各流水工作量对比

以 Case 5 为例，64 个 block 各处理 64 行，每行 8192 列。每个 block 预加载一次 16 KiB 的 gamma。

| 流水 | 每个 block | 全部 64 个 block |
|---|---:|---:|
| MTE2 搬入 x 与 gamma | 1040 KiB | 65 MiB |
| VEC 每遍向量组数 | 8192 | 524288 |
| MTE3 写回 y | 1024 KiB | 64 MiB |
| 每个方向的 x 或 y 搬运次数 | 32 | 2048 |

**MTE2 与 VEC 的关系**

若搬入、计算、写回完全串行，满块耗时约为 $t_2+t_v+t_3$。充分重叠时，稳态耗时下界为三者的最大值。即使搬入和写回的字节数接近，输入槽何时释放、输出槽何时可写也会改变实际耗时。

上述工作量按源码计算，没有扣除缓存命中。流水重叠和实际耗时需要在目标设备上测量。

## 编译运行

在样例根目录下执行以下步骤。数据生成和校验脚本依赖 Python 3 和 NumPy。

- 切换 Case

  通过 `-DSCENARIO_NUM=N` 选择 Case 0～6，`rms_norm.asc` 根据该值引入对应优化方案的源码文件。

- 配置环境变量

  根据 CANN 开发套件包的[安装方式](../../../../../docs/zh/quick_start.md#prepare&install)配置环境变量。以下命令使用默认安装目录。

  ```bash
  source /usr/local/Ascend/cann/set_env.sh
  ```

- 样例执行

  以 Case 0 为例，默认在设备 0 上运行。

  ```bash
  SCENARIO_NUM=0
  mkdir -p build && cd build
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=${SCENARIO_NUM} ..
  cmake --build . -j
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  仿真模式请使用独立构建目录，在首次配置时添加 `-DCMAKE_ASC_RUN_MODE=sim`。

- 编译选项说明

  | 选项 | 可选值 | 说明 |
  | --- | --- | --- |
  | `CMAKE_ASC_RUN_MODE` | `npu`（默认）、`sim` | NPU 上板运行或仿真运行 |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | 目标芯片架构 |
  | `SCENARIO_NUM` | 0～6，默认 0 | 优化阶段编号 |

- 执行结果

  脚本生成 `input/x.bin`、`input/gamma.bin` 和 `output/golden.bin`。各阶段共用 `output/output.bin`，请在每次运行后校验。有限元素要求 MERE < 1/1024 且 MARE < 10/1024，NaN 位置和无穷大符号必须一致。成功时打印 `test pass`。

### 性能分析

#### msOpProf 工具介绍

msOpProf工具是单算子性能分析工具。支持 `msopprof` 和 `msopprof simulator` 两种使用方式。该工具协助用户定位算子内存、算子代码以及算子指令的异常，实现全方位的算子调优。当前支持基于不同运行模式（上板或仿真）和不同文件形式（可执行文件或算子二进制.o文件）进行性能数据的采集和自动解析。

- 上板性能采集

    上板性能采集可测量算子在昇腾 AI 处理器上的执行时间。

    在 `build` 目录下使用 `msopprof` 采集可执行文件 `demo` 的性能数据。

    ```bash
    msopprof ./demo
    ```

    - 性能数据说明

      命令执行完成后，默认目录下会生成 `OPPROF_{timestamp}_XXX` 文件夹。以下示例展示了该文件夹的结构。

      ```text
      ├──dump                       # 原始的性能数据，用户无需关注
      ├──ArithmeticUtilization.csv  # cube/vector指令cycle占比
      ├──L2Cache.csv                # L2 Cache命中率，影响MTE2，建议合理规划数据搬运逻辑，增加命中率
      ├──Memory.csv                 # UB，L1和主存储器读写带宽速率
      ├──MemoryL0.csv               # L0A，L0B，和L0C读写带宽速率
      ├──MemoryUB.csv               # Vector和Scalar到UB的读写带宽速率
      ├──OpBasicInfo.csv            # 算子基础信息
      ├──PipeUtilization.csv        # 采集计算单元和搬运单元耗时和占比
      ├──ResourceConflictRatio.csv  # UB上的bank group、bank conflict和资源冲突率在所有指令中的占比
      └──visualize_data.bin         # MindStudio Insight呈现文件
      ```

分别查看任务耗时、流水活跃时间和读带宽。

```bash
cat ./OPPROF_*/OpBasicInfo.csv
cat ./OPPROF_*/PipeUtilization.csv
cat ./OPPROF_*/Memory.csv
```
