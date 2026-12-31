# asc_axpy_sync (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:01:52.908Z pushedAt=2026-12-28T11:33:30.641Z nl=2 -->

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

**The `asc_axpy_sync` API is deprecated. Use the [corresponding asynchronous API](../vector_compute/vector_fused/asc_axpy.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

The formula for computing the product of each element in the source operand src and the scalar value, and then adding it to the corresponding element in the destination operand dst, is as follows:

$$
dst_i = src_i * value + dst_i
$$

## Prototype

- Synchronous computation

  ```cpp
  __aicore__ inline void asc_axpy_sync(__ubuf__ half* dst, __ubuf__ half* src, half value, uint32_t count)
  __aicore__ inline void asc_axpy_sync(__ubuf__ float* dst, __ubuf__ half* src, half value, uint32_t count)
  __aicore__ inline void asc_axpy_sync(__ubuf__ float* dst, __ubuf__ float* src, float value, uint32_t count)
  ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --------- | ----- | ---------------- |
| dst       | Output    | Start address of the destination operand (vector). |
| src | Input    | Start address of the source operand (vector). |
| value | Input    | Source operand (scalar). |
| count     | Input    | Number of elements that participate in the continuous computation. |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- For the operand address overlap constraint, see [General Address Overlap Constraint](../general_description_and_constraints.md#general-address-overlap-constraints).
- The start addresses of dst and src must be 32-byte aligned.

## Examples

```cpp
constexpr uint64_t total_length = 128;    // total_length is the data length that participates in the computation.
half value = 10;
__ubuf__ half src[total_length];
__ubuf__ half dst[total_length];
asc_axpy_sync(dst, src, value, total_length);
```
