# asc_mul_add_relu_sync (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:05:11.449Z pushedAt=2026-12-28T11:33:30.756Z nl=2 -->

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

**The `asc_mul_add_relu_sync` API is deprecated. Use the [corresponding non-synchronous API](../vector_compute/vector_fused/asc_mul_add_relu.md) together with the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

Multiplies src0 and dst element-wise and adds src1, then performs ReLU computation (compares the result with 0 and takes the larger value), storing the final result into dst. The computation formula is as follows:

$$
dst_i = relu((src0_i * dst_i) + src1_i)
$$

## Prototype

- Synchronous computation

    ```cpp
    __aicore__ inline void asc_mul_add_relu_sync(__ubuf__ half* dst, __ubuf__ half* src0, __ubuf__ half* src1, uint32_t count)
    __aicore__ inline void asc_mul_add_relu_sync(__ubuf__ float* dst, __ubuf__ float* src0, __ubuf__ float* src1, uint32_t count)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----| :-----| :-----|
| dst | Output | Starting address of the destination operand (vector). |
| src0 | Input | Starting address of the source operand (vector). |
| src1 | Input | Starting address of the source operand (vector). |
| count | Input | Number of elements participating in computation. |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- The starting addresses of dst, src0, and src1 must be 32-byte aligned.
- For operand address overlap constraints, see [General Address Overlap Constraints](../general_description_and_constraints.md#general-address-overlap-constraints).

## Examples

```cpp
// total_length indicates the data length participating in computation.
constexpr uint32_t total_length = 128;
__ubuf__ half src0[total_length];
__ubuf__ half src1[total_length];
__ubuf__ half dst[total_length];
asc_mul_add_relu_sync(dst, src0, src1, total_length);
```
