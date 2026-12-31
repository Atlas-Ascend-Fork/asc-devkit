# asc_shiftright_sync (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:18:30.468Z pushedAt=2026-12-28T11:33:30.785Z nl=2 -->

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

**The `asc_shiftright_sync` and `asc_shiftright_round_sync` APIs are deprecated. Use the [corresponding non-synchronous API](../vector_compute/vector_logic/asc_shiftright.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

Performs a right shift on each element in src by value bits.

- For int16_t/int32_t, performs an arithmetic right shift (removes the least significant bit and replicates the sign bit in the most significant bit).
- For uint16_t/uint32_t, performs a logical right shift (removes the least significant bit and fills the most significant bit with 0).

## Prototype

- Synchronous computation

    ```cpp
    __aicore__ inline void asc_shiftright_sync(__ubuf__ int16_t* dst, __ubuf__ int16_t* src, int32_t value, uint32_t count)
    __aicore__ inline void asc_shiftright_sync(__ubuf__ uint16_t* dst, __ubuf__ uint16_t* src, uint32_t value, uint32_t count)
    __aicore__ inline void asc_shiftright_sync(__ubuf__ int32_t* dst, __ubuf__ int32_t* src, int32_t value, uint32_t count)
    __aicore__ inline void asc_shiftright_sync(__ubuf__ uint32_t* dst, __ubuf__ uint32_t* src, uint32_t value, uint32_t count)
    __aicore__ inline void asc_shiftright_round_sync(__ubuf__ int16_t* dst, __ubuf__ int16_t* src, int32_t value, uint32_t count)
    __aicore__ inline void asc_shiftright_round_sync(__ubuf__ int32_t* dst, __ubuf__ int32_t* src, int32_t value, uint32_t count)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| dst | Output | Starting address of the destination operand (vector). |
| src | Input | Starting address of the source operand (vector). |
| value | Input | Source operand (scalar), indicating the number of bits to shift right. |
| count | Input | Number of elements participating in calculation. |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- value does not support being set to a negative number.
- The value of value must not exceed the bit width of the src data type.
- The starting addresses of dst and src must be 32-byte aligned.
- For operand address overlap constraints, see [General Address Overlap Constraints](../general_description_and_constraints.md#general-address-overlap-constraints).

## Examples

```cpp
constexpr uint64_t total_length = 128;    // total_length indicates the length of data participating in calculation.
int32_t value = 1;
__ubuf__ int16_t src[total_length];
__ubuf__ int16_t dst[total_length];
asc_shiftright_sync(dst, src, value, total_length);    // Arithmetic right shift each element in src by one bit and store the result to dst.
// src[0] = 0b1010, dst[0] = 0b0101

asc_shiftright_round_sync(dst, src, value, total_length);    // Arithmetic right shift each element in src by one bit, round the result, and store it to dst.
// src[0] = 0b1010, dst[0] = 0b0101. The last bit rounded to 0, no carry.
// src[0] = 0b1001, dst[0] = 0b0101. The last bit rounded to 1, carry 1.
```
