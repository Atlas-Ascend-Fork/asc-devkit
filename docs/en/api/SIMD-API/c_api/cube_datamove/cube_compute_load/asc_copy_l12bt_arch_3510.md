# asc_copy_l12bt (NPU Architecture Version 3510)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:06:32.104Z pushedAt=2026-12-28T11:33:30.555Z nl=2 -->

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

The header file path is `"c_api/cube_datamove/cube_datamove.h"`.

Moves the bias data in the L1 Buffer to the BiasTable Buffer for the cube compute unit (Mmad) to read as the bias input. Supports moving source operands of the `half`, `bfloat16_t`, `int32_t`, and `float` types. During the movement, `half` and `bfloat16_t` undergo real-time format conversion before being written to the BiasTable Buffer: `bfloat16_t` is automatically converted to `float`; `half` is converted to `float` when conversion is enabled, that is, when `conv_control` is set to 1, and when conversion is not enabled, that is, when `conv_control` is set to 0, each `half` element is only extended to 32 bits (the upper 16 bits are placeholder data).

This API provides two function modes with completely different parameter lists. You can select the corresponding overload as needed:

- **High-dimensional tiled data movement**: Moves contiguous and non-contiguous data by configuring movement parameters such as the number of data blocks, the length of a single data block, and the source/destination intervals.
- **Contiguous data movement**: Specifies only `size` and moves data as a single contiguous data block, with both the source and destination intervals set to 0.

This API is valid only when executed on the AIC.

For the format of the Bias cube, see [Auxiliary Cube Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/aux_cube_fractal_format_details.md). In [asc_mmad](../../cube_compute/mmad_compute/asc_mmad.md), select Bias as the initial value of the C cube according to the overload of the corresponding architecture.

## Prototype

### High-dimensional Tiled Data Movement Mode

```c
// Placeholder form
__aicore__ inline void asc_copy_l12bt(uint64_t dst,
                                      __cbuf__ <dtype>* src,
                                      uint16_t conv_control,
                                      uint16_t n_burst,
                                      uint16_t len_burst,
                                      uint16_t source_gap,
                                      uint16_t dst_gap)
```

#### dtype Supported Data Types

The value of `dtype` is `half`, `bfloat16_t`, `int32_t`, or `float`.

#### Typical Function Prototype Example

```c
// Example: high-dimensional tiled data movement of the bfloat16_t type.
__aicore__ inline void asc_copy_l12bt(uint64_t dst,
                                      __cbuf__ bfloat16_t* src,
                                      uint16_t conv_control,
                                      uint16_t n_burst,
                                      uint16_t len_burst,
                                      uint16_t source_gap,
                                      uint16_t dst_gap)
```

### Contiguous Data Movement Mode

```c
// Placeholder form
__aicore__ inline void asc_copy_l12bt(uint64_t dst,
                                      __cbuf__ <dtype>* src,
                                      uint32_t size)
```

#### dtype Supported Data Types

The value of `dtype` is `half`, `bfloat16_t`, `int32_t`, or `float`.

#### Typical Function Prototype Example

```c
// Example: contiguous data movement of the float type.
__aicore__ inline void asc_copy_l12bt(uint64_t dst,
                                      __cbuf__ float* src,
                                      uint32_t size)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand, stored in the BiasTable Buffer. The destination address must be 64-byte aligned. |
| src | Input | Source operand, stored in the L1 Buffer. The source address must be 32-byte aligned. |
| conv_control | Input | Whether to enable real-time format conversion when the source operand is of the `half` type.<br>&nbsp;&nbsp;&bull; `0`: Conversion is not enabled. Each `half` element is extended to 32 bits (the upper 16 bits are placeholder data) and then written to the BT.<br>&nbsp;&nbsp;&bull; `1`: Conversion is enabled. Each `half` element is converted to `float` and then written to the BT. This parameter can be set only when dtype is `half`; for other dtypes, it must be set to 0. |
| n_burst | Input | Number of contiguous data blocks to be moved. Value range: [1, 4095]. |
| len_burst | Input | Length of each contiguous data block, in 32-byte units. Value range: [1, 65535]. When dtype is `float` or `int32_t`, it must be 2-aligned (that is, the value is an even number); otherwise an exception is triggered. |
| source_gap | Input | Interval between two adjacent movements on the source side (L1 Buffer), in 32-byte units, from the end position of the previous movement to the start position of the next movement. Value range: [0, 65535]. When `n_burst=1`, this parameter is meaningless and can be set to 0. |
| dst_gap | Input | Interval between two adjacent movements on the destination side (BiasTable Buffer), in 32-byte units, from the end position of the previous movement to the start position of the next movement. Value range: [0, 65535]. When `n_burst=1`, this parameter is meaningless and can be set to 0. When dtype is `float` or `int32_t`, it must be 2-aligned (that is, the value is an even number); otherwise an exception is triggered. |
| size | Input | Total size of the data to be moved, in bytes.<br>**Note: size must be 32-byte aligned. If it is not aligned, the movement amount is rounded down to 32-byte alignment.** |

## Return Value

None

## Pipeline Type

PIPE_MTE1

## Constraints

### General Constraints

- If this API is not called on the AIC, it returns directly.
- The dst start address must be 64-byte aligned (BiasTable Buffer alignment requirement), and the src start address must be 32-byte aligned (L1 Buffer alignment requirement); otherwise an exception is triggered.
- The BiasTable Buffer capacity limit is 4KB. The sum of the dst offset and the movement size must not exceed the boundary; otherwise a write overflow exception is triggered.
- The L1 Buffer capacity limit is 512KB. The sum of the src offset and the movement size must not exceed the boundary; otherwise a read exception is triggered.
- If this instruction has a data dependency on other instructions, insert a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) to serialize multiple instructions and prevent abnormal data.
- When n_burst is 0, no movement is executed, and this API is treated as a NOP (no operation).
- When dtype is `float` or `int32_t`, both len_burst and dst_gap must be 2-aligned (that is, the value is an even number), and size/32 must be an even number; otherwise a data movement exception is triggered.
- When conv_control is enabled (non-zero), dtype must be `half`; otherwise a data movement exception is triggered. For a value other than 0/1, only the lowest bit takes effect (for example, 2 is equivalent to 0, meaning conversion is disabled, and 3 is equivalent to 1, meaning conversion is enabled).

## Examples

After saving the code as `examples.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cstdint>
#include <cstdio>
#include "acl/acl.h"
#include "c_api/asc_simd.h"

constexpr uint32_t M = 128, N = 128, K = 128;
constexpr uint32_t BYTES = N * sizeof(half);

__global__ __cube__ void CopyL12btKernel(__gm__ half* input)
{
    asc_init();
    __cbuf__ half l1[N];
    asc_copy_gm2l1(l1, input, 1, BYTES / 32, asc_channel_pad_mode::NONE, 0, 0);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_copy_l12bt(0, l1, BYTES);
    asc_sync();
}

int main()
{
    aclInit(nullptr); aclrtSetDevice(0);
    half* input = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    CopyL12btKernel<<<1, 0>>>(input);
    const aclError ret = aclrtSynchronizeDevice();
    std::printf("M=%u N=%u K=%u asc_copy_l12bt=%s\n", M, N, K,
        ret == ACL_SUCCESS ? "PASS" : "FAIL");
    aclrtFree(input); aclrtResetDevice(0); aclFinalize();
    return ret == ACL_SUCCESS ? 0 : 1;
}
```
