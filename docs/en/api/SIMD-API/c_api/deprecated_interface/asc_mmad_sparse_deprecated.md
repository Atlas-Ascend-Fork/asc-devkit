# asc_mmad_sparse (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:04:11.153Z pushedAt=2026-12-28T11:33:30.755Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Not supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file paths are `"c_api/cube_compute/cube_compute.h"` and `"c_api/composite/cube_compute_composite.h"`.

**The `asc_mmad_sparse` API and the `asc_mmad_sparse_sync` API whose input parameter `unit_flag` is of the `uint8_t` type are deprecated. Use the [asc_mmad_sparse](../cube_compute/mmad_compute/asc_mmad_sparse.md) API whose input parameter `unit_flag_mode` is of the `asc_unit_flag_mode` type instead. The synchronization function of the original `asc_mmad_sparse_sync` API can be implemented through the new `asc_mmad_sparse` API and `asc_sync()`. For details, see [asc_sync](../sync/intra_core_sync/asc_sync.md).**

This API performs the sparse cube multiply-accumulate operation. The input left cube A is a sparse cube, and the right cube B is a dense cube. Cube A is densified during calculation, and cube B must be densified during the input data preparation stage.

This API is a cube calculation API and takes effect only on the AIC.

## Prototype

```c
__aicore__ inline void asc_mmad_sparse(__cc__ int32_t* c,
                                       __ca__ int8_t* a,
                                       __cb__ int8_t* b,
                                       uint16_t m,
                                       uint16_t k,
                                       uint16_t n,
                                       uint8_t unit_flag,
                                       bool c_matrix_source,
                                       bool c_matrix_init_val)

__aicore__ inline void asc_mmad_sparse_sync(__cc__ int32_t* c,
                                            __ca__ int8_t* a,
                                            __cb__ int8_t* b,
                                            uint16_t m,
                                            uint16_t k,
                                            uint16_t n,
                                            uint8_t unit_flag,
                                            bool c_matrix_source,
                                            bool c_matrix_init_val)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| c | Output | Start address of the result cube C in the L0C buffer, aligned to 1024 bytes. |
| a | Input | Start address of the left cube A in the L0A buffer, aligned to 512 bytes. |
| b | Input | Start address of the right cube B in the L0B buffer, aligned to 512 bytes. |
| m | Input | M dimension size of the left cube A and the result cube C, in the range [0, 4095]. |
| k | Input | K dimension size of the left cube A and the right cube B, in the range [0, 4095]. |
| n | Input | N dimension size of the right cube B and the result cube C, in the range [0, 4095]. |
| unit_flag | Input | UnitFlag control parameter. 0 indicates disabled; 2 indicates enabled and the unit flag is retained after execution; 3 indicates enabled and the unit flag is updated after execution. |
| c_matrix_source | Input | When `c_matrix_init_val` is false, configures whether the initial value of cube C comes from the BiasTable buffer. |
| c_matrix_init_val | Input | Configures whether to set the initial value of cube C to 0. |

## Return Value

None

## Pipeline Type

PIPE_M

## Constraints

- This API takes effect only on the AIC. Calling it on the AIV returns directly.
- The original sparse cube B contains at most 2 non-zero elements in every 4 elements. If there are 3 or more non-zero elements, only the first 2 non-zero elements are used.
- If any of `m`, `k`, and `n` is 0, the API is treated as a NOP (no operation).
- For the data preparation of the sparse cube, the dense algorithm, and other constraints, see [asc_mmad_sparse](../cube_compute/mmad_compute/asc_mmad_sparse.md).
