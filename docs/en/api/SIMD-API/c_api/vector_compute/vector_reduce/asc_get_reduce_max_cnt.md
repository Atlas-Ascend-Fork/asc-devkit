# asc_get_reduce_max_cnt

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:39:07.510Z pushedAt=2026-12-28T11:33:31.060Z nl=2 -->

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

The header file path is `"c_api/vector_compute/compute/vector_reduce.h"`.

This API is used to obtain the maximum value after executing the [asc_repeat_reduce_max](asc_repeat_reduce_max.md) operation, as well as the index of the first maximum value.

## Prototype

```cpp
__aicore__ inline void asc_get_reduce_max_cnt(half& val, uint32_t& index)
__aicore__ inline void asc_get_reduce_max_cnt(float& val, uint32_t& index)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| val | Output | Maximum value. |
| index | Output | Index of the first maximum value. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- Must be used together with the [asc_repeat_reduce_max](asc_repeat_reduce_max.md) operation.
- A synchronization operation is required to ensure that the [asc_repeat_reduce_max](asc_repeat_reduce_max.md) operation has completed before this API is called to obtain the result.

## Examples

```cpp
// Example: Compute the maximum value and index of 256 half values in two iterations, producing two groups of value_index.
constexpr uint32_t total_length = 256;
__ubuf__ half src[total_length];
constexpr uint32_t dst_length = 4;
__ubuf__ half dst[dst_length];

asc_repeat_reduce_max_value_index(dst, src, total_length);
asc_sync();

half maxValue;
uint32_t maxIndex;
asc_get_reduce_max_cnt(maxValue, maxIndex);
```

Result example:

```text
Input data src: [1, 2, 3, ..., 128, 129, ..., 256]
maxValue: 256.0
maxIndex: 255
```
