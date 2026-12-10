# FlashAttention Example

## Overview

This example implements BF16 causal FlashAttention using the Ascend C C API. Q, K, V and O use contiguous `[B,N,S,128]` layout, where B is the batch count, N is the attention-head count, S is the sequence length and 128 is the head dimension. B, N and S are configurable at runtime. Cube and Vector cores cooperate on tiled computation without storing a complete attention matrix in Global Memory (GM).

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

This sample uses the `dav-3510` architecture and supports only NPU and NPU simulation modes.

## Directory Structure

```text
attention
├── CMakeLists.txt                   # Build configuration
├── flash_attention.asc             # Helpers, AIC/AIV computation and host entry
├── tiling.h                        # Shared types, scheduling and SRAM layout
├── README.md
└── README_en.md
```

## Example Description

This example computes multi-head self-attention. Q, K and V are queries, keys and values, with the same batch count B, head count N and sequence length S. The head dimension is fixed at 128. A Q row contains the 128 query components for one sequence position. Each Q row attends only to its own and earlier positions within the same batch and head. The example returns O only, not attention weights or Softmax statistics.

Inputs and outputs are BF16. Matrix accumulation, Softmax states and output accumulation use FP32. The default scale is `1/sqrt(128)`; other nonzero finite FP32 values, including negative values, are supported. S need not be a multiple of 128: incomplete tiles are padded on chip and processed using valid row/column counts, without host-side Q/K/V padding. B, N and S must be positive, with `B*N*S≤131072`. Unequal Q/K/V head counts (GQA/MQA), unequal Q/K sequence lengths, noncausal attention, additional attention masks, positional encoding, paged attention, quantization, Dropout and backward computation are not supported.

For each batch and head:

$$
s_{i,j}=scale\cdot\sum_{d=0}^{127}Q_{i,d}K_{j,d},\qquad
p_{i,j}=\frac{\exp(s_{i,j})}{\sum_{k=0}^{i}\exp(s_{i,k})}\quad(0\leq j\leq i)
$$

$$
O_{i,d}=\sum_{j=0}^{i}p_{i,j}V_{j,d}
$$

Computation processes 128 Q rows and 128 K/V rows per tile, updating Softmax and output without materializing the full `S×S` matrix. Exponential values for each tile are converted to BF16 before the second matrix multiplication, while denominators accumulate FP32 exponential values. Final FP32 division is followed by BF16 conversion, so results are not guaranteed to be bitwise identical to a single high-precision evaluation.

**Table 1** Input and output specifications

| Data | Direction | Type | Default shape | Description |
| --- | --- | --- | --- | --- |
| Q/K/V | Input | BF16 | `[1,2,257,128]` | Deterministic host-generated data, rounded to BF16 before upload. |
| O | Output | BF16 | `[1,2,257,128]` | Same shape, tightly packed BNSD. |
| scale | Parameter | FP32 | Scalar | Nonzero and finite; defaults to `1/sqrt(128)`. |
| Reference | Verification | double | Matches O | Causal Softmax using actual BF16 inputs; not used by the kernel. |

### Computation Flow and Terminology

Each Cube core (AIC) cooperates with two Vector cores (AIVs). One task processes 128 Q rows, reading the visible K/V data in tiles of up to 128 rows:

1. The Cube core computes `Q*Kᵀ`; the Vector cores multiply the resulting scores by scale.
2. The Vector cores update the Softmax maxima and exponential sums and generate BF16 exponential values, named P in the code. P has not been divided by the Softmax denominator and is not the normalized weight p in the formula.
3. The Cube core computes `P*V`; the Vector cores accumulate the result for the current Q tile.
4. After all visible K/V tiles, the Vector cores divide the accumulated output by the Softmax denominator, convert to BF16 and write to Global Memory (GM).

L1, L0A, L0B and L0C Buffers serve matrix computation. Unified Buffer (UB) holds intermediate data for vector computation. A Vector Function (VF) performs vector computation on registers. The storage, double-buffering and synchronization terminology follows the Ascend C documentation; see [Memory Hierarchy (Chinese)](../../../../docs/en/guide/programming_guide/programming_model/ai_core_simd_programming/c_pointer_programming/c_programming_overview.md#memory-hierarchy) and [Mutex-Based Multi-Pipeline Synchronization (Chinese)](../../../../docs/en/guide/programming_guide/advanced_programming/advanced_kernel_programming/intra_core_sync/mutex_multi_pipeline_sync.md).

### Multicore Scheduling and Cube/Vector Responsibilities

**Each task computes the complete output for one Q tile.** Q tile height is `br=128`; K/V tile height is `bc=128`. Each batch/head contains `tr=ceil(S/128)` Q tiles, giving `T=B*N*tr` tasks. A requested core count of zero, or no count, uses available hardware Cube cores. Explicit counts cannot exceed hardware. The example uses `C=min(T,requested-or-hardware-count)` Cube cores, without idle cores. The kernel uses `__mix__(1,2)` to associate each Cube core with two Vector cores. Task distribution below is indexed by Cube core.

Cube core k and its two cooperating Vector cores process tasks `k,k+C,k+2C,...`, rather than one contiguous interval. Tasks flatten batch/head first, then Q tiles:

```cpp
const uint32_t batchHeadIdx = taskId / data.tr;
const uint32_t tileIdx = taskId % data.tr;
const uint32_t kvTileCount = GetKvTileCount<CAUSAL_MASK>(data, tileIdx);
```

Here `batchHeadIdx=b*N+n`; the Q/O element offset is `((b*N+n)*S+tileIdx*128)*128`. Zero-based Q tile q visits K/V tiles `0..q`, or `q+1` tiles. Later entire tiles correspond to future positions and are skipped. Later Q tiles require more work, so cyclic distribution assigns earlier and later Q tiles to different Cube cores to reduce imbalance, without guaranteeing identical execution times for every shape.

For default `[1,2,257,128]`, each head has three Q tiles, giving six tasks. With two Cube cores, core 0 handles tasks 0/2/4: head 0 Q tiles 0/2 and head 1 Q tile 1. Core 1 handles tasks 1/3/5. Each processes six K/V tiles. The final sequence tile has one valid Q row. Fixed-size matrix multiplication still runs, but only the first Vector core writes one output row; the second writes no invalid rows.

**Each Vector core handles 64 Q rows.** After `Q*Kᵀ`, the Cube core transfers matrix results through the FIX pipeline into the two Vector cores' UBs, splitting the 128 Q rows into two sets of 64. The 64 elements of an FP32 vector register represent these 64 Q rows. Iterating over K rows updates all 64 maxima and exponential sums together, rather than reducing within a vector separately for each Q row. Both Vector cores write P to L1 for the Cube core's `P*V` computation. Results return using the same 64-row split. Each Vector core maintains its own output, without combining results from tasks assigned to other Cube cores.

### On-Chip Storage and UB Layout

Each buffer is a fixed-size memory region. Double buffering allocates two regions for the same data type and alternates between them for transfer and computation. Data needed by later stages uses more regions, reused cyclically. Buffer counts describe allocated storage, not iteration counts. Increasing S adds tasks and K/V tiles, not larger per-core buffers. `tiling.h` computes addresses; host checks capacities before launch.

**Table 2** Matrix storage per Cube core

| Memory | Regions and buffer counts | Usage | Purpose |
| --- | --- | --- | --- |
| L1 | P: five buffers, 160 KiB; K: double buffer, 64 KiB; Q: double buffer, 64 KiB; V: five buffers, 160 KiB | 448 KiB | Load Q once; retain P/V until the corresponding second matrix multiplication has read them. |
| L0A | Double buffer | 64 KiB | Left operands for both matrix multiplications. |
| L0B | Double buffer | 64 KiB | Right operands for both matrix multiplications. |
| L0C | Four buffers | 256 KiB | Interleaved FP32 results of `Q*Kᵀ` and `P*V`, transferred through FIX. |

L1 orders P/K/Q/V at offsets 0/160/224/288 KiB. L0A/L0B select buffers using the matrix-operation counter modulo two; L0C uses that counter modulo four. The K/V tile index cannot replace this counter: each tile involves two matrix multiplications, and the two kinds of operation interleave.

The MTE2 data-transfer pipeline loads Q/K/V from GM to L1 while converting contiguous ND data to the NZ fractal format required by matrix computation. Incomplete 128-row tiles are zero-filled in L1. Q is loaded once per task and reused across all K/V tiles. K uses double buffering; V uses five buffers to remain available until its `P*V` operation reads it. L1-to-L0 transfers use transpose interfaces as required, avoiding separate transposed copies in GM and their extra transfers/storage.

**Table 3** UB layout per Vector core (region names match code variables)

| Region | Byte offset | Capacity | Purpose |
| --- | --- | --- | --- |
| S, double buffer | 0 | 65536 bytes | `128×64` FP32 scores per buffer; scores for 64 Q rows sharing one K row are contiguous. S here names a score buffer, not sequence length. |
| deltaO, double buffer | 65536 | 65536 bytes | `64×128` FP32 values per buffer, holding the current tile's `P*V` result. |
| OAcc, double buffer | 131072 | 65536 bytes | `64×128` FP32 values per buffer, accumulating processed tiles and reused for final BF16 output. |
| PWork, double buffer | 196608 | 33024 bytes | Space for `64×129` BF16 values per buffer, including format-conversion padding. |
| m | 229632 | 256 bytes | One FP32 maximum per Q row. |
| l | 229888 | 256 bytes | One FP32 Softmax denominator per Q row. |
| alpha, five buffers | 230144 | 1280 bytes | 64 FP32 scaling coefficients per K/V tile, retained until its output update completes. |

Total UB usage per Vector core is 231424 bytes, or 226 KiB. m/l store one state per Q row, not one per output component. Resource requirements are at least 512 KiB L1, 64 KiB L0A, 64 KiB L0B, 256 KiB L0C and 248 KiB UB. Host queries L1/UB; L0 layouts are checked against target architecture capacities. No GM workspace is allocated beyond Q/K/V/O.

### Incremental Softmax and Numerical Stability

**Update previous results whenever another K/V tile arrives.** This tile-by-tile approach is also called online Softmax. For valid scores s in a new K tile, each Q row maintains three states: the maximum m across processed scores, exponential sum l and output accumulator A before division (OAcc in the code):

$$
m'=\max(m,\max_j s_j),\quad \alpha=\exp(m-m'),\quad
E_j=\exp(s_j-m')
$$

$$
l'=\alpha l+\sum_j E_j,\qquad
A'=\alpha A+\operatorname{BF16}(E)V,\qquad O=A/l
$$

The first tile initializes states without reading old m/l/A. Later tiles scale the previous denominator and output by alpha before adding the new results. This preserves previous work even when a new tile introduces larger scores. Subtracting the current maximum avoids evaluating the exponential function at large positive inputs. `asc_madd` performs denominator/output multiply-add updates; output updates process two Q rows at a time to reuse control and loads. This reduces GM intermediate traffic and storage, not attention arithmetic to linear complexity.

**Process four K rows together to reduce dependencies.** Maxima and exponential sums each use four independent variables, processing four K rows per iteration and then combining results. Fewer than four remaining rows are handled separately. Templates for first/subsequent and diagonal/off-diagonal tiles are selected before entering the vector function, avoiding repeated decisions inside vector computation. Only diagonal tiles, where Q and K share the same sequence tile, need elementwise future-position checks. Earlier complete tiles do not. The last K tile processes `validBc` rows and clears remaining P positions.

Diagonal Q/K tiles have the same origin and both contain 128 rows, so the mask compares tile-local indices: `subAivIdx*64+lane` for Q and `keyRow` for K. Their common global tile offset cancels; adding `qTileIdx*128` only to the Q index would be incorrect.

### Pipeline Parallelism and Buffer Reuse

**Continue processing earlier results while computing later tiles.** A Q tile usually visits multiple K/V tiles. To reduce Cube-core waiting for Vector cores, the implementation interleaves matrix computation, vector computation and data transfers from different tiles rather than finishing every stage of one tile before starting the next.

In terms of the code's loop counter `epoch`, K/V tile j computes `Q*Kᵀ` at Cube iteration j and `P*V` at iteration `j+4`. Vector iterations `j+1` and `j+5` prepare Softmax/P and accumulate `P*V`, respectively. These numbers are positions in each side's loop, not fixed hardware-clock intervals. Synchronization interfaces enforce actual access order. Five extra iterations complete outstanding computations and transfers for the last tiles.

P/V/alpha must remain available for later steps, so each uses five buffers. S/deltaO/PWork use double buffering; L0C uses four buffers. `Slot` in the following code is the selected buffer index. For example, five buffers are reused in order 0, 1, 2, 3, 4, 0:

```cpp
const uint32_t cvPipelineSlot = kvTile % CV_PIPELINE_SLOT_NUM;
const uint32_t sSlot = kvTile % DB_SLOT_NUM;
const uint32_t l0cSlot = mmadOpIdx % L0C_QUEUE_DEPTH;
```

With more than five K/V tiles, the sixth reuses the first tile's buffer, after confirming its old data has been read. Short sequences and single-tile cases follow the same process, but have less work to overlap during startup and completion; equal benefits across all shapes are not assumed.

**Intra-core synchronization orders pipelines; inter-core synchronization announces data availability.** Within a core, `asc_lock` and `asc_unlock` coordinate transfer and compute pipelines, ensuring writes complete before reads and reads complete before overwrites. Between cores, notifications and waits convey “data written” and “buffer read.” For S/deltaO, the Cube core cannot overwrite a buffer until both Vector cores have read it. For P, notification must follow completion of UB-to-L1 transfer, not just completion of the vector function that generated P:

```cpp
CopyPWorkToL1(pSliceL1Local, pWorkSlotUBLocal, halfBr, bc);
asc_unlock(PIPE_MTE3, pWorkMutexId);
SetAivToAic<PIPE_MTE3>(SlotFlagId(FLAG_P_READY_BASE, cvPipelineSlot));
```

MTE3 is the data-transfer pipeline performing this UB-to-L1 transfer. On hardware, `asc_sync_block_arrive` and `asc_sync_block_wait` synchronize one Cube core with both Vector cores; the simulation path also explicitly covers both Vector cores. Q/OAcc double buffers alternate across tasks, allowing previous output transfer to overlap later computation. `asc_init` initializes kernel state and `asc_sync` completes final work. Builds use `-O3` and `--cce-auto-sync=off`, with explicit intra-core/inter-core synchronization in the code. Removing synchronization alone is not an optimization.

### Combining Format Conversion and Reusing Output Storage

**Prepare BF16 data and NZ layout while computing exponential values.** In the second pass after finding maxima, one vector function computes exponential values, converts them to BF16, gathers valid 16-bit values into the lower register half and stores at specified intervals. It does not first create contiguous P and then run a separate transpose. Each set of 16 Q rows uses 128 data blocks of 32 bytes plus one padding block. Thus each PWork buffer occupies `4×129×32=16512` bytes, holding `64×129` BF16 values. UB-to-L1 transfer skips padding to produce the NZ layout required by matrix computation. Key operations are:

```cpp
asc_exp_sub(exp0, s0, max0, all);
asc_float2bfloat16_rna_sat(bf16_0, exp0, all, ASC_POSITION_EVEN);
asc_pack_to_low(
    reinterpret_cast<vector_uint16_t&>(packed0), reinterpret_cast<vector_uint32_t&>(bf16_0));
asc_storealign_postupdate(pDstAddr, packed0, groupStrideBlocks, 1, b16HalfMask);
```

**Overwrite FP32 accumulators once they are no longer needed.** After all K/V tiles, one vector function separates two interleaved groups loaded from OAcc, divides by each row's denominator l, then converts and combines BF16 output. BF16 occupies half the FP32 storage, so results reuse the first half of the current OAcc buffer without another output UB allocation. Only valid Q rows are converted and transferred, protecting sequence tails.

## Build and Run

Configure CANN:

```bash
source ${install_path}/cann/set_env.sh
```

> **Note:** `${install_path}` is typically `/usr/local/Ascend` for root or `${HOME}/Ascend` otherwise.

From the example directory, without separate data generation or verification scripts:

```bash
mkdir -p build && cd build
cmake ..
make -j
./demo
```

The default `[1,2,257,128]` input is generated and fully verified by host. Runtime shapes require no rebuild:

```bash
./demo 1,2,257,128 2
./demo 1,3,769,128 1
./demo 1,2,769,128 1 4
./demo 1,2,513,128 1 0 -0.25
./demo --sampled 2,64,1024,128
```

From the build directory, run the causal-mask regression covering 128-row tile boundaries, both Vector cores, multiple heads and pipeline-buffer reuse. Every output is checked against the independent host reference:

```bash
bash ../tests/causal_mask_test.sh ./demo
```

Arguments are `[--sampled] [B,N,S,128 [cores [pattern [scale]]]]`. Zero/omitted cores selects automatically. Pattern controls host input generation, not the kernel algorithm: 0 is deterministic trigonometric data, 1 amplifies Q/K, 2 is all zero, 3 has zero Q/K and nonzero V, and 4 increases scores across K tiles.

Without `--sampled`, every output is compared with a double reference using actual BF16 inputs, requiring `abs(actual-reference)≤0.003+0.008*abs(reference)`. Sampling still computes the entire output, checks every value is finite and both 128-byte GM sentinels are intact, but computes references only for selected query rows around tile boundaries, the sequence midpoint and the last row. It suits larger inputs and is not full numerical verification. Set `FLASH_ATTENTION_DUMP_PATH=/tmp/output.bin` to export raw BF16 output without sentinels.

### Build Options and Simulation

| Option | Values | Description |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | Supported NPU architecture. |
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU execution or simulation; CPU debugging is not supported. |

From the sample root, configure and run simulation in a separate directory:

```bash
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim
cmake --build build/sim --parallel
./build/sim/demo 1,1,17,128 1
```

Simulation builds define `SIM_COMPATIBLE` to select paired AIC/AIV synchronization. Device 0 is used in both modes. Optimization descriptions explain the implementation; they do not provide measured speedups, and simulation timing is not a hardware performance measurement.
