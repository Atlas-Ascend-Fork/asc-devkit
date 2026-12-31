# asc_set_gm2ub_pad (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:15:21.271Z pushedAt=2026-12-28T11:33:30.777Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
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

The header file path is `"c_api/vector_datamove/vector_datamove.h"`.

**This API is deprecated. To set the padding data value when source data is non-aligned moved from GM to Unified Buffer (UB), use [asc_set_copy_pad_val](../vector_datamove/asc_set_copy_pad_val.md).**

When data is non-aligned moved from Global Memory (GM) to UB, call this API to set the data values to be padded on the left and right sides of the contiguous data block being moved.

## Prototype

```cpp 
__aicore__ inline void asc_set_gm2ub_pad(uint32_t pad_val)
``` 

## Parameters

**Table 1** Parameter description

|Parameter|Input/Output|Description| 
|------------|------------|-----------| 
| pad_val    | Input       | Data values to be padded on the left and right sides.|

## Return Value

None 

## Pipeline Type

PIPE_S 

## Constraints

None 

## Examples

```cpp 
asc_set_gm2ub_loop_size(2, 2); 
asc_set_gm2ub_loop1_stride(96, 128); 
asc_set_gm2ub_loop2_stride(192, 288); 
// The source operand is non-aligned and needs to be padded. 
asc_set_gm2ub_pad(0); 
asc_copy_gm2ub_align(dst, src, 2, 46 * sizeof(int8_t), 1, 1, true, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, 48, 48); 
asc_set_gm2ub_loop_size(1, 1); 
```
