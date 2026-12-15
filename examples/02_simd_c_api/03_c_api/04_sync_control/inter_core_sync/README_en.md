# Inter-Core Synchronization Example

## Overview

This example introduces inter-core synchronization modes 0, 1, 2, and 4 through pure Vector computation and Cube-Vector fused computation. Mode 4 is supported only on Ascend 950PR&950DT products. The modes use these API pairs:

- Mode 0: [`asc_sync_inter_arrive`](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_inter_arrive.md) and [`asc_sync_inter_wait`](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_inter_wait.md).
- Mode 1: [`asc_sync_subblock_arrive`](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_subblock_arrive.md) and [`asc_sync_subblock_wait`](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_subblock_wait.md).
- Mode 2: [`asc_sync_block_arrive`](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_block_arrive.md) and [`asc_sync_block_wait`](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_block_wait.md).
- Mode 4: [`asc_sync_intra_arrive`](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_intra_arrive.md) and [`asc_sync_intra_wait`](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_intra_wait.md).

<p align="center">
  <img src="figures/sync_control_mode_diagram.png" width="100%">
</p>
<p align="center">
Figure 1: Synchronization modes
</p>

| Synchronization mode | Description |
| --- | --- |
| Mode 0 (inter) | All AICs complete their specified pipeline operations and call `asc_sync_inter_arrive` before subsequent instructions on the pipeline selected by `asc_sync_inter_wait` execute. |
| Mode 0 (inter) | All AIVs complete their specified pipeline operations and call `asc_sync_inter_arrive` before subsequent instructions on the pipeline selected by `asc_sync_inter_wait` execute. |
| Mode 1 (subblock) | Both AIVs in one AI Core complete their specified pipeline operations and call `asc_sync_subblock_arrive` before the paired waits release their selected pipelines. |
| Mode 2 (block) | After an AIC completes its specified pipeline operations and calls `asc_sync_block_arrive`, both local AIVs can proceed past their waits. |
| Mode 2 (block) | After both local AIVs complete their specified pipeline operations and call `asc_sync_block_arrive`, the AIC can proceed past its wait. |
| Mode 4 (intra) | Within one AI Core, an AIC synchronizes with a selected AIV. Different flag-ID mappings pair the AIC with AIV0 or AIV1. |

## Supported Products and CANN Versions

| Product | CANN Version |
| --- | --- |
| Ascend 950PR&950DT products | > CANN 9.3.0 |

## Directory Structure

```text
├── inter_core_sync
│   ├── scripts
│   │   ├── gen_data.py              // Input and Golden data generator
│   │   └── verify_result.py         // Output and Golden data verifier
│   ├── CMakeLists.txt                        // Build configuration
│   ├── data_utils.h                          // Data read/write functions
│   ├── figures                                // Synchronization mode diagram
│   ├── inter_core_sync.asc                   // Example implementation and host invocation
│   ├── inter_core_sync.h                     // Device helpers and kernel
│   ├── README.md                             // Chinese example documentation
│   └── README_en.md                          // English example documentation
```

## Example Description

| SCENARIO_NUM | Scenario | Synchronization modes |
| --- | --- | --- |
| 0 | Pure Vector computation (16 AIVs) | Mode 0 (all-AIV synchronization, inter) |
| 1 | Pure Vector computation (2 AIVs) | Mode 1 (subblock) |
| 2 | Cube-Vector fused computation | Mode 2 (AIC waits for AIVs and AIVs wait for AIC, block), mode 0 (all-AIC synchronization, inter) |
| 3 | Cube-Vector fused computation | Mode 4 (AIC synchronizes independently with AIV0 and AIV1, intra) |

The `SCENARIO_NUM` parameter selects the execution branch:

- This example targets Ascend 950PR&950DT products and therefore requires the `dav-3510` NPU architecture.
- Scenario 3 uses mode 4 and launches one AI Core.

### Computation Formula and Example Specifications

#### `SCENARIO_NUM=0` (Pure Vector Computation Scenario, Mode 0)

- Computation formula:
  $$
  z = \sum_{i=0}^{15} (x \times i)
  $$

  - `x` is the input vector, all ones.
  - `i` is the `aiv_index` of each AIV (range 0-15).
  - `z` is the accumulated value of computation results from all AIVs.

- Example specifications:

  <table border="1" align="center">
  <tr><td rowspan="1" align="center">Example type (OpType)</td><td colspan="4" align="center"><code>InterCoreSyncMode0</code></td></tr>
  <tr><td rowspan="2" align="center">Input</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
  <tr><td align="center">x</td><td align="center">[32]</td><td align="center">float32</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">Output</td><td align="center">z</td><td align="center">[32]</td><td align="center">float32</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">Kernel name</td><td colspan="4" align="center">inter_core_sync_custom</td></tr>
  </table>

#### `SCENARIO_NUM=1` (Pure Vector Computation Scenario, Mode 1)

- Computation formula:
  $$
  z = (x \times 2) + (x \times 3)
  $$

  - `x` is the input vector, all ones.
  - Only AIVs with `aiv_index=2` and `aiv_index=3` participate in computation.
  - `z` is the accumulated value of computation results from these two AIVs.

- Example specifications:

  <table border="1" align="center">
  <tr><td rowspan="1" align="center">Example type (OpType)</td><td colspan="4" align="center"><code>InterCoreSyncMode1</code></td></tr>
  <tr><td rowspan="2" align="center">Input</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
  <tr><td align="center">x</td><td align="center">[32]</td><td align="center">float32</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">Output</td><td align="center">z</td><td align="center">[32]</td><td align="center">float32</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">Kernel name</td><td colspan="4" align="center">inter_core_sync_custom</td></tr>
  </table>

#### `SCENARIO_NUM=2` (Cube and Vector Fused Computation Scenario)

- Computation formula:
  $$
  C = \text{LeakyRelu}(Cast(A) \times Cast(B))
  $$

  - `A` is the left matrix with shape `[M, K]` and data type `uint8`.
  - `B` is the right matrix with shape `[K, N]` and data type `uint8`.
  - First convert the data types of `A` and `B` from `uint8` to `half`.
  - Then perform matrix multiplication: `A × B`.
  - Finally perform `LeakyRelu` operation on the result.
  - `C` is the final result with shape `[M, N]` and data type `float32`.

- Example specifications:

  <table border="1" align="center">
  <tr><td rowspan="1" align="center">Example type (OpType)</td><td colspan="5" align="center"><code>InterCoreSyncMode2</code></td></tr>
  <tr><td rowspan="3" align="center">Input</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td><td align="center">isTrans</td></tr>
  <tr><td align="center">a</td><td align="center">[32, 32]</td><td align="center">uint8</td><td align="center">ND</td><td align="center">false</td></tr>
  <tr><td align="center">b</td><td align="center">[32, 64]</td><td align="center">uint8</td><td align="center">ND</td><td align="center">false</td></tr>
  <tr><td rowspan="1" align="center">Output</td><td align="center">c</td><td align="center">[32, 64]</td><td align="center">float32</td><td align="center">ND</td><td align="center">-</td></tr>
  <tr><td rowspan="1" align="center">Kernel name</td><td colspan="5" align="center">inter_core_sync_custom</td></tr>
  </table>

#### `SCENARIO_NUM=3` (Cube-Vector Fused Computation, Mode 4)

The mathematical operation and input/output specifications match scenario 2, but the computation is organized differently:

- Scenario 2 partitions K across multiple AICs and atomically accumulates their partial matrix products in GM.
- Scenario 3 launches one AI Core whose AIC computes the full K dimension. It needs neither all-AIC mode-0 synchronization nor atomic accumulation of partial results from multiple AICs. AIV0 and AIV1 convert A and B, respectively, and notify the AIC independently through `asc_sync_intra_arrive`. `asc_copy_l0c2gm` transfers the result to GM; the two AIVs read their respective halves into UB, apply `LeakyRelu`, and write back their output regions.

Mode 4 maps AIV1 flag IDs to the AIC as follows:

- AIV1 IDs 0-15 correspond to AIC IDs 16-31.
- AIC IDs 16-31 correspond to AIV1 IDs 0-15.

See the [`asc_sync_intra_arrive` parameters](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_intra_arrive.md#parameters) for the mapping rules.

## Example Implementation

### 1. Cube and Vector Fused Computation Scenario

#### 1.1 Overall Logic

This example demonstrates Cube-Vector fused computation configured with `__mix__(1, 2)`. Each AI Core contains one AIC and two AIVs. Scenario 2 uses `NUM_BLOCKS = 8`, corresponding to eight AICs and 16 AIVs. Scenario 3 launches one AI Core.

The computation has three main phases: precision conversion, tiled matrix multiplication with atomic accumulation, and `LeakyRelu` followed by result write-back.

#### 1.2 Precision Conversion Phase (Mode 2, AIC Waits for AIV Within a Single AI Core)

Because the A and B matrices in GM use `uint8`, but the `mmad` instruction requires a different input type, AIVs first convert the data to `half` before the AICs perform block matrix multiplication. Within each AI Core, the AIC waits until both AIVs have completed the conversion.
The A matrix is divided into eight parts along the K axis. AIVs with even `aiv_index` convert A, while AIVs with odd `aiv_index` convert B. Thus, this phase uses inter-core synchronization mode 2.
The code segment corresponding to the above description is as follows:

The `ConvertInput` helper is implemented as follows:

```c
__aicore__ inline void ConvertInput(
    __gm__ uint8_t* input_gm, __gm__ half* output_gm, uint32_t element_count,
    __ubuf__ uint8_t* input_local, __ubuf__ half* cast_local)
{
    // A full-register load reads 256 bytes, so initialize the tail padding first to avoid reading uninitialized data.
    asc_vf_call<initialize_ub_bytes>(input_local, B_BLOCKS_LENGTH);
    asc_sync_notify(PIPE_V, PIPE_MTE2, EVENT_ID2);
    asc_sync_wait(PIPE_V, PIPE_MTE2, EVENT_ID2);
    asc_copy_gm2ub_align(input_local, input_gm, element_count * sizeof(uint8_t));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    // Each load reads 256 uint8_t elements. Round up the conversion count to cover the tail block.
    // Each iteration converts even and odd positions separately, then interleaves them into contiguous half elements.
    const uint16_t repeat_time = static_cast<uint16_t>((element_count + 255U) / 256U);
    asc_vf_call<convert_u8_to_half>(cast_local, input_local, element_count, repeat_time);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(output_gm, cast_local, element_count * sizeof(half));
}
```

The corresponding call is:

```c
__ubuf__ uint8_t input_local[B_BLOCKS_LENGTH];
__ubuf__ half cast_local[B_BLOCKS_LENGTH];
__ubuf__ float result_local[C_AIV_BLOCKS_LENGTH];
const uint32_t block = static_cast<uint32_t>(block_idx);
if (asc_get_sub_block_id() == 0U) {
    ConvertInput(a + block * A_BLOCKS_LENGTH, a_half + block * A_BLOCKS_LENGTH,
        A_BLOCKS_LENGTH, input_local, cast_local);
} else {
    ConvertInput(b + block * B_BLOCKS_LENGTH, b_half + block * B_BLOCKS_LENGTH,
        B_BLOCKS_LENGTH, input_local, cast_local);
}
asc_sync_block_arrive(PIPE_MTE3, SYNC_AIV_AIC_FLAG);
```

#### 1.3 Block Matrix Multiplication and Atomic Accumulation Phase (Mode 0, All AIC Core Synchronization)

After each AIC computes its matrix block, it enables atomic accumulation and writes the result to the same GM region. This accumulates partial products from eight AICs into the complete C matrix. Before using C, the kernel waits for all eight AICs to finish computing and transfer their results to GM with `asc_copy_l0c2gm`. Therefore, this phase uses inter-core synchronization mode 0 (all-AIC synchronization). The corresponding code is:
$$
C = \sum_{i=1}^{8} A_i \cdot B_i
$$

```c
__cc__ float c_local[C0_SIZE];
asc_sync_block_wait(PIPE_MTE2, SYNC_AIV_AIC_FLAG);
ComputeMatrices(a_half, b_half, c_local);
asc_set_atomic_add_float();
CopyMatrixResult(c, c_local);
asc_disable_dma_atomic();
// Mode 0 synchronizes all AICs on the FIX pipeline, then mode 2 notifies their respective AIVs.
asc_sync_inter_arrive(PIPE_FIX, SYNC_AIC_FLAG);
asc_sync_inter_wait(PIPE_FIX, SYNC_AIC_FLAG);
asc_sync_block_arrive(PIPE_FIX, SYNC_AIC_AIV_FLAG);
asc_sync_pipe(PIPE_ALL);
```

#### 1.4 LeakyRelu and Result Write-Back Phase (Mode 2, 2 AIVs Wait for AIC)

Within each AI Core, 2 AIVs need to wait for AIC to complete block matrix multiplication and atomic accumulation operations before performing `LeakyRelu` operation on C matrix blocks.
Specifically, the accumulated C matrix is split into 16 parts along the M axis, assigned to 16 AIVs for `LeakyRelu` computation respectively. Based on the above description, inter-core synchronization mode 2 (2 AIVs wait for one AIC within a single AI Core) is required. The code segment corresponding to the above description is as follows:

The `PostProcess` helper is implemented as follows:

```c
__aicore__ inline void PostProcess(__gm__ float* c, __ubuf__ float* result_local, uint32_t result_offset)
{
    asc_copy_gm2ub_align(result_local, c + result_offset, C_AIV_BLOCKS_LENGTH * sizeof(float));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID1);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID1);
    asc_vf_call<leakyrelu_float>(result_local, result_local, C_AIV_BLOCKS_LENGTH);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID1);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID1);
    asc_copy_ub2gm_align(c + result_offset, result_local, C_AIV_BLOCKS_LENGTH * sizeof(float));
}
```

The corresponding call is:

```c
asc_sync_block_wait(PIPE_MTE2, SYNC_AIC_AIV_FLAG);
const uint32_t aiv_index = static_cast<uint32_t>(block_idx) * 2U + asc_get_sub_block_id();
PostProcess(c, result_local, aiv_index * C_AIV_BLOCKS_LENGTH);
```

#### 1.5 Synchronization Between an AIC and a Selected AIV in the Same AI Core (Mode 4)

Scenario 3 sets `FUSED_NUM_BLOCKS` to 1, so `AIC_K` covers the entire K dimension. One AIC produces the same complete matrix product that scenario 2 obtains by accumulating partial results. `CopyMatrixResult` writes the product to GM before the AIC separately notifies AIV0 and AIV1 within the same AI Core. Each AIV processes half of the output with `LeakyRelu`. Separate flag IDs demonstrate synchronization between the AIC and a selected AIV in the same AI Core.

```c
// AIV0 and AIV1 notify the AIC when their inputs are ready, then wait for their respective outputs.
asc_sync_intra_arrive(PIPE_MTE3, SYNC_MODE4_INPUT_FLAG);
asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_OUTPUT_FLAG);

// AIV1 uses the base flagId to notify the AIC; the paired AIC wait uses the base flagId plus 16.
asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_INPUT_FLAG);
asc_sync_intra_wait(PIPE_MTE2, SYNC_MODE4_INPUT_FLAG + SYNC_MODE4_AIV1_OFFSET);
ComputeMatrices(a_half, b_half, c_local);
CopyMatrixResult(c, c_local);
asc_sync_intra_arrive(PIPE_FIX, SYNC_MODE4_OUTPUT_FLAG);
asc_sync_intra_arrive(PIPE_FIX, SYNC_MODE4_OUTPUT_FLAG + SYNC_MODE4_AIV1_OFFSET);
```

### 2. Pure Vector Computation Scenario

#### 2.1 Comparison of Mode 0 and Mode 1

The example sets `NUM_BLOCKS` to 8, with an AIC:AIV ratio of 1:2 in each AI Core. It launches eight AICs and sixteen AIVs. The global AIV index `aiv_index = block_idx * 2 + asc_get_sub_block_id()` ranges from 0 to 15.

Modes 0 and 1 perform nearly identical computations and differ only in the participating AIVs: all sixteen AIVs participate in mode 0; only the two AIVs in the second AI Core (`aiv_index=2` and `aiv_index=3`) participate in mode 1. The following section details mode 0 without repeating the same flow for mode 1.

#### 2.2 Overall Logic of Mode 0

The GM used in this example is divided into 2 blocks: one for storing input data (`a`) and one for storing the accumulated results from all AIVs (`b`).
The overall logic of mode 0 is divided into the following steps:
1. Each AIV transfers all-ones data from `a` to UB, which is a `PIPE_MTE2` pipeline operation.

2. Each AIV performs vector computation on the data in UB: multiply by the `aiv_index` corresponding to each core using the `asc_mul_scalar` instruction, which is a `PIPE_V` pipeline operation.

3. Step 3 corresponds to the following code snippet. `b` is used to store the accumulated results after all 16 AIVs complete transfer. By calling `asc_sync_inter_arrive` and `asc_sync_inter_wait` interfaces, synchronization control is achieved: ensuring that after all 16 AIVs complete the `PIPE_MTE3` transfer instruction, instructions after `asc_sync_inter_wait` can execute.

```c
asc_set_atomic_add_float();
asc_copy_ub2gm_align(reinterpret_cast<__gm__ float*>(b), input_local, VECTOR_LENGTH * sizeof(float));
asc_disable_dma_atomic();
// Wait for all preceding MTE3 transfers from AIVs to finish before reading the final result back on MTE2.
asc_sync_inter_arrive(PIPE_MTE3, 0);
asc_sync_inter_wait(PIPE_MTE2, 0);
```

After the above synchronization is complete, `b` already contains the accumulated value of vector computation results from 16 AIVs.
If the synchronization in the previous step is not inserted correctly, the data transferred from `b` to AIV may be the accumulated value of vector computation results from only some AIVs, resulting in inaccurate results.

```c
if (aiv_index == 0U) {
    ReadBackVector(b, result_local);
}
```
## Notes

### 3.1 Cube-Vector Fused Computation

1. A fused kernel uses `__mix__(1, 2)` and must isolate AIC and AIV code with `ASC_IS_AIC` and `ASC_IS_AIV`.
2. [`block_idx`](../../../../../docs/zh/guide/programming_guide/language_extension/simd_builtin_keywords.md#内置变量) identifies a group. Each `__mix__(1, 2)` group contains one AIC and two AIVs. With `NUM_BLOCKS=8`, group indices range from 0 to 7; the global AIV index is `block_idx * 2 + asc_get_sub_block_id()`, ranging from 0 to 15.
3. Insert intra-core synchronization according to data dependencies and call `asc_init()` to initialize global state registers.

### 3.2 Inter-Core Synchronization Constraints

1. The four pairs of inter-core synchronization APIs must be used together. See the [inter-core synchronization API documentation](../../../../../docs/en/api/SIMD-API/c_api/sync/inter_core_sync/inter_core_sync.md) for supported modes, kernel types, pipeline types, and flag-ID ranges.
2. Mode 4 supports only Ascend 950PR&950DT products (`dav-3510`) and requires `__mix__(1, 2)`.
3. A mode 2 kernel must use the `__mix__(1, 1)` or `__mix__(1, 2)` function execution space qualifier.
4. The arrival pipeline selects preceding operations that must finish; the wait pipeline selects subsequent operations to block. They need not be identical. Input conversion arrives on MTE3 and waits before MTE2 reads; all-AIC synchronization arrives and waits on FIX.
5. In mode 4, AIV1 and the AIC in the same AI Core use different `flagId` values when synchronizing. AIV1 sends a notification with the base ID (0-15), and the paired AIC wait uses that ID plus `SYNC_MODE4_AIV1_OFFSET` (16). For synchronization in the opposite direction, the AIC notification uses the offset ID (16-31), and the paired AIV1 wait uses the corresponding base ID (0-15).

### 3.3 Pure Vector Computation

1. Kernels using inter-core synchronization cannot use `__vector__`, even for pure Vector computation. This example uses `__mix__(1, 2)` and guards pure Vector code with `ASC_IS_AIV` so only AIVs participate; otherwise synchronization may never complete.
2. The two AIVs participating in mode 1 must belong to the same AI Core. Indices 2 and 3 belong to the second AI Core (counting from 1). Changing the pair to 3 and 4 would span different AI Cores and prevent synchronization from completing.
3. Pure Vector scenarios also require manual intra-core synchronization and `asc_init()` initialization.

## Build and Run

Run the following steps from the example root directory. The commands below use scenario 3. For scenarios 0, 1, and 2, set `SCENARIO_NUM` to the corresponding scenario number.

- Configure the environment

  Configure the environment variables according to the CANN toolkit [installation method](../../../../../docs/zh/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN package installation directory. The default is `/usr/local/Ascend` for the root user and `${HOME}/Ascend` for non-root users.

- Run the example

  ```bash
  SCENARIO_NUM=3
  mkdir -p build && cd build;      # Create and enter the build directory
  cmake -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  python3 ../scripts/gen_data.py -scenarioNum ${SCENARIO_NUM}
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  The data-generation `scenarioNum` matches `SCENARIO_NUM` for every scenario.

  To use NPU simulation mode, add `-DCMAKE_ASC_RUN_MODE=sim`.

  Examples:

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=${SCENARIO_NUM} ..; make -j;
  ```

  > **Note:** Before switching run modes or scenarios, remove `CMakeCache.txt` from the build directory and configure again.

- Build options

  | Option | Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU or NPU simulation. |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | NPU architecture for Ascend 950PR&950DT products. |
  | `SCENARIO_NUM` | `0`, `1`, `2`, `3` | Selects the Vector synchronization or Cube-Vector fused scenario. |

- Result

  On success, the result verifier prints `test pass!`.
