# asc_copy_l12l0c_sync (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:24:39.363Z pushedAt=2026-12-28T11:33:30.681Z nl=2 -->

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

The header file path is `"c_api/composite/cube_datamove_composite.h"`.

**The `asc_copy_l12l0c_sync` API is deprecated. Use the [corresponding asynchronous API](../cube_datamove/cube_compute_load/asc_copy_l12l0c.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

Moves a matrix from the L1 Buffer to the L0C Buffer. The move supports the following data types:

- bfloat16_t->bfloat16_t
- half->half
- float->half
- float->bfloat16_t
- float->float
- int32_t->int32_t
- uint32_t->uint32_t

## Prototype

- Synchronous move

    ```cpp
    __aicore__ inline void asc_copy_l12l0c_sync(__cc__ bfloat16_t* dst, __cbuf__ bfloat16_t* src, uint16_t n_burst, uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    __aicore__ inline void asc_copy_l12l0c_sync(__cc__ half* dst, __cbuf__ half* src, uint16_t n_burst, uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    __aicore__ inline void asc_copy_l12l0c_sync(__cc__ half* dst, __cbuf__ float* src, uint16_t n_burst, uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    __aicore__ inline void asc_copy_l12l0c_sync(__cc__ bfloat16_t* dst, __cbuf__ float* src, uint16_t n_burst, uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    __aicore__ inline void asc_copy_l12l0c_sync(__cc__ float* dst, __cbuf__ float* src, uint16_t n_burst, uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    __aicore__ inline void asc_copy_l12l0c_sync(__cc__ int32_t* dst, __cbuf__ int32_t* src, uint16_t n_burst, uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    __aicore__ inline void asc_copy_l12l0c_sync(__cc__ uint32_t* dst, __cbuf__ uint32_t* src, uint16_t n_burst, uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description                                                              |
| :--- |:------|:----------------------------------------------------------------|
| dst | Output    | Start address of the destination operand. |
| src | Input    | Start address of the source operand. |
| n_burst | Input    | Number of contiguous transfer data blocks to be moved. Value range: [1, 4095]. |
| len_burst | Input    | Length of each contiguous transfer data block to be moved, in units of 32 bytes. Value range: [1, 65535]. |
| src_gap | Input    | Interval between the end address of the first fractal of the previous source operand iteration and the start address of the first fractal of the next iteration, between adjacent iterations. |
| dst_gap | Input    | Interval between the end address of the first fractal of the previous destination operand iteration and the start address of the first fractal of the next iteration, between adjacent iterations. |

## Return Value

None

## Pipeline Type

PIPE_MTE1

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).
- If multiple asc_copy_l12l0c instructions need to be executed and their destination addresses overlap, insert a synchronization instruction to serialize the multiple asc_copy_l12l0c instructions and prevent abnormal data.

## Examples

```cpp
// The number of contiguous transfer data blocks to be moved is 1.
constexpr uint16_t n_burst = 1;
// The length of each contiguous transfer data block to be moved is 32 bytes.
constexpr uint16_t len_burst = 1;
// The interval between the start addresses of the previous fractal and the next fractal of the source operand is 64 bytes between adjacent iterations.
constexpr uint16_t src_gap = 1;
// The interval between the start addresses of the previous fractal and the next fractal of the destination operand is 32 bytes between adjacent iterations.
constexpr uint16_t dst_gap = 0;
__cbuf__ half src[256];
__cc__ half dst[256];
asc_copy_l12l0c_sync(dst, src, n_burst, len_burst, src_gap, dst_gap);
```
