# ASC_C_API_MRGSORT_ELEMENT_LEN

<!-- md-trans-meta sourceCommit=54f1d966cfcc22290ddc2c6312bbe4c6ac2a9232 translatedAt=2026-11-16T12:07:10.367Z pushedAt=2026-11-18T08:15:34.380Z nl=2 -->

ASC_C_API_MRGSORT_ELEMENT_LEN indicates the number of queues supported by the MrgSort4 operation, with a value of 4. This constant is used for the length of the src array of the [asc_mrgsort4](../../vector_compute/vector_sort/asc_mrgsort4.md) interface, and for the length of the sorted_num array of the [asc_get_vms4_sr](../../vector_compute/vector_sort/asc_get_vms4_sr.md) interface.

Header file path: `c_api/defs/constant.h`.

## Constant Definition

```cpp
constexpr uint8_t ASC_C_API_MRGSORT_ELEMENT_LEN = 4;
```
