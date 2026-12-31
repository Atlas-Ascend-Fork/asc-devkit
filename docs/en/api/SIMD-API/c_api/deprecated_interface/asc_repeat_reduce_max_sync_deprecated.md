# asc_repeat_reduce_max_sync (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:12:36.111Z pushedAt=2026-12-28T11:33:30.770Z nl=2 -->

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

The header file path is `"c_api/composite/vector_compute_composite.h"`.

**The `asc_repeat_reduce_max_index_value_sync`, `asc_repeat_reduce_max_value_index_sync`, `asc_repeat_reduce_max_only_value_sync`, and `asc_repeat_reduce_max_only_index_sync` APIs are deprecated. Use the [corresponding non-synchronous API](../vector_compute/vector_reduce/asc_repeat_reduce_max.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

Computes the maximum value of all elements within each Repeat, and the index of the first maximum value element within the current Repeat. One Repeat calculation processes 256 bytes.

index_value API: indicates that index is in the lower half, and the returned result storage order is [index, value]. When the input data type is half, the index data type is uint16; when the input data type is float, the index data type is uint32.
value_index API: indicates that value is in the lower half, and the returned result storage order is [value, index]. When the input data type is half, the index data type is uint16; when the input data type is float, the index data type is uint32.
only_value API: indicates that only the maximum value is returned, and the returned result storage order is [value].
only_index API: indicates that only the index of the maximum value is returned, and the returned result storage order is [index]. The index data type is fixed to uint32.

After executing this API, you can continue to execute [asc_get_reduce_max_cnt](../vector_compute/vector_reduce/asc_get_reduce_max_cnt.md) to obtain the maximum values within all Repeats and the index of the first maximum value.

## Prototype

- Synchronous calculation

    ```cpp
    __aicore__ inline void asc_repeat_reduce_max_index_value_sync(__ubuf__ half* dst, __ubuf__ half* src, uint32_t count)
    __aicore__ inline void asc_repeat_reduce_max_index_value_sync(__ubuf__ float* dst, __ubuf__ float* src, uint32_t count)
    __aicore__ inline void asc_repeat_reduce_max_value_index_sync(__ubuf__ half* dst, __ubuf__ half* src, uint32_t count)
    __aicore__ inline void asc_repeat_reduce_max_value_index_sync(__ubuf__ float* dst, __ubuf__ float* src, uint32_t count)
    __aicore__ inline void asc_repeat_reduce_max_only_value_sync(__ubuf__ half* dst, __ubuf__ half* src, uint32_t count)
    __aicore__ inline void asc_repeat_reduce_max_only_value_sync(__ubuf__ float* dst, __ubuf__ float* src, uint32_t count)
    __aicore__ inline void asc_repeat_reduce_max_only_index_sync(__ubuf__ half* dst, __ubuf__ half* src, uint32_t count)
    __aicore__ inline void asc_repeat_reduce_max_only_index_sync(__ubuf__ float* dst, __ubuf__ float* src, uint32_t count)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|----|-----|-----|
| dst | Output | Start address of the destination operand (vector). |
| src  | Input | Start address of the source operand (vector). |
| count | Input | Number of elements involved in the calculation. |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- The index data in the output is stored according to the data type of dst. For example, when the output index data of float should be uint32, the float must be reinterpreted as uint32 when reading.
- For operand address overlap constraints, see [General Address Overlap Constraints](../general_description_and_constraints.md#general-address-overlap-constraints).
- The start address of dst requires 4-byte alignment when the input type is half, and 8-byte alignment when the input type is float.
- The start address of src requires 32-byte alignment.

## Examples

```cpp
// Example: Compute the maximum values and indexes of 256 half elements in 2 iterations, producing 2 groups of value_index results.
constexpr uint32_t total_length = 256;
__ubuf__ half src[total_length];
constexpr uint32_t dst_length = 4;
__ubuf__ half dst[dst_length];

// The synchronous API uses count to specify the total number of elements involved in the calculation, without the need to manually set the mask.
asc_repeat_reduce_max_value_index_sync(dst, src, total_length);
```

Result example:

```text
Input data src: [1, 2, 3, ..., 128, 129, ..., 256]
Output data dst: [128, 7.6e-6, 256, 7.6e-6]
Output description: The binary representation of half type 7.6e-6 is 0x007F, which is the maximum value index 127 after being reinterpreted as uint32.
```
