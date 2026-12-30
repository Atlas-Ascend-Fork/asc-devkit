# Prefetch L2 Cache Sample

## Overview

This sample demonstrates how to use [Prefetch](../../../../../docs/zh/api/SIMD-API/basic_api/cache_control/Prefetch.md) in a tiled GM (Global Memory) to UB (Unified Buffer) data movement and compute scenario: during the tiled copy-compute-write-out of a vector Add, Prefetch is used to preload the next tile's input data into L2 Cache while the current tile is being computed, improving the L2 Cache hit rate, reducing DataCopy-in wait time, and improving performance.

The sample processes two input tensors `x` and `y`, and outputs `z = x + y`. The running scenario is selected through the compilation option `SCENARIO_NUM`.

**This sample is for testing and validation only, not for actual operator usage.**

## Supported Products and CANN Software Versions

| Product | CANN Software Version |
|------|-------------|
| Ascend 960DT products | >= CANN 9.2.0 |

## Directory Structure

```text
├── prefetch_add
│   ├── scripts
│   │   ├── gen_golden.py             // Input data and golden data generation script
│   │   └── verify_result.py          // Verification script for output vs golden data
│   ├── CMakeLists.txt                // Build project file
│   ├── data_utils.h                  // Data read/write utility functions
│   ├── prefetch_add.asc              // Ascend C sample implementation & invocation
│   ├── README.md                     // Sample documentation
│   └── README_en.md                  // Sample documentation (English)
```

## Sample Description

This sample selects the execution branch via the compilation option `SCENARIO_NUM`, whose values correspond to whether Prefetch is used. Both scenarios use the same data scale, tile size, and Add computation logic.

| SCENARIO_NUM | Scenario | Description |
|------|------|------|
| 1 | Vector Add baseline (no prefetch) | Each tile sequentially executes DataCopy (GM→UB) → Add → DataCopy (UB→GM) |
| 2 | Vector Add with prefetch | After the current tile is moved into UB and before Add is executed, a Prefetch of the next tile's `x` and `y` into L2 Cache is issued |

### Formula and Sample Specifications

Both scenarios share the same formula for element-wise vector addition:

$$
z[i] = x[i] + y[i], \quad 0 \le i < 131072
$$

- `x` and `y` are random `float32` data buffers of 131072 elements each, 512KB in size.
- The kernel splits the input into 16 tiles, each with 8192 elements (32KB), executed by a single block.
- Each tile is processed as: DataCopy moves the tile's `x` and `y` from GM into UB → Add computes in UB → DataCopy moves the result from UB back to GM.
- In the baseline scenario, the next tile's input data is read in by DataCopy for the first time and must wait for the GM→L2 Cache transfer, so the L2 read hit rate is low.
- With `Prefetch`, the next tile's `x` and `y` are preloaded into L2 Cache during the current tile's computation (prefetched into L2 Cache only, not written into UB), so the next DataCopy-in hits L2 Cache, forming a pipeline with the current tile's compute and write-out.

#### SCENARIO_NUM=1 (Vector Add Baseline, without Prefetch)

Sample Type (OpType): PrefetchAddNoPrefetch

| name | size | data type | Description |
|------|------|-----------|------|
| x | [131072] | float32 | Input data, 512KB |
| y | [131072] | float32 | Input data, 512KB |
| z | [131072] | float32 | Output data (sample output), 512KB |

Kernel Name: add_without_prefetch

#### SCENARIO_NUM=2 (Vector Add with Prefetch)

Sample Type (OpType): PrefetchAddWithPrefetch

| name | size | data type | Description |
|------|------|-----------|------|
| x | [131072] | float32 | Input data, 512KB |
| y | [131072] | float32 | Input data, 512KB |
| z | [131072] | float32 | Output data (sample output), 512KB |

Kernel Name: add_with_prefetch

## Sample Implementation

### SCENARIO_NUM=1 (Without Prefetch)

`add_without_prefetch` implementation:

1. Create `GlobalTensor<float>` bindings for `x`, `y`, `z` in GM, and create `LocalTensor<float>` at the VECCALC position as the input and output buffers of a single tile in UB:

    ```cpp
    AscendC::GlobalTensor<float> xGm;
    AscendC::GlobalTensor<float> yGm;
    AscendC::GlobalTensor<float> zGm;
    xGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(x), kDataCount);
    yGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(y), kDataCount);
    zGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(z), kDataCount);

    AscendC::LocalTensor<float> xLocal(AscendC::TPosition::VECCALC, kXAddr, kTileLength);
    AscendC::LocalTensor<float> yLocal(AscendC::TPosition::VECCALC, kYAddr, kTileLength);
    AscendC::LocalTensor<float> zLocal(AscendC::TPosition::VECCALC, kZAddr, kTileLength);
    ```

2. In the loop, each tile sequentially executes DataCopy (GM→UB) → Add → DataCopy (UB→GM), with `SetFlag/WaitFlag` maintaining synchronization between MTE2, V, and MTE3:

    ```cpp
    for (uint32_t tile = 0; tile < kTileCount; ++tile) {
        uint32_t offset = tile * kTileLength;
        AscendC::DataCopy(xLocal, xGm[offset], kTileLength);    // Copy x tile into UB
        AscendC::DataCopy(yLocal, yGm[offset], kTileLength);    // Copy y tile into UB
        AscendC::Add(zLocal, xLocal, yLocal, kTileLength);      // Add in UB
        AscendC::DataCopy(zGm[offset], zLocal, kTileLength);    // Copy result back to GM
    }
    ```

3. The next tile's input data is read in by DataCopy for the first time and must wait for the GM→L2 Cache transfer; the L2 read hit rate is nearly 0, and memory access latency becomes the main bottleneck.

### SCENARIO_NUM=2 (With Prefetch)

`add_with_prefetch` implementation:

1. Data bindings are the same as Scenario 1.
2. `PrefetchNextTile` issues the prefetch of the next tile: `PrefetchParams` describes the contiguous segment length in bytes, and `Prefetch` preloads the next tile's `x` and `y` into L2 Cache:

    ```cpp
    __aicore__ inline void PrefetchNextTile(
        AscendC::GlobalTensor<float>& input, uint32_t offset, uint32_t length)
    {
        // PrefetchParams describes the contiguous data segment in bytes
        constexpr uint32_t kSegmentCount = 1;
        constexpr int64_t kStrideBytes = 0;
        AscendC::GlobalTensor<float> nextTile = input[offset];
        AscendC::PrefetchParams params(kSegmentCount, length * sizeof(float), kStrideBytes);
        AscendC::Prefetch(nextTile, params);
    }
    ```

3. In the loop: after the current tile is moved into UB and before Add is executed, issue a Prefetch of the next tile's `x` and `y`, so that the prefetch progresses in parallel with the Vector computation of the current tile:

    ```cpp
    for (uint32_t tile = 0; tile < kTileCount; ++tile) {
        uint32_t offset = tile * kTileLength;
        // ...(the same DataCopy in/out and event synchronization as Scenario 1)
        if (tile + 1 < kTileCount) {
            uint32_t nextOffset = offset + kTileLength;
            PrefetchNextTile(xGm, nextOffset, kTileLength);
            PrefetchNextTile(yGm, nextOffset, kTileLength);
        }
        AscendC::Add(zLocal, xLocal, yLocal, kTileLength);
    }
    ```

4. The next tile's DataCopy-in hits L2 Cache, forming a pipeline between the GM→L2 Cache transfer and the current tile's compute and write-out, effectively hiding GM memory access latency.

## Performance Data and Analysis

When profiling with `msprof --aic-metrics=L2Cache ./prefetch_demo`, compare the execution time and L2 Cache hit rate of the two kernels in `op_summary.csv`:

- `add_without_prefetch`: The next tile's input data is read in by DataCopy for the first time; the L2 read hit rate is nearly 0, with large GM access latency.
- `add_with_prefetch`: By prefetching the next tile's data in advance, subsequent DataCopy-in hits L2 Cache, greatly improving the L2 read hit rate.

### Performance Comparison

The following performance data is the median of 5 independent runs to eliminate random fluctuations.

#### Ascend 960 Series Products (dav-9201 Architecture)

| Metric | add_without_prefetch | add_with_prefetch | Improvement |
|------|----------------------|-------------------|---------|
| **Task Duration (us)** | 56.825 | 46.780 | **1.21x speedup** |
| **aiv_time (us)** | 55.6 | 45.75 | **Reduced by 17.7%** |
| **aiv_read_local_l2_hit** | 1 | 2561 | — |
| **aiv_read_local_l2_miss** | 4101 | 2821 | **Reduced by 31.2%** |

Metric descriptions:

- **Task Duration**: End-to-end kernel execution time, the most direct performance indicator.

- **aiv_time**: Vector Core execution time, including MTE copy-in/out and Vector computation.

- **aiv_read_local_l2_hit**: L2 Cache local read request hit counts.

- **aiv_read_local_l2_miss**: L2 Cache local read request miss counts; a miss must wait for the GM→L2 Cache transfer.

### Conclusion

**Prefetch delivers significant optimization in the tiled GM→UB data movement and compute scenario**. By preloading the next tile's data into L2 Cache during the current tile's computation, **effectively hiding GM memory access latency and achieving approximately 1.2x performance improvement**.

## Compilation and Execution

Execute the following steps in this sample's root directory.

- Configure Environment Variables

  Please refer to the [installation guide](../../../../../docs/en/quick_start.md#prepare&install) to configure environment variables based on your CANN installation.

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN package installation path; defaults to `/usr/local/Ascend`.

- Generate Input Data and Golden Data

  ```bash
  mkdir -p build && cd build
  python3 ../scripts/gen_golden.py
  ```

- Compile and Execute the Baseline Scenario (SCENARIO_NUM=1)

  ```bash
  cmake .. -DSCENARIO_NUM=1
  make -j
  ./prefetch_demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

- Compile and Execute the Prefetch Scenario (SCENARIO_NUM=2)

  ```bash
  cmake .. -DSCENARIO_NUM=2
  make -j
  ./prefetch_demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  Both runs reuse the same set of input data and write results to `output/output.bin`. You can compare the execution time of the two compilation scenarios through the `kernel launch-to-completion` time output by the program.

  When using NPU running mode, set `CMAKE_ASC_RUN_MODE` to `npu`, and ensure that device 0 is visible and supports the target architecture.

  > **Note:** When switching `SCENARIO_NUM`, `CMAKE_ASC_RUN_MODE`, or `CMAKE_ASC_ARCHITECTURES`, it is recommended to use different build directories, or clean the CMake cache in the original build directory before reconfiguring.

- Build Options

  | Option | Values | Description |
  |------|--------|------|
  | `SCENARIO_NUM` | `1` (default), `2` | Scenario number: 1 is the baseline scenario, 2 is the L2 Cache prefetch scenario. |
  | `CMAKE_ASC_RUN_MODE` | `npu`, `sim` | Run mode: NPU execution, NPU simulation. The default CMake value for this sample is `sim`. |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-9201` | NPU architecture. The default CMake value for this sample is `dav-9201`. |

- Result

  The output below indicates that the accuracy comparison succeeds:

  ```bash
  test pass!
  ```
