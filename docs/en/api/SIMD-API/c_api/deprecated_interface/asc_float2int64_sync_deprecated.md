# asc_float2int64_sync (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:39:58.781Z pushedAt=2026-12-28T11:33:30.712Z nl=2 -->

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

**The `asc_float2int64_rn_sync`, `asc_float2int64_rna_sync`, `asc_float2int64_rd_sync`, `asc_float2int64_ru_sync`, and `asc_float2int64_rz_sync` APIs are deprecated. Use the [corresponding non-synchronous APIs](../vector_compute/vector_convert/asc_float2int64.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

Converts the float type to the int64_t type and supports multiple rounding modes:

* RINT rounding mode: round to nearest, ties to even
* ROUND rounding mode: round half up
* FLOOR rounding mode: round toward negative infinity
* CEIL rounding mode: round toward positive infinity
* TRUNC rounding mode: round toward zero

## Prototype

- Synchronous computation

  ```cpp
  // RINT rounding mode
  __aicore__ inline void asc_float2int64_rn_sync(__ubuf__ int64_t* dst, __ubuf__ float* src, uint32_t count)
  // ROUND rounding mode
  __aicore__ inline void asc_float2int64_rna_sync(__ubuf__ int64_t* dst, __ubuf__ float* src, uint32_t count)
  // FLOOR rounding mode
  __aicore__ inline void asc_float2int64_rd_sync(__ubuf__ int64_t* dst, __ubuf__ float* src, uint32_t count)
  // CEIL rounding mode
  __aicore__ inline void asc_float2int64_ru_sync(__ubuf__ int64_t* dst, __ubuf__ float* src, uint32_t count)
  // TRUNC rounding mode
  __aicore__ inline void asc_float2int64_rz_sync(__ubuf__ int64_t* dst, __ubuf__ float* src, uint32_t count)
  ```

## Parameters

**Table 1** Parameter description

| Parameter    | Input/Output | Description                |
| ------ | ----- | ----------------- |
| dst    | Output    | Starting address of the destination operand (vector). |
| src    | Input    | Starting address of the source operand (vector).   |
| count  | Input    | Number of elements involved in the continuous computation.      |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- For operand address overlap constraints, see [General Address Overlap Constraints](../general_description_and_constraints.md#general-address-overlap-constraints).
- The starting addresses of dst and src must be 32-byte aligned.

## Examples

```cpp
__ubuf__ int64_t dst[256];
__ubuf__ float src[256];
asc_float2int64_rn_sync(dst, src, 256);
```
