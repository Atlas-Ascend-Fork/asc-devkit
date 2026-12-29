# Tensor API MxFP4 Matmul High-Performance Sample (Ascend 950PR & 950DT)

## Overview

This document describes how the MxFP4 quantized matmul Step samples in this directory are organized: starting from the Step 0 baseline and progressing through each optimization, it explains the problem and optimization idea of each step. The samples use Ascend C Tensor API to implement high-performance MxFP4 Matmul, with `SCENARIO_NUM` selecting the optimization: Scenario 0 is the single-buffer baseline, and Scenarios 1-7 progressively introduce L1/L0 double buffering, SWAT multi-core scheduling, tail-round tile balancing, UnitFlag fine-grained synchronization, L1 bank conflict removal, scale access coalescing and full-load A. Each scenario keeps its tiling, shape and full kernel in its own `steps/scenarioN_*.h` file, while `mmad_mx.asc` handles the host flow and scenario dispatch.

> **Note**: Scenarios 1-6 each add one optimization on top of the previous scenario. Scenario 6 adds scale coalescing on top of Scenario 5 and changes the tiling to `128/128/512` to fit the enlarged scale window. Scenario 7 targets shapes with a small A and a large B; it branches from Scenario 4 and changes the L1 layout to a resident A area plus double-buffered B/scaleB, so it does not include the half L1 layout of Scenario 5 or the scale coalescing of Scenario 6.

## Supported Products and CANN Version

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT series products | >= CANN 9.3.0 |

## Directory Layout

```text
├── 01_matmul_mxfp4_high_performance_tutorial
│   ├── scripts
│   │   ├── gen_data.py         // input and golden data generation
│   │   └── verify_result.py    // accuracy comparison
│   ├── steps
│   │   ├── mx_matmul_common.h       // shared constants, MatmulShape/Tile helpers
│   │   ├── scenario0_baseline.h        // Scenario 0 baseline: single buffer, column-major
│   │   ├── scenario1_double_buffer.h   // Scenario 1 Double-Buffer: L1/L0 Ping-Pong
│   │   ├── scenario2_swat_schedule.h   // Scenario 2 SWAT: 4-row M window + zigzag N
│   │   ├── scenario3_tail_balance.h    // Scenario 3 last-round tiles split 1x2
│   │   ├── scenario4_unit_flag.h       // Scenario 4 UnitFlag: MMAD/FIXPIPE 512B sync
│   │   ├── scenario5_half_l1.h         // Scenario 5 ping/pong in separate L1 halves
│   │   ├── scenario6_scale_coalesce.h  // Scenario 6 scale window covers 8 data chunks
│   │   └── scenario7_fullload.h        // Scenario 7 A + scaleA resident in L1
│   ├── CMakeLists.txt          // build script
│   ├── data_utils.h            // data read/write helpers
│   ├── figures                 // figures
│   ├── mmad_mx.asc             // host side and SCENARIO_NUM dispatch
│   ├── README.md               // sample document (Chinese)
│   └── README_en.md            // sample document (English)
```

Each scenario keeps its configuration, L1 layout, scheduler and full kernel implementation in its own header, so open `steps/scenarioN_*.h` and read from top to bottom to see the tiling, scheduling and data path of that scenario. `steps/mx_matmul_common.h` only holds the constants and `MatmulShape`/`Tile` types shared by all scenarios; `mmad_mx.asc` handles the host flow and the `SCENARIO_NUM` dispatch.

## MxMatmul Background

A regular matmul has only two matrix inputs:

$$
C = A * B
$$

MxMatmul adds two more inputs, ScaleA and ScaleB. A and B are low-bit MxFP4 data, and ScaleA/ScaleB are scaling factors:

$$
C = (\text{ScaleA} \otimes A) \times (\text{ScaleB} \otimes B)
$$

In MxMatmul, every 32 elements along k share one scale.

## Sample Specification

Each scenario uses a fixed tiling and shape defined in its own `steps/scenarioN_*.h`. `k` is rounded up to a multiple of 64 and zero-padded, and the output type is `bfloat16_t`.

### Inputs and Outputs

| Input/Output | Logical shape | Data type | Layout | Description |
|------|------|----------|------|------|
| A | `[m, k_pad]` | `fp4x2_e1m2_t` | ND | Left matrix, two fp4 values per byte (low nibble first) |
| ScaleA | `[m, scale_k]` | `fp8_e8m0_t` | ND | Scale factors of A, one per 32 elements along k |
| B | `[n, k_pad]` | `fp4x2_e1m2_t` | DN | Right matrix, supplied as `[n, k_pad]` |
| ScaleB | `[n, scale_k]` | `fp8_e8m0_t` | DN | Scale factors of B, stored N-major and read as `scaleb_dn_layout_ptn(scale_k, n)` on the device |
| C | `[m, n]` | `bfloat16_t` | ND | Output matrix |

Here `k_pad = ceil(k/64) x 64` and `scale_k = k_pad/32`. When k is not a multiple of 64, the tail of A/B is zero-padded and the tail of the scales is padded with 127 (1.0 in E8M0); the golden only accumulates the valid K range, so padding never contributes to the result.

### Key Parameters

Constants shared by all scenarios:

| Parameter | Value | Description |
|------|----|------|
| `scale_group_k` | `32` | one scale per 32 elements along k |
| `mx_k_align` | `64` | k alignment granularity; MMAD requires k to be a multiple of 64 |
| `c0_element_b4` | `64` | fractal c0 size of A/B in L1/L0 |
| `c0_element_scale` | `2` | fractal c0 size of scales (32-byte fractal = 16x2) |
| `c0_element_l0c` | `16` | fractal c0 size of L0C |
| `l1_capacity` | `512KB` | L1 capacity, used for layout and capacity checks |
| `small_mmad_threshold` | `10` | sync PIPE_M before a non-first MMAD when `(m/16) x (n/16) < 10` |
| `window_len` | `4` | M-direction window length of SWAT scheduling |
| `tail_m_tile` / `tail_n_tile` | `1` / `2` | last-round tile split ratio (1x1 in Scenario 7) |

Tiling per scenario:

| `SCENARIO_NUM` | Scenario | baseM/baseN/baseK | stepK | scale_reuse | Optimization |
| --- | --- | --- | --- | --- | --- |
| 0 | Baseline | 256/256/256 | 1 | 1 | single buffer, column-major scheduling |
| 1 | Double-Buffer | 256/256/256 | 2 | 1 | L1/L0 Ping-Pong |
| 2 | SWAT scheduling | 256/256/256 | 2 | 1 | 4-row M window + zigzag N |
| 3 | Tail balancing | 256/256/256 | 2 | 1 | 1x2 last-round split |
| 4 | UnitFlag | 256/256/256 | 2 | 1 | 512B MMAD/FIXPIPE synchronization |
| 5 | L1 bank conflict | 256/256/256 | 2 | 1 | ping/pong in separate L1 halves |
| 6 | Scale coalescing | 128/128/512 | 2 | 8 | scale window covers 16 L0 iterations |
| 7 | Full-load A | 128/512/128 | 2 | 1 | A + scaleA resident in L1 |

Scenarios 1-6 each add one optimization on top of the previous scenario. Scenario 6 inherits all optimizations of Scenario 5 (including the half L1 layout), adds scale coalescing, and changes the tiling from `256/256/256` to `128/128/512`. Scenario 7 targets small-A large-B shapes and branches from Scenario 4; it keeps SWAT scheduling, tail balancing and UnitFlag, and changes the L1 layout to a resident A area plus double-buffered B/scaleB, without the half L1 layout of Scenario 5 or the scale coalescing of Scenario 6.

## Sample Implementation

The kernel splits the output into tiles across cores. Each tile runs three nested loops, scale window -> data chunk -> L0 iteration: A/B and ScaleA/ScaleB are moved into L1, loaded into L0A/L0B and L0ScaleA/L0ScaleB, accumulated by Cube, and written back to GM.

### Data Flow Path

```text
Physical address                      Pipeline
  GM
  |  A:copy_gm_to_l1 / ScaleA:copy_gm_to_l1   MTE2
  |  B:copy_gm_to_l1 / ScaleB:copy_gm_to_l1   MTE2
  v
  L1
  |  A:copy_l1_to_l0a / ScaleA:copy_l1_to_l0scalea        MTE1
  |  B:copy_l1_to_l0b / ScaleB:copy_l1_to_l0scaleb        MTE1
  v
  L0A / L0B / L0ScaleA / L0ScaleB
  |
  |  mmad                              MMAD
  v
  L0C
  |
  |  copy_l0c_to_gm: float -> bfloat16       FIX
  v
  GM
```

The data movement and computation flow of MxFP4 quantized matmul is shown in the figure below:

<div align="center">
  <img src="figures/mx-quant-matmul-data-movement-overview.png" width="100%" alt="MxFP4 quantized matmul data movement overview" />
</div>

### Storage Hierarchy and Pipeline Units

| Level | Purpose |
| --- | --- |
| Global Memory (GM) | Holds the full A, B, scaleA, scaleB and output C; shared by all cores |
| L1 Buffer | On-chip buffer between GM and L0; holds A/B chunks and scales, private to each core, 512KB |
| L0A / L0B Buffer | Buffers between L1 and MMAD; hold the A/B fractals used by the current iteration, 64KB each |
| L0A_MX / L0B_MX | Hold scaleA / scaleB, 4KB each, mapped to L0A/L0B at `address / 16` |
| L0C Buffer | Holds accumulated MMAD results, 256KB, private to each core |

| Unit | Function | Operation in this sample |
| --- | --- | --- |
| MTE2 | GM -> L1 | `copy_gm_to_l1` for A/B chunks and scales |
| MTE1 | L1 -> L0 | `copy_l1_to_l0a/l0b` for data, `copy_l1_to_l0scalea/l0scaleb` for scales |
| MMAD | MXFP4 dequantization and multiply-accumulate | `asc_mmad_mx`, accumulating over K into the same L0C |
| FIXPIPE | L0C -> GM | `copy_l0c_to_gm`, NZ -> ND write-back |

Conventions: `baseM/baseN` are the M/N size of one tile and `baseK` is the K length of one MMAD; a `data chunk` is a K-direction data block covered by one GM->L1 transfer and contains `stepK` baseK blocks (`k_l1 = baseK x stepK`); a `scale chunk` is the K range covered by one scale transfer (`scale_k_l1 = baseK x stepK x scale_reuse`); a `round` is one batch of `blockNum` tiles.

### Scenario 0 Baseline

#### 0.1 Problem Statement

Implement a runnable MxFP4 matmul baseline: traverse output tiles in column-major order, and for each tile perform GM->L1, L1->L0, MMAD accumulation and L0C->GM in sequence. L1, L0A and L0B each have a single buffer, so every instruction must wait for the data required by its dependents. The four pipelines are fully serialized. This step is not tied to a specific shape and serves as the control group for all later optimizations.

#### 0.2 Implementation Summary

This step implements a minimal MXFP4 matmul and provides **standard data movement, the MMAD pipeline, single L1/L0 buffers and a general column-major block scheduling policy**. It gives a reproducible reference implementation covering host launch, column-major block scheduling and the data-movement/computation sequence inside a block, and serves as the **control group** for later steps.

The instruction sequence for one tile is MTE2 -> MTE1 -> MMAD -> FIXPIPE. Since L0A/L0B are only 64KB, K cannot be loaded into L0 at once and needs several iterations; each iteration repeats the serialized MTE1-waits-for-MTE2 and MMAD-waits-for-MTE1 pattern.

#### 0.3 Typical Shape

Not fixed. Recommended: `m=8448, k=4096, n=12288`, the same shape used by Scenario 1 for comparison.

#### 0.4 Example Case and Pipeline Analysis

- **Case**: `m=8448, k=4096, n=12288`

With `baseM=baseN=256`, `totalCnt = 33 x 48 = 1584` (`totalCnt` is the total number of tiles the output matrix is divided into, i.e. `m_cnt x n_cnt`), split into 50 rounds on 32 cores (`round=50`, 16 tiles in the last round). One tile needs 16 MMADs along K, and neither MTE2 nor MTE1 overlaps computation. The figure below shows the timing of one output tile (data movement and computation have sequential dependencies, K requires several iterations, and two MMADs are shown as an example).

<div align="center">
  <img src="figures/base-demo-flowchart.png" width="100%" alt="Scenario 0 baseline data-flow timing" />
</div>

#### 0.5 Code Index

- **Sample code**: [scenario0_baseline.h](steps/scenario0_baseline.h)

---

### Scenario 1 Double Buffer

#### 1.1 Problem Statement

In Scenario 0, GM->L1 transfer is fully serialized with L1->L0 transfer and MMAD computation. The root cause is that L1, L0A and L0B each have only one buffer: MTE2 cannot write L1 while MTE1 reads it, and MTE1 cannot write L0A/L0B while MMAD reads them. The pipelines must wait for one another to avoid data corruption.

#### 1.2 Optimization Idea

Enable Ping-Pong buffering at both L1 and L0:

- **L1 level**: while MTE1 reads the L1 ping buffer, MTE2 writes the next batch of data into the pong buffer; while MTE1 reads pong, MTE2 writes into ping. L1 Ping-Pong therefore overlaps MTE2 with MTE1.
- **L0 level**: while MMAD reads the L0A/L0B ping buffer for computation, MTE1 writes the next batch of data into pong; while MMAD reads pong, MTE1 writes into ping. L0 Ping-Pong therefore overlaps MTE1 with MMAD.

This sample sets `stepK=2`, so one L1 data chunk covers `2 x baseK = 512` K elements (two L0 iterations), and L1 alternates between ping and pong. L0 alternates between two sets of L0A/L0B by `l0_counter_ & 1`. Scales are double-buffered together with data so that MTE1 always sees scales and A/B from the same K range.

The expected pipelines without and with Ping-Pong are shown below:

<div align="center">
  <img src="figures/double-buffer.png" width="100%" alt="Double-buffer pipeline comparison" />
</div>

#### 1.3 Typical Shape

Not fixed.

#### 1.4 Example Case and Pipeline Analysis

- **Case**: `m=8448, k=4096, n=12288`

Use `msprof` to analyze the baseline performance and the performance with Ping-Pong enabled for `m=8448, k=4096, n=12288`. Task time shows a significant improvement.

| Scenario | Task time (us) | MTE2 time (us) | MTE2 ratio | Cube time (us) | Cube ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 1131.416 | 914.542 | 0.809 | 544.746 | 0.482 |
| With Ping-Pong | 571.419 | 533.100 | 0.935 | 501.495 | 0.879 |

#### 1.5 Code Index

- **Sample code**: [scenario1_double_buffer.h](steps/scenario1_double_buffer.h)

---

### Scenario 2 SWAT Scheduling

#### 2.1 Problem Statement

Scenario 1 resolves intra-core pipeline overlap, but the multi-core schedule still traverses tiles in column-major order. Within one scheduling round, the tiles accessed by the cores spread over a large range of the M-N plane, which affects the hand-off between the first transfer and the compute stage.

#### 2.2 Optimization Idea

Keep the Scenario 1 data path unchanged (the GM->L1->L0->MMAD pipeline stays the same) and replace only the schedule: introduce an M-direction sliding window (`window_len=4`) and an N-direction zigzag order, so that within one round the cores access tiles concentrated in a more regular M-N subregion, which improves spatial locality. It also gives MTE2 transfers more overlap with MMAD, which raises Cube utilization.

Here `m_cnt` (the number of tile rows along M, `m_cnt = ceil(m / baseM)`) and `n_cnt` (the number of tile columns along N, `n_cnt = ceil(n / baseN)`) are the numbers of tiles the output matrix is divided into along M and N.

For `m=8192, n=1024` with `baseM=baseN=256`: `m_cnt=32, n_cnt=4`, so one window covers 4 M rows x 4 N columns = 16 tiles. In the first round, 32 cores fill exactly two windows and access a region limited to 8 M rows and 4 N columns. Neighboring cores then read adjacent A/B blocks in GM. Accesses of the cores within one round are concentrated in a more regular M-N subregion, which improves spatial locality, gives MTE2 transfers more overlap with MMAD, and raises Cube utilization.

#### 2.3 Typical Shape

- Large `m_cnt x n_cnt`, for example both at least 4, so that the tile placement within one round affects cache and bandwidth behavior.
- Moderate or large K, so that the per-tile workload keeps MMAD busy and amplifies the effect of the first transfer.

#### 2.4 Example Case and Pipeline Analysis

- **Case**: `m=8192, k=1024, n=1024`

Each tile covers `baseM=256` rows along M, so a matrix with `m=8192` is divided into `m_cnt = ceil(8192/256) = 32` tile rows along M. Likewise, `n=1024` is divided into `n_cnt = ceil(1024/256) = 4` tile columns along N. The whole output matrix is therefore divided into `totalCnt = m_cnt x n_cnt = 32 x 4 = 128` tiles.

The 32 cores process these 128 tiles in rounds: each core takes one tile per round, so one round covers 32 tiles, and `ceil(128/32) = 4` rounds are needed.

One M window covers 4 tile rows along M x all 4 tile columns along N, i.e. `4 x 4 = 16` tiles. The 32 tiles processed in each round fill exactly two complete M windows: round 1 covers windows 0 and 1 (tile rows 0-7 along M), round 2 covers windows 2 and 3, and so on, until round 4 covers windows 6 and 7. This shape can theoretically highlight the difference between column-major scheduling and SWAT scheduling. A simplified illustration of SWAT scheduling is shown in the figure below.

<div align="center">
  <img src="figures/swat-column-major-vs-adaptive-window.png" width="100%" alt="SWAT scheduling comparison" />
</div>

#### 2.5 Code Index

- **Sample code**: [scenario2_swat_schedule.h](steps/scenario2_swat_schedule.h)

---

### Scenario 3 Tail Tile Balancing

#### 3.1 Problem Statement

Tiles are processed in rounds of `blockNum`, and the last round usually contains fewer tiles than cores. For `m=8448, n=4096` with `baseM=baseN=256`, `totalCnt = 33 x 16 = 528`: 32 cores need 17 rounds, the first 16 rounds have 32 tiles each, and the last round has only 16. If each tile is still assigned as a whole, only 16 cores work in the last round while the other 16 idle, and the throughput of the last round drops.

#### 3.2 Optimization Idea

When the last-round tile count `tail_cnt = total_cnt % block_num` satisfies `tail_cnt x 2 <= block_num`, split each last-round tile again, doubling the tile count so that more cores participate and the degree of parallelism increases. Non-last rounds keep the original tile size to avoid extra scheduling and MMAD calls.

<div align="center">
  <img src="figures/tail-round-multicore-load-balance.png" width="100%" alt="Last-round tile load-balancing diagram" />
</div>

#### 3.3 Typical Shape

- The last round has noticeably fewer tiles than `block_num`, and the doubled count does not exceed the core count, for example 16 last-round tiles on 32 cores.

#### 3.4 Example Case and Pipeline Analysis

- **Case**: `m=8448, k=4096, n=4096`

With `baseM=baseN=256`, `totalCnt=33x16=528`. If `blockNum=32`, then `round=17`: the first 16 rounds have 32 tiles each, and the last round has 16 tiles, each of size `[256, 256]`. Without last-round load balancing, only 16 cores compute in the last round while the other 16 are idle. With last-round load balancing (currently split into 2 blocks along N), the 16 tiles are split into 32 `[256, 128]` sub-tiles, and all 32 cores participate in the computation.

The figure below shows that after splitting the last-round tiles, all 32 cores in the last round are utilized, the load is more balanced, and the longest per-core time decreases accordingly.

<div align="center">
  <img src="figures/chart_tail_load_balance.png" width="100%" alt="Last-round load-balancing performance comparison" />
</div>

#### 3.5 Code Index

- **Sample code**: [scenario3_tail_balance.h](steps/scenario3_tail_balance.h)

---

### Scenario 4 UnitFlag

#### 4.1 Problem Statement

Before Scenario 4, FIXPIPE must wait for all MMADs of the whole tile before writing L0C back, so MMAD and FIXPIPE have a whole-segment dependency. L0C is only 256KB and the tile in this sample already fills it (`256x256x4 = 256KB`), so L0C double buffering is not an option and FIXPIPE keeps waiting during MMAD.

#### 4.2 Optimization Idea

Enable UnitFlag: every 512B of MMAD results can be written out by FIXPIPE, and the two pipelines synchronize at 512B granularity. In this sample:

- Non-final MMADs use `unit_flag_mode::enable_keep` so that later iterations can keep accumulating into L0C.
- The final MMAD uses `enable_update` to signal that the result is complete.
- FIXPIPE write-back also uses `enable_update`, paired with the final MMAD.
- The software L0C mutex of Scenarios 0-3 is removed; the K loop and the write-back run in sequence inside `Process()`.

<div align="center">
  <img src="figures/unitflag-mmad-fixpipe-parallel-compare.png" width="100%" alt="MMAD and FIXPIPE overlap with UnitFlag" />
</div>

#### 4.3 Typical Shape

Not fixed; use the same shape as Scenario 3 for comparison.

#### 4.4 Example Case and Pipeline Analysis

- **Case**: `m=8448, k=4096, n=4096`

With UnitFlag enabled, FIXPIPE can progress with MMAD at 512-byte granularity.

<div align="center">
  <img src="figures/unitflag_compare.png" width="100%" alt="Pipeline comparison before and after UnitFlag" />
</div>
Check whether MMAD stalls while waiting for FIXPIPE and how `aic_fixpipe_ratio` and `aic_mac_ratio` overlap. Before enabling, FIXPIPE starts only after the last MMAD; after enabling, the two pipelines advance alternately within a tile and Cube utilization improves.

#### 4.5 Code Index

- **Sample code**: [scenario4_unit_flag.h](steps/scenario4_unit_flag.h)

---

### Scenario 5 L1 Bank Conflict

#### 5.1 Problem Statement

The Scenario 4 L1 layout is `A_ping | A_pong | B_ping | B_pong | ...`, with ping and pong adjacent. While MTE2 writes pong, MTE1 reads ping; if the two fall in the same L1 bank, read bandwidth drops because of the bank conflict. The chip gives priority to writes, so conflicting MTE1 reads are delayed, which shows up as slower LOAD instructions.

#### 5.2 Optimization Idea

L1 is divided into two halves, one bank each. Place the complete ping set (A, scaleA, B, scaleB) in the first half (`mx_l1_half = 256KB`) and pong in the second half, so that reads and writes naturally fall in different banks.

<div align="center">
  <img src="figures/L1-bankconflict-Graph.png" width="100%" alt="L1 bank-conflict layout comparison" />
</div>

#### 5.3 Typical Shape

- `m=256, k=4096, n=256`

#### 5.4 Example Case and Pipeline Analysis

- **Case**: `m=256, k=4096, n=256`

The average time of each MTE1 instruction before and after the optimization is listed below, in cycles:

| Scenario | Avg. LOAD_2Dv2 | Avg. LOAD_MX_2Dv2 | Count |
| --- | ---: | ---: | ---: |
| Before removing bank conflicts | 261.2 | 320.0 | 32 |
| After removing bank conflicts | 252.0 | 307.2 | 32 |

The instruction count is unchanged (32), while the average time of both LOAD types decreases after removing bank conflicts, so MTE1 transfer efficiency improves.

#### 5.5 Code Index

- **Sample code**: [scenario5_half_l1.h](steps/scenario5_half_l1.h)

---

### Scenario 6 Scale Access Coalescing

#### 6.1 Problem Statement

In memory-bound shapes, scaleA/scaleB have only one byte per 32 K elements, so each transfer is small. With `baseM=baseN=128, baseK=512`, A and B are `128x512/2 = 32768B` each, while scaleA/scaleB are only `128x(512/32) = 2048B` each, far below the chip-friendly 20KB transfer granularity. MTE2 efficiency is low and MTE2 cannot overlap well with the following MTE1/MMAD. The pipeline shows MTE2 occupying the timeline for long stretches and becoming the bottleneck.

<div align="center">
  <img src="figures/memory-bound-flowchat.png" width="100%" alt="Pipeline with uncoalesced scale transfers" />
</div>

#### 6.2 Optimization Idea

Let one scale transfer cover several data chunks: `scale_reuse=8`, so one scale window covers `8 x k_l1 = 8192` K elements, and scaleA/scaleB are `128x256 = 32KB` each, reaching the chip-friendly transfer size. The 8 data chunks inside a window reuse the same scales; only A/B keep rolling, and the next scale transfer happens when the window changes.

`scale_k_l1 = base_k x stepK x scale_reuse = 8192`, i.e. one GM->L1 scale transfer per `stepK x scale_reuse = 16` L0 iterations. All L0 iterations inside one scale window read the same scales from L1.

<div align="center">
  <img src="figures/memory-bound-flowchat-co.png" width="100%" alt="Pipeline after scale-transfer coalescing" />
</div>

#### 6.3 Typical Shape

- Shape: `m=128, k=8192, n=4096`.

#### 6.4 Example Case and Pipeline Analysis

- **Case**: `m=128, k=8192, n=4096`

msprof is used to collect the performance before and after the scale access coalescing optimization. The table below compares the Task time, MTE2 time and memory ratio of the same case before and after the optimization (time in us); the optimization is implemented by adjusting the size of scaleL1.

| Configuration | scaleL1 | Task time | MTE2 time | Memory ratio |
| --- | --- | ---: | ---: | ---: |
| Before | 2xbaseK (1024) | 71.001 | 50.154 | 0.715 |
| After | 16xbaseK (8192) | 60.957 | 37.136 | 0.619 |

For the same amount of data, MTE2 time drops from `50.154 us` to `37.136 us` and Task time drops from `71.001 us` to `60.957 us`. Scenario 6 uses `128/128/512` tiling while Scenario 5 uses `256/256/256`; compare each with its own best tiling.

#### 6.5 Code Index

- **Sample code**: [scenario6_scale_coalesce.h](steps/scenario6_scale_coalesce.h)

---

### Scenario 7 Full-Load A

#### 7.1 Problem Statement

In the previous scenarios, both A and B must be split along K and moved into L1/L0 chunk by chunk, accumulating along K, and the result of each tile is finally written back to GM. This is called the non-full-load strategy. However, when A is small and B is very large, keeping this strategy causes A to be transferred repeatedly, which may degrade performance. Taking `m=128, k=4096, n=81920` as an example, under the non-full-load strategy, A, scaleA, B and scaleB each load one chunk into L1/L0 at a time and accumulate along K.

With `baseM=128` and `K=4096`, the left matrix takes `Bytes_A = 128x4096x1/2 = 262144B`, while the L1 capacity is 524288B. A occupies only half of L1, so A can be fully loaded into L1.

<div align="center">
  <img src="figures/memory-bound-flowchat1.png" width="100%" alt="Non-full-load A pipeline" />
</div>

#### 7.2 Optimization Idea

Introduce the A-Full-Load strategy to keep the left matrix A resident in L1: A is filled into its resident L1 region chunk by chunk, and scaleA is loaded into L1 at once. B and scaleB are still loaded into L1 chunk by chunk and roll with Ping-Pong double buffering. Each output tile reuses the A/scaleA resident in L1, minimizing repeated transfers. The L1 layout is: the B/scaleB ping block at the front, the resident A/scaleA in the middle, and the B/scaleB pong block pushed into the second half of L1, so that Ping-Pong reads and writes fall in different banks.

In the implementation, A/scaleA are loaded only on the first tile of the kernel, and all subsequent tiles directly reuse the resident A/scaleA.

<div align="center">
  <img src="figures/a-fullload-flowchart.png" width="100%" alt="Full-load A pipeline" />
</div>

#### 7.3 Typical Shape

- The full-K A `baseM x K / 2 + baseM x K / 32` fits in L1, and N is large, for example `m=128, k=4096, n=81920`.

#### 7.4 Example Case and Pipeline Analysis

Use the msprof tool to collect performance data of the non-full-load and full-load strategies for Shape `[128, 4096, 81920]`. The table below compares the two strategies under the same **`scaleKL1=KL1=256`** slicing (time in us).

| Strategy | Task time | MTE2 time | Memory ratio |
|----------|-----------|-----------|--------------|
| Non-full-load | 189.1 | 182.7 | 0.97 |
| Full load | 177.0 | 170.7 | 0.97 |

With full load, both Task and MTE2 times are lower than with non-full-load, and the memory ratio is the same. The following estimates the **MTE2 equivalent transfer bandwidth** (bytes/cycle) of the two strategies.

**Time-to-cycle conversion**: on the chip, **1 us = 1650 cycles**.

The per-core **B** and **scaleB** transfer volume of the whole problem (independent of the A repetition count) is

`baseM=128, baseN=512, baseK=128, K=4096, blockNum=32, N=81920`:

- `Bytes_B = N x K x (1/2) / blockNum = 81920 x 4096 x 0.5 / 32 = 5242880 B`
- `Bytes_scaleB = (N / blockNum) x (K / 32) x 1 = (81920 / 32) x (4096 / 32) = 327680 B`

With non-full-load, the left matrix advances along **N** chunk by chunk. The number of **chunks** a core processes along **N** (that is, the number of times **A / scaleA must be reloaded over the full K**) is

`T = N / (blockNum x baseN) = 81920 / (32 x 512) = 5`

**Non-full-load**: A and scaleA are loaded together with every **N** chunk, so

- `Bytes_A = T x baseM x K x (1/2) = 5 x 128 x 4096 x 0.5 = 1310720 B`
- `Bytes_scaleA = T x baseM x K x (1/32) = 5 x 128 x 4096 / 32 = 81920 B`
- `Bytes_total = 5242880 + 327680 + 1310720 + 81920 = 6963200 B`
- `v_MTE2 = 6963200 / (182.7 x 1650) ~= 23.10 B/cycle`

**Full load**: A and scaleA stay resident in L1 and are **transferred only once**, so

- `Bytes_A = baseM x K x (1/2) = 128 x 4096 x 0.5 = 262144 B`
- `Bytes_scaleA = baseM x K x (1/32) = 128 x 4096 / 32 = 16384 B`
- `Bytes_total = 5242880 + 327680 + 262144 + 16384 = 5849088 B`
- `v_MTE2 = 5849088 / (170.7 x 1650) ~= 20.77 B/cycle`

The **transfer speeds** of non-full-load and full load are of the same order. By removing the repeated A and scaleA transfers, full load achieves a **shorter MTE2 time** and **better end-to-end performance** with a **smaller total transfer volume**.

#### 7.5 Code Index

- **Sample code**: [scenario7_fullload.h](steps/scenario7_fullload.h)

---

## Build and Run

Run the following steps in the sample root directory.

> **Note**: this sample requires `ml_dtypes>=0.2.0` and `en_dtypes>=0.0.4` (validated with `ml_dtypes 0.5.4` and `en_dtypes 0.0.4`):

```bash
python3 -m pip install "ml_dtypes>=0.2.0" "en_dtypes>=0.0.4"
```

### Environment Setup

Configure the environment according to the CANN toolkit installation.

```bash
source ${install_path}/cann/set_env.sh
```

### Running the Sample

Run the following commands in the sample directory, with `SCENARIO_NUM` in 0-7:

```bash
SCENARIO_NUM=3
mkdir -p build && cd build;  # create and enter the build directory
cmake .. -DSCENARIO_NUM=$SCENARIO_NUM -DCMAKE_ASC_RUN_MODE=npu -DCMAKE_ASC_ARCHITECTURES=dav-3510; make -j;
python3 ../scripts/gen_data.py
./demo
python3 ../scripts/verify_result.py ./output/output.bin ./output/golden.bin
```

For NPU simulation mode, use `-DCMAKE_ASC_RUN_MODE=sim`:

```bash
cmake .. -DSCENARIO_NUM=$SCENARIO_NUM -DCMAKE_ASC_RUN_MODE=npu -DCMAKE_ASC_ARCHITECTURES=dav-3510; make -j; # NPU mode
cmake .. -DSCENARIO_NUM=$SCENARIO_NUM -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510; make -j; # NPU simulation mode
```

Build options:

| Option | Values | Description |
|------|--------|------|
| `CMAKE_ASC_RUN_MODE` | `npu` / `sim` | run mode: on-device or simulation |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | target SoC architecture |
| `SCENARIO_NUM` | `0`-`7` | tutorial scenario: 0 baseline, 1 double buffer, 2 SWAT, 3 tail balancing, 4 UnitFlag, 5 bank conflict, 6 scale coalescing, 7 full-load A |

> **Note**: reconfigure CMake when switching `CMAKE_ASC_RUN_MODE`, `CMAKE_ASC_ARCHITECTURES` or `SCENARIO_NUM`; when changing the run mode or architecture, remove `CMakeCache.txt` first.

A successful accuracy check prints:

```bash
test pass!
```

### NPU Performance Analysis

#### msOpProf Tool

msOpProf is a single-operator performance analysis tool with two modes: msopprof and msopprof simulator. It helps locate memory, kernel-code and instruction issues of an operator and supports full operator tuning. It collects and parses performance data for both on-device and simulation runs, and for both an executable file and an operator binary (.o) file.

- **On-device performance collection**: on-device collection directly measures the operator running time on the Ascend AI processor. It is suited to quickly locating operator performance issues in a board environment.

    Run operator tuning with msopprof on the executable demo:

    ```text
    msopprof ./demo
    ```

    - **Performance data description**: after the command completes, a folder named `OPPROF_{timestamp}_XXX` is generated in the default directory. The folder structure is as follows:

      ```bash
      +--dump                       # raw performance data, can be ignored
      +--ArithmeticUtilization.csv  # cycle ratio of cube/vector instructions
      +--L2Cache.csv                # L2 cache hit ratio; affects MTE2
      +--Memory.csv                 # UB, L1 and main-memory read/write bandwidth
      +--MemoryL0.csv               # L0A, L0B and L0C read/write bandwidth
      +--MemoryUB.csv               # Vector/Scalar-to-UB read/write bandwidth
      +--OpBasicInfo.csv            # basic operator information
      +--PipeUtilization.csv        # time and ratio of compute and transfer units
      +--ResourceConflictRatio.csv  # ratio of UB bank-group/bank-conflict/resource conflicts
      +--visualize_data.bin         # file for MindStudio Insight
      ```

View the detailed performance analysis result:

```bash
cat ./OPPROF_*/PipeUtilization.csv
```
