# asc_sqrt_sync (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:18:52.861Z pushedAt=2026-12-28T11:33:30.785Z nl=2 -->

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

The header file path is: `"c_api/composite/vector_compute_composite.h"`.

**The `asc_sqrt_sync` API is deprecated. Use [the corresponding non-synchronous API](../vector_compute/vector_arith/asc_sqrt.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

Computes the square root of each element. The calculation formula is as follows:
$$
dst_i = \sqrt{src_i}
$$

## Prototype

- Synchronous computation

  ```cpp
  __aicore__ inline void asc_sqrt_sync(__ubuf__ half* dst, __ubuf__ half* src, uint32_t count)
  __aicore__ inline void asc_sqrt_sync(__ubuf__ float* dst, __ubuf__ float* src, uint32_t count)
  ```

## Parameters

**Table 1** Parameter description

|Parameter|Input/Output|Description|
| ------------ | ------------ | ------------ |
|dst|Output|Start address of the destination operand (vector).|
|src|Input|Start address of the source operand (vector).|
|count|Input|Number of elements participating in calculation.|

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- src supports only positive values.
- For operand address overlap constraints, see [General Address Overlap Constraints](../general_description_and_constraints.md#general-address-overlap-constraints).
- The start addresses of dst and src must be 32-byte aligned.

## Examples

```cpp
constexpr uint64_t total_length = 128;    // total_length indicates the length of data participating in calculation.
__ubuf__ half src[total_length];
__ubuf__ half dst[total_length];
asc_sqrt_sync(dst, src, total_length);
```
