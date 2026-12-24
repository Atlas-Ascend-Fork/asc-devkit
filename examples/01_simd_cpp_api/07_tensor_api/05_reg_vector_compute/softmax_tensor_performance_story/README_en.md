# Optimizing Softmax Step by Step with the Tensor API

## Overview

This sample uses the register vector operations of the Tensor API to compute Softmax for each row of a two-dimensional ND tensor. Both the input and output have shape `[256, 2048]` and data type `float`. Seven scenarios demonstrate how to split reductions, adjust the amount of data transferred per tile, and combine vector functions (VFs).

The computation for each row is as follows.

```text
m = max(x[row, :])
e = exp(x[row, :] - m)
y[row, :] = e / sum(e)
```

## Supported Products and CANN Versions

| Product | CANN Version |
| --- | --- |
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── CMakeLists.txt              // Build configuration
├── README.md                   // Sample description in Chinese
├── README_en.md                // Sample description in English
├── softmax_tensor.asc          // Operator kernel and host code
└── scripts
    ├── gen_data.py             // Generates input and reference data
    ├── scenarios.py            // Scenario arguments, input shape, and random seed
    └── verify_result.py        // Verifies the output
```

## Sample Description

- Sample Function:

  Set `SCENARIO_NUM` to select a scenario. All seven scenarios compute the same row-wise Softmax. Follow the comparisons below to see how a change in one stage affects the time for the whole operator.

  1. **Reduce dependencies (1 → 2 → 3).** Start with one row, split its reduction into two chains, then assign each chain to a different row. Compare Vector time with total task duration.
  2. **Explore data transfers (3 → 4 and 3 → 5).** In scenario 3, input transfers (MTE2) take more active time than vector computation. Use scenario 3 as the baseline for two separate experiments. Scenario 4 changes when a transfer starts, while scenario 5 changes how much data it moves without keeping the prefetch.
  3. **Balance computation and storage (5 → 6 → 7).** Keep the four-row tile and merge the vector functions. Compare recomputing exponentials with storing and reusing them in the unified buffer (UB).

  | Scenario | Baseline | Rows per transfer | Parallel rows | Implementation change | What to look for |
  | --- | --- | ---: | ---: | --- | --- |
  | 1 | — | 2 | 1 | Call `max_vf`, `sum_vf`, and `div_vf` in sequence for each row. | Trace how the maximum, sum, and normalization depend on one another. Record the baseline duration. |
  | 2 | 1 | 2 | 1 | Accumulate even- and odd-indexed vectors separately, then combine the results. | Does shortening each chain offset the extra merge? |
  | 3 | 2 | 2 | 2 | Reduce two adjacent rows independently. | How does removing the merge and halving VF calls affect Vector time? |
  | 4 | 3 | 2 | 2 | Issue the next load before computing the current tile. | Does earlier prefetching consistently reduce task duration? |
  | 5 | 3 | 4 | 2 | Load four rows at a time and process them in pairs. | How much MTE2 time do fewer transfers save, and how much extra UB space do they require? |
  | 6 | 5 | 4 | 2 | Invoke one merged VF via `asc_vf_call` and recompute exponentials during normalization. | Do fewer VF calls offset the extra computation? |
  | 7 | 6 | 4 | 2 | Call the merged VF directly and use `mem_bar` before reloading cached exponentials. | Compare Vector time and total duration. Both the call and the reuse strategy change. |

  See **Measured pipeline activity** for results. Scenarios 4 and 6 illustrate why an optimization needs to be checked against its baseline even when it reduces one type of work.

- Sample Specifications:

  <table>
    <tr>
      <td align="center">Sample Type (OpType)</td>
      <td colspan="4" align="center">softmax</td>
    </tr>
    <tr>
      <td rowspan="2" align="center">Input</td>
      <td align="center">name</td>
      <td align="center">shape</td>
      <td align="center">data type</td>
      <td align="center">layout</td>
    </tr>
    <tr>
      <td align="center">input</td>
      <td align="center">[256, 2048]</td>
      <td align="center">float</td>
      <td align="center">ND</td>
    </tr>
    <tr>
      <td rowspan="2" align="center">Output</td>
      <td align="center">name</td>
      <td align="center">shape</td>
      <td align="center">data type</td>
      <td align="center">layout</td>
    </tr>
    <tr>
      <td align="center">output</td>
      <td align="center">[256, 2048]</td>
      <td align="center">Same as the input type</td>
      <td align="center">ND</td>
    </tr>
    <tr>
      <td align="center">Kernel Name</td>
      <td colspan="4" align="center">softmax_tensor</td>
    </tr>
  </table>

  All scenarios use seed 42 to generate the same FP32 inputs in the range [-3, 3). The script computes reference values in FP64 and saves them in FP32. The sample supports only the fixed shape shown above.

- Sample Implementation:

  - Key Kernel Steps

    1. Launch 32 vector blocks, each processing eight consecutive rows. Use `asc::te::make_mem_ptr`, `asc::te::make_layout`, and `asc::te::make_tensor` to create one-dimensional views of the contiguous two-dimensional data in global memory (GM) and the unified buffer (UB).
    2. Use `asc::te::mutex` to coordinate the MTE2, Vector, and MTE3 pipelines. Alternate between two UB buffers for input and two for output. Use `asc::te::copy` to transfer two rows per tile from GM to UB in scenarios 1–4 and four rows per tile in scenarios 5–7.
    3. In `row_max`, use `asc::te::experimental::load` to load 64 FP32 elements at a time. Compute each row maximum with `max` and `reduce_max`, then broadcast it with `fill`. Scenario 2 processes even- and odd-indexed vectors in the same row separately and combines the results. Scenarios 3–7 reduce two adjacent rows independently in parallel.
    4. In `exp_sum`, use `exp_diff` to subtract the row maximum and exponentiate the difference. Use `reduce_sum` to sum the exponentials for each row. Scenarios 1–5 pass the broadcast reduction results between three VFs using 512 bytes of temporary UB storage. Scenarios 6 and 7 combine all three steps in `merged_vf` and keep the reduction results in registers.
    5. In `normalize`, divide each exponential by the sum for its row and use `asc::te::experimental::store` to write the result to UB. Scenario 6 recomputes the exponentials. The other scenarios reuse the exponentials cached in UB. Finally, use `asc::te::copy` to transfer the output from UB to GM.

    Each vector holds 64 FP32 elements, so each row contains 32 vectors. In scenario 2, the two loads are 64 elements apart and the loop advances by 128 elements. In scenarios 3–7, the loads are 2048 elements apart and the loop advances by 64 elements.

    The following code shows the core computation for scenarios 6 and 7. In scenario 7, `mem_bar` makes the stored exponentials visible to subsequent vector loads.

    ```cpp
    auto m0 = ex::fill(-3.402823466e+38F, ex::all_mask<float>());
    auto m1 = m0;
    row_max(x, base, m0, m1);
    auto s0 = ex::fill(0.0F, ex::all_mask<float>());
    auto s1 = s0;
    exp_sum(x, y, base, m0, m1, s0, s1);
    if constexpr (SCENARIO_NUM == 7) {
        ex::mem_bar<ex::mem_type::vec_store, ex::mem_type::vec_load>();
    }
    normalize(x, y, base, m0, m1, s0, s1);
    ```

## Reduction and data transfer pipelines

Each row contains 32 vectors of 64 FP32 elements. In scenario 1, each update in `row_max` depends on the previous maximum. The same dependency occurs when `exp_sum` accumulates exponentials. Scenario 2 splits each reduction into two independent chains (binary folding).

```text
v0, v2, ..., v30  -> a ─┐
                       ├─> max(a, b) or a + b -> reduce_max or reduce_sum
v1, v3, ..., v31  -> b ─┘
```

Each chain takes 16 updates. The two chains can advance independently, but combining them costs an extra operation. Scenario 3 assigns one chain to each of two adjacent rows. Each row has its own maximum and sum, so the chains no longer need to be combined.

Each tile passes through three stages. Input and output each use two alternating UB buffers. The diagram shows a possible overlap across tiles, not a measured timeline.

```text
                 1          2          3          4
MTE2 (GM -> UB)  load T0    load T1    load T2    load T3
Vector                      VF T0      VF T1      VF T2
MTE3 (UB -> GM)                        store T0   store T1
```

Scenario 3 issues the load for T1 after issuing the store for T0. Scenario 4 issues the load for T1 before computing T0. The mutexes prevent the next transfer from overwriting a buffer still in use. Scenario 5 starts from scenario 3 and changes the tile size independently of prefetching.

## Measured pipeline activity

On an Ascend950PR_9599 with CANN 9.3.0, all seven scenarios passed verification using the same FP32 input of shape `[256, 2048]` (seed 42). To reproduce the measurements, build each scenario for the NPU and generate its input as described below. Run the following command three times in its build directory.

```bash
msprof op --aic-metrics=PipeUtilization ./demo
```

Each run uses five warm-ups. The table shows the median and range of `Task Duration(us)` from `OpBasicInfo.csv`. For each pipeline, average the corresponding `aiv_*_time(us)` column in `PipeUtilization.csv` over 32 vector blocks per run, then take the median across runs. All times are in microseconds. Pipeline activity can overlap, so the columns do not add up to the task duration.

| Scenario | Compared with | Task duration | Min–max | MTE2 | Vector | MTE3 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | — | 5.195 | 5.187–5.203 | 2.772 | 2.017 | 0.972 |
| 2 | 1 | 4.823 | 4.811–4.957 | 2.726 | 1.279 | 0.981 |
| 3 | 2 | 4.686 | 4.676–4.826 | 2.807 | 1.100 | 0.996 |
| 4 | 3 | 4.747 | 4.729–4.906 | 2.839 | 1.101 | 0.989 |
| 5 | 3 | 4.330 | 4.306–4.352 | 1.777 | 1.212 | 0.717 |
| 6 | 5 | 4.395 | 4.354–4.397 | 1.781 | 1.284 | 0.730 |
| 7 | 6 | 4.144 | 4.106–4.309 | 1.725 | 1.045 | 0.728 |

- **Scenarios 1–3.** Splitting the dependency chain and then processing two rows together reduces Vector time from 2.017 to 1.279 and then 1.100 μs. Processing two rows per VF also reduces the number of VF calls per block from 24 to 12. MTE2 remains active longer than Vector, which motivates testing data transfers next.
- **Scenarios 3 and 4.** Prefetching changes when loads are issued. The median duration changes from 4.686 to 4.747 μs. The ranges overlap, so these runs show no consistent gain. Active times alone cannot show when two pipelines overlap.
- **Scenarios 3 and 5.** Increasing the tile size from two to four rows halves the number of loads and stores per block from four each to two each. The byte count stays the same. MTE2 time drops from 2.807 to 1.777 μs, while UB usage grows from 64.5 to 128.5 KiB.
- **Scenarios 5 and 6.** Merging the three VFs reduces calls per block from 12 to 4 and keeps the row maximum and sum in registers. Recomputing exponentials during normalization avoids storing them in UB but adds vector work. The median duration increases from 4.330 to 4.395 μs.
- **Scenarios 6 and 7.** Reusing exponentials saves a second exponential calculation at the cost of a UB store and a memory barrier. Vector time falls from 1.284 to 1.045 μs. The VF call also changes, so the measurements capture both changes together.

## Build and Run

Run the following steps from the sample root directory. The data generation and verification scripts require Python 3.8 or later and NumPy.

- Configure environment variables

  Configure the environment according to the [CANN installation instructions](../../../../../docs/en/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN installation directory, which defaults to `/usr/local/Ascend`. If multiple versions are installed, load the environment script for 9.3.0 or later, for example, `source /usr/local/Ascend/cann-9.3.0/set_env.sh`.

- Run the Sample

  The following commands run scenario 1.

  ```bash
  SCENARIO_NUM=1
  mkdir -p build && cd build
  cmake -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..
  make -j
  python3 ../scripts/gen_data.py --scenario=${SCENARIO_NUM}
  ./demo
  python3 ../scripts/verify_result.py --scenario=${SCENARIO_NUM}
  ```

  The `--scenario` value for data generation and verification must match the build option `SCENARIO_NUM`. Select a number from 1 to 7 to run a different scenario. The generation script records the scenario number in `build/metadata.txt`.

  For NPU simulation, replace the CMake command above with the following command in the `build` directory. Then continue with compilation, data generation, execution, and verification.

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..
  ```

  Clear the CMake cache in the `build` directory before changing the run mode or scenario. Use simulation for functional verification. Compare performance on the same device with identical inputs and profiling settings.

- Build Options

  | Option | Description |
  | --- | --- |
  | `CMAKE_ASC_RUN_MODE` | Execution mode. Options are `npu` and `sim`. The default is `npu`. |
  | `CMAKE_ASC_ARCHITECTURES` | NPU architecture. Only `dav-3510` is supported. It is the default. |
  | `SCENARIO_NUM` | Optimization scenario number from 1 to 7. The default is 1. |

- Expected Result

  The verifier checks that each output is finite and nonnegative. It compares each element with the reference using a relative tolerance of 1e-5 and an absolute tolerance of 1e-10. Each row must sum to 1 within an absolute tolerance of 1e-5. A successful run of scenario 1 produces output similar to the following.

  ```text
  scenario 1: kernel completed
  Scenario 1 PASS, max_abs=4.66e-10, max_row_error=1.19e-07
  ```
