# Optimizing RMSNorm with the Tensor API

## Overview

This sample uses the Ascend C Tensor API to optimize row reductions and normalization. Seven cases show how weight reuse, multicore execution, register accumulation, and overlapping data transfers affect RMSNorm performance.

**Optimization steps**

- Case 0: [Process one row at a time on a single core](rms_norm_naive.asc)
- Case 1: [Preload gamma and reuse it across rows](rms_norm_preload_gamma.asc)
- Case 2: [Distribute rows across 64 vector cores](rms_norm_multi_core.asc)
- Case 3: [Accumulate squares in registers](rms_norm_vf_fusion.asc)
- Case 4: [Overlap transfers and computation with double buffering](rms_norm_double_buffer.asc)
- Case 5: [Process two rows per tile and share weights](rms_norm_ub_utilization.asc)
- Case 6: [Use four accumulators, pairwise reduction, and fused normalization](rms_norm_binary_sum.asc)

## Supported Products and CANN Versions

| Product | CANN version | Architecture |
| --- | --- | --- |
| Ascend 950PR and 950DT series | 9.3.0 or later | dav-3510 |

## Directory Structure

```text
rms_norm_tensor_high_performance
├── CMakeLists.txt          // Build configuration
├── README.md
├── README_en.md
├── data_utils.h
├── rms_norm.asc            // Host code and case selection
├── rms_norm_common.h       // Constants, layouts, and type conversions
├── rms_norm_naive.asc
├── rms_norm_preload_gamma.asc
├── rms_norm_multi_core.asc
├── rms_norm_vf_fusion.asc
├── rms_norm_double_buffer.asc
├── rms_norm_ub_utilization.asc
├── rms_norm_binary_sum.asc
└── scripts
    ├── gen_data.py         // Input and reference data generation
    └── verify_result.py    // Output verification
```

[rms_norm.asc](rms_norm.asc) manages device resources and launches the kernel. At compile time, it includes only the source file corresponding to the selected optimization. [rms_norm_common.h](rms_norm_common.h) defines the shared constants, layouts, and conversion functions.

## Sample Description

**Operation**

RMSNorm normalizes each row along the last dimension and multiplies each column by its learned weight, gamma. Transformer attention and feed-forward layers can use this operation to normalize each token’s hidden vector.

**Equations**

Let $a$ be the number of rows and $r$ the number of elements per row.

$$
\mathrm{RMS}_i=\sqrt{\frac{1}{r}\sum_{j=0}^{r-1}x_{ij}^2+\varepsilon}
$$

$$
y_{ij}=\frac{x_{ij}}{\mathrm{RMS}_i}\cdot\gamma_j
$$

This sample fixes $a=4096$ and $r=8192$. The FP32 constant $\varepsilon=10^{-6}$ prevents division by zero for an all-zero row.

**Specifications**

<table border="2">
<tr><td align="center">Operator type</td><td colspan="4" align="center">RMSNorm</td></tr>
<tr><td rowspan="3" align="center">Inputs</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
<tr><td align="center">x</td><td align="center">[4096, 8192]</td><td align="center">float16</td><td align="center">ND</td></tr>
<tr><td align="center">gamma</td><td align="center">[8192]</td><td align="center">float16</td><td align="center">ND</td></tr>
<tr><td align="center">Output</td><td align="center">y</td><td align="center">[4096, 8192]</td><td align="center">float16</td><td align="center">ND</td></tr>
<tr><td align="center">Kernel name</td><td colspan="4" align="center">rms_norm</td></tr>
</table>

## Implementation

### Performance Metrics

| Field | Meaning |
| --- | --- |
| Block Dim | Number of vector blocks launched by the kernel. |
| Task Duration (μs) | Elapsed time for one operator task. |
| aiv_vec_time (μs) | Time spent on vector instructions, including conversion, reduction, and normalization. |
| aiv_scalar_time (μs) | Time spent on scalar instructions such as address calculation and loop control. |
| aiv_mte2_time (μs) | Time spent transferring data from global memory (GM) to the unified buffer (UB). |
| aiv_mte3_time (μs) | Time spent transferring data from UB to GM. |

### Data Layout and Computation

Each vector core completes all computations for its assigned rows. In Case 3, the kernel transfers x from GM once and makes two passes in UB.

```text
gamma (GM) -> MTE2 -> gammaIn -> CastRow -> gammaFp32
x (GM)     -> MTE2 -> xUb
Pass 1     -> Convert x to FP32, cache it, accumulate squares, and compute RMS
Pass 2     -> Read cached x, divide by RMS, multiply by gammaFp32, and convert to FP16
Output     -> Pack into yUb -> MTE3 -> y (GM)
```

- **Transfers.** `asc::te::make_tensor` describes the layouts. The kernel uses `asc::te::copy_gm_to_ub` and `asc::te::copy_ub_to_gm` for transfers and `asc::te::mutex` to coordinate access to each slot.
- **Computation.** Each group contains 64 FP16 values. The kernel converts them to FP32 before squaring and uses FP32 for accumulation, reduction, normalization, and scaling.
- **Output.** Conversion to FP16 rounds to nearest with ties to even. Packed stores write 64 FP16 values from the even lanes. The store coordinate counts FP32 elements, so it is half the FP16 offset. Each output row occupies 16384 bytes.

**Constraints**

Each row has 128 full groups of 64 elements. Column loops use full masks. Reductions and row statistics with fewer valid lanes use partial masks. `FixedLayout<N>()` encodes the length in the layout type. The kernel multiplies the sum of squares by `1.0F / 8192` to compute the mean.

### Case 0: Process one row at a time on a single core

**Implementation**

[rms_norm_naive.asc](rms_norm_naive.asc)

`CastAndSquare` converts each row to FP32 and writes both the converted values and their squares to UB. `ReduceRow` reduces 8192 squares to 128 partial sums, then two, then one. Only two lanes are valid in the final reduction. `NormalizeRow` applies the RMS and gamma, and `StoreRow` converts the output to FP16.

**Key code**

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

**Performance**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 4942.531 | 2563.103 | 64.795 | 2318.844 | 955.283 |

**Results**

Each of x, gamma, and y requires 4096 transfers of 16 KiB each, for a total of 192 MiB. Repeated reads of gamma alone account for 64 MiB.

**Next step**

Move the transfer and conversion of gamma outside the row loop.

---

### Case 1: Preload gamma and reuse it across rows

**Implementation**

[rms_norm_preload_gamma.asc](rms_norm_preload_gamma.asc)

Load gamma once before the row loop. Keep the 32 KiB FP32 weights in UB and retain the separate 512-byte workspace for partial sums used in Case 0.

**Key code**

```cpp
gammaInput.lock();
asc::te::copy(asc::te::make_copy(asc::te::copy_gm_to_ub{}), gammaUb, gammaGm);
gammaInput.unlock();
gammaCompute.lock();
CastRow(gammaUb, gammaFp32);
gammaCompute.unlock();
```

**Performance**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 4164.168 | 2192.939 | 52.411 | 1913.069 | 957.513 |

**Results**

The kernel reads only 16 KiB of gamma from GM. MTE2 time falls from 2318.844 to 1913.069 μs and task duration drops by 15.75%. One core still processes all 4096 rows.

**Next step**

Assign independent rows to different vector cores.

---

### Case 2: Distribute rows across 64 vector cores

**Implementation**

[rms_norm_multi_core.asc](rms_norm_multi_core.asc)

Each block preloads gamma once. Block $i$ processes 64 consecutive rows starting at zero-based row $64i$. The blocks do not need to combine partial sums. Each row still writes 32 KiB of square results to UB and reads them back for reduction.

**Key code**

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

**Performance**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 73.592 | 34.791 | 1.283 | 34.703 | 15.826 |

**Results**

Increasing the block count from 1 to 64 reduces task duration by 98.23%. Pipeline times are averages across blocks, so they do not measure total device work.

**Next step**

Avoid writing 32 KiB of squares per row to UB and reading them back for reduction.

---

### Case 3: Accumulate squares in registers

**Implementation**

[rms_norm_vf_fusion.asc](rms_norm_vf_fusion.asc)

`ComputeRmsVf` accumulates 128 groups of squares in one vector register and performs a single horizontal reduction. It caches the FP32 input so the input slot can be released. `ComputeNormVf` divides by the RMS, multiplies by gamma, converts to FP16, and packs the result. Cases 3–5 use `#pragma unroll 4` for the independent groups in the normalization loop.

**Key code**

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

**Performance**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 68.929 | 28.487 | 1.171 | 35.911 | 15.871 |

**Results**

Register accumulation and fused output conversion reduce vector time from 34.791 to 28.487 μs.

**Next step**

Give the input and output two slots each so adjacent tiles can use different slots.

---

### Case 4: Overlap transfers and computation with double buffering

**Implementation**

[rms_norm_double_buffer.asc](rms_norm_double_buffer.asc)

Keep the Case 3 computation. Alternate `ProcessTile<0>` and `ProcessTile<1>` so the compiler knows the buffer offsets and synchronization IDs. Each block processes 64 rows in 32 iterations, one row per transfer.

**Key code**

```cpp
const uint32_t first = block_idx * CORE_ROWS;
static_assert(CORE_ROWS % (2 * TILE_ROWS) == 0);
for (uint32_t row = 0; row < CORE_ROWS; row += 2 * TILE_ROWS) {
    uint32_t pos = (first + row) * COLS;
    ProcessTile<0>(x + pos, y + pos, storage);
    ProcessTile<1>(x + pos + TILE_SIZE, y + pos + TILE_SIZE, storage);
}
```

**Performance**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 51.085 | 28.421 | 1.106 | 44.336 | 16.174 |

**Results**

Task duration drops by 25.89% while vector time changes little. This is consistent with increased overlap. A pipeline timeline is needed to locate the overlapping intervals.

**Next step**

Use the remaining UB space to transfer more rows per tile.

---

### Case 5: Process two rows per tile and share weights

**Implementation**

[rms_norm_ub_utilization.asc](rms_norm_ub_utilization.asc)

Each slot now holds two rows. The input and output buffers each occupy 64 KiB, the FP32 input copy uses 64 KiB, weights use 32 KiB, and row statistics reserve 256 bytes. The total is 224.25 KiB. Adding a third row would require another 96 KiB. Each block processes two tiles per iteration for 16 iterations. Both rows share one gamma vector but use their own RMS values.

**Key code**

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

**Performance**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 49.848 | 25.685 | 0.744 | 45.140 | 10.771 |

**Results**

The number of transfers in each direction for x and y falls from 4096 to 2048. MTE3 time drops from 16.174 to 10.771 μs. Reusing gamma also reduces vector time.

**Next step**

Shorten the accumulation dependency chain and compute reciprocal RMS values during normalization.

---

### Case 6: Use four accumulators, pairwise reduction, and fused normalization

**Implementation**

[rms_norm_binary_sum.asc](rms_norm_binary_sum.asc)

`ComputeSumVf` splits each row into four segments of 2048 elements. Each iteration loads 64 elements at the same offset in each segment, converts them to FP32, and caches them. Four registers each accumulate 32 fused multiply-adds. The kernel combines opposite quarters in pairs and reduces the remaining 64 lanes without storing the partial sums in UB.

`ComputeNormVf` reads two sums of squares from UB and computes `1 / sqrt(sum * INV_COLS + EPSILON)` in registers. Two calls to `asc::te::experimental::gather` broadcast lanes 0 and 1 without a round trip through UB. The manually unrolled normalization loop processes four adjacent groups per row and shares weights across the two rows. The adjacent reads and writes correspond to the columns of the normalized output, while the sums of squares remain accumulated independently across four segments.

**Key code**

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

**Performance**

| Task Duration(μs) | aiv_vec_time(μs) | aiv_scalar_time(μs) | aiv_mte2_time(μs) | aiv_mte3_time(μs) |
| ---: | ---: | ---: | ---: | ---: |
| 49.608 | 18.960 | 0.745 | 45.253 | 11.220 |

**Results**

Case 6 reduces vector time by about 26.2% compared with Case 5, but MTE2 active time remains close to 45 μs. Both cases transfer the same amount of data from GM to UB. In a separate profiling run, MTE2 active time averaged 44.621 μs for Case 5 and 44.787 μs for Case 6 across 64 blocks. The corresponding active ratios were 95.7% and 96.8%, while GM-to-UB read bandwidth rose only slightly, from 21.270 to 21.437 GB/s. Task duration in this run fell from 48.776 to 48.432 μs, a reduction of about 0.71%. These measurements suggest that MTE2 input transfers are the main constraint on overall performance, limiting the end-to-end benefit of faster vector computation.

## Performance Summary

### Ascend 950 Performance

Speedup is the mean task duration of Case 0 divided by that of the current case. The reduction compares the current case with the preceding one.

| Case | Optimization | Block Dim | Task Duration (μs) | aiv_vec_time (μs) | Reduction vs. previous case | Speedup vs. Case 0 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 0 | Process one row at a time on a single core | 1 | 4942.531 | 2563.103 | — | 1.00x |
| 1 | Preload gamma and reuse it across rows | 1 | 4164.168 | 2192.939 | 15.75% | 1.19x |
| 2 | Distribute rows across 64 vector cores | 64 | 73.592 | 34.791 | 98.23% | 67.16x |
| 3 | Accumulate squares in registers | 64 | 68.929 | 28.487 | 6.34% | 71.70x |
| 4 | Overlap transfers and computation with double buffering | 64 | 51.085 | 28.421 | 25.89% | 96.75x |
| 5 | Process two rows per tile and share weights | 64 | 49.848 | 25.685 | 2.42% | 99.15x |
| 6 | Use four accumulators, pairwise reduction, and fused normalization | 64 | 49.608 | 18.960 | 0.48% | 99.63x |

> **Note** Case 2 switches from one core to 64. Use Case 2 as the baseline for comparisons at the same level of parallelism. Case 6 reduces task duration by about 32.6% relative to Case 2.

### Optimization Guidelines

| Technique | Principle | What to check |
| --- | --- | --- |
| Preload weights | Move invariant transfers and conversions outside the row loop. | Compare UB usage with the number of times the weights are reused. |
| Use multiple cores | Partition independent rows to avoid cross-core reductions. | Check row distribution and completion times across cores. |
| Accumulate in registers | Keep partial sums in registers. | Compare vector time and UB traffic. |
| Double buffer | Alternate slots between adjacent tiles. | Inspect a timeline to verify overlap. |
| Batch rows | Combine transfers and share weights. | Include both buffer slots and FP32 copies in the UB budget. |
| Use four accumulators | Shorten dependency chains and merge partial sums in pairs. | Recheck accuracy after changing the addition order and compare task duration. |

### Theoretical Performance Analysis

The target provides 248 KiB of UB per core. The table lists static workspace per core and transfer counts across all blocks, calculated from the source.

| Case | Workspace per core (bytes) | x reads | gamma reads | y writes |
| --- | ---: | ---: | ---: | ---: |
| 0 | 148000 | 4096 | 4096 | 4096 |
| 1 | 148000 | 4096 | 1 | 4096 |
| 2 | 148000 | 4096 | 64 | 4096 |
| 3 | 98560 | 4096 | 64 | 4096 |
| 4 | 131328 | 4096 | 64 | 4096 |
| 5–6 | 229632 | 2048 | 64 | 2048 |

#### Pipeline Model

A core processes $R$ rows in $K=\lceil R/B\rceil$ tiles of up to $B$ rows. Let $t_2$, $t_v$, and $t_3$ denote the input transfer, vector computation, and output transfer times for a full tile.

Case 3 releases the input slot after conversion and row reduction. Only normalization and output conversion need the output slot. The next input transfer can therefore overlap with normalization even with one slot per direction.

With double buffering, each pipeline handles one tile at a time and reuses a slot every other tile. The steady-state time per tile has the following lower bound.

$$
t_{\mathrm{steady}}\geq\max\left(t_2,t_v,t_3\right)
$$

Startup, pipeline drain, and shared bandwidth also affect elapsed time. The last core to finish determines kernel completion.

#### Estimated Pipeline Times

**1. MTE2 input transfers**

Case 0 loads both x and gamma for every row. Subsequent cases load gamma once per core. For effective read bandwidth $BW_r$ per core, the estimated transfer times are

$$
T_{\mathrm{MTE2,0}}\approx\frac{4Rr}{BW_r},
\qquad T_{\mathrm{MTE2,1+}}\approx\frac{2r(R+1)}{BW_r}
$$

**2. Vector computation**

For Cases 3–5, let $c_s$ be the cost of accumulating squares for one group, $c_n$ the cost of normalization, scaling, and output conversion per group, and $c_r$ the cost of reduction, square root, and broadcast per row.

$$
T_{\mathrm{VEC}}\approx R\left[128(c_s+c_n)+c_r\right]
$$

Case 6 requires a separate estimate because it uses four FMA chains and computes two reciprocal RMS values in the normalization vector function (VF). Use measured vector times on the target device to estimate division, square root, and horizontal reduction costs.

**3. MTE3 output transfers**

Each FP16 output element occupies two bytes. For effective write bandwidth $BW_w$ per core, the estimated transfer time is

$$
T_{\mathrm{MTE3}}\approx\frac{2Rr}{BW_w}
$$

**4. Fixed costs**

After preloading gamma, each core converts the weights once, loads x $K$ times, and writes y $K$ times. Larger tiles spread the cost of creating tensor views, synchronizing slots, and calling VFs over more rows.

#### Work per Pipeline

In Case 5, each of 64 blocks processes 64 rows of 8192 columns and preloads 16 KiB of gamma.

| Pipeline | Per block | All 64 blocks |
| --- | ---: | ---: |
| MTE2 reads of x and gamma | 1040 KiB | 65 MiB |
| Vector groups per pass | 8192 | 524288 |
| MTE3 writes of y | 1024 KiB | 64 MiB |
| Transfers per direction for x or y | 32 | 2048 |

**MTE2 and vector computation**

Serial execution takes about $t_2+t_v+t_3$ per full tile. With full overlap, the longest stage sets the steady-state lower bound. Slot availability affects elapsed time even when read and write volumes are similar. These estimates do not account for cache hits. Measure overlap and elapsed time on the target device.

## Build and Run

Start in the sample root directory. The data generation and verification scripts require Python 3 and NumPy.

- Select a case

  Set `-DSCENARIO_NUM=N` to a value from 0 to 6. [rms_norm.asc](rms_norm.asc) uses this value to include the source file for the corresponding optimization.

- Configure the environment

  Set up CANN according to the [installation instructions](../../../../../docs/en/quick_start.md#prepare&install). The following command assumes the default installation path.

  ```bash
  source /usr/local/Ascend/cann/set_env.sh
  ```

- Run the sample

  This example runs Case 0 on device 0.

  ```bash
  SCENARIO_NUM=0
  mkdir -p build && cd build
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=${SCENARIO_NUM} ..
  cmake --build . -j
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  For simulation, use a separate build directory and add `-DCMAKE_ASC_RUN_MODE=sim` when configuring it for the first time.

- Build options

  | Option | Values | Description |
  | --- | --- | --- |
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run on an NPU or in the simulator. |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | Target architecture. |
  | `SCENARIO_NUM` | 0–6 (default 0) | Optimization case. |

- Expected result

  The generator writes `input/x.bin`, `input/gamma.bin`, and `output/golden.bin`. Verify each run before another case overwrites `output/output.bin`. For finite elements, mean and maximum relative errors must be below 1/1024 and 10/1024 respectively. NaN positions and infinity signs must match. Success prints `test pass`.

### Performance Analysis

#### About msOpProf

msOpProf profiles a single operator on an NPU or in a simulator. Use `msopprof` or `msopprof simulator` to collect and analyze memory and instruction metrics from an executable or operator object file.

- NPU profiling

    After generating the inputs, run the following command in the `build` directory to measure execution time on an Ascend AI processor.

    ```bash
    msopprof ./demo
    ```

    The tool creates an `OPPROF_{timestamp}_XXX` directory. A typical report contains the following files.

    ```text
    ├──dump                       # Raw profiling data
    ├──ArithmeticUtilization.csv  # Cube and vector instruction cycle ratios
    ├──L2Cache.csv                # L2 cache hit rate
    ├──Memory.csv                 # UB, L1, and main memory bandwidth
    ├──MemoryL0.csv               # L0A, L0B, and L0C bandwidth
    ├──MemoryUB.csv               # Vector and scalar access to UB
    ├──OpBasicInfo.csv            # Operator information and task duration
    ├──PipeUtilization.csv        # Compute and transfer pipeline times and ratios
    ├──ResourceConflictRatio.csv  # UB bank group, bank, and resource conflicts
    └──visualize_data.bin         # MindStudio Insight data
    ```

Inspect task duration, pipeline activity, and read bandwidth in the corresponding reports.

```bash
cat ./OPPROF_*/OpBasicInfo.csv
cat ./OPPROF_*/PipeUtilization.csv
cat ./OPPROF_*/Memory.csv
```
