# asc_set_mask_count

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:39:10.512Z pushedAt=2026-12-29T08:12:46.197Z nl=2 -->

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

The header file path is `"c_api/vector_compute/compute/vector_mask_config.h"`.

Sets the Mask mode to Counter mode. In this mode, you do not need to handle operations such as iteration counts and unaligned tail blocks. You can directly pass the number of data elements to compute, and the actual iteration count is automatically inferred by the Vector compute unit. This mode is automatically set inside the APIs that compute the first n data elements, so you do not need to set it manually.

## Prototype

```cpp
__aicore__ inline void asc_set_mask_count()
```

## Parameters

None

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

This API must be used together with [asc_set_vector_mask](asc_set_vector_mask.md).

## Examples

```cpp
asc_set_mask_count();
asc_set_vector_mask(0, static_cast<uint64_t>(64)); // Set the first 64 elements to participate in the computation.
... // Computation operation.
asc_set_mask_norm();    // Restore the Normal mode. This step can be set as required.
```
