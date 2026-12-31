# asc_copy_l12l0b_trans (NPU Architecture Version 3510)

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T14:48:24.718Z pushedAt=2026-12-29T08:12:46.093Z nl=2 -->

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

Transfers data from the L1 Buffer to the L0B Buffer, performing a 2D fractal cube transpose in units of 512-byte data fractals during the transfer. This API organizes the transfer based on parameters such as the fractal index, repeat count, source-side stride, destination-side interval, and inter-fractal interval. It applies to transfer scenarios where 2D-format data required for ordinary cube computation is moved between the L1 Buffer and the L0B Buffer with transposition.

This API takes effect only when executed on the AIC.

For the data layout before transfer, see [Key Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/key_fractal_format_details.md). For address alignment and transfer granularity requirements, see [Cube Computation Input Transfer Constraints](cube_compute_input_move_constraint.md), and use them in conjunction with the parameters and constraint description of this API.

## Prototype

```c
// Placeholder form.
__aicore__ inline void asc_copy_l12l0b_trans(__cb__ <dtype>* dst,
                                             __cbuf__ <dtype>* src,
                                             uint16_t index_id,
                                             uint8_t repeat,
                                             uint16_t src_stride,
                                             uint16_t dst_gap,
                                             uint16_t dst_frac_gap,
                                             uint16_t src_frac_gap)
```

### Supported Data Types of dtype

The values of `dtype` are: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, and `float`.

### Typical Function Prototype Example

```c
// Example: transpose transfer of the half type.
__aicore__ inline void asc_copy_l12l0b_trans(__cb__ half* dst,
                                             __cbuf__ half* src,
                                             uint16_t index_id,
                                             uint8_t repeat,
                                             uint16_t src_stride,
                                             uint16_t dst_gap,
                                             uint16_t dst_frac_gap,
                                             uint16_t src_frac_gap)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination operand, stored in the L0B Buffer. The destination address must be 512-byte aligned. |
| src | Input | Source operand, stored in the L1 Buffer. The source address must be 32-byte aligned. |
| index_id | Input | Start fractal index on the source side, that is, the sequence number (starting from 0) of the start fractal cube in the source cube. Value range: [0, $2^{16}-1$]. |
| repeat | Input | Number of iterative transfers. Value range: [1, 255].<br> For the `b4` data type, each iteration processes 4 fractals, and each fractal is 16\*64\*0.5B data.<br> For the `b8` data type, each iteration processes 2 fractals, and each fractal is 16\*32\*1B data.<br>For the `b16` data type, each iteration processes 1 fractal, and each fractal is 16\*16\*2B data.<br>For the `b32` data type, each iteration processes 2 fractals, and each fractal is 16\*8\*4B data. |
| src_stride | Input | Interval between the start addresses of the previous fractal and the next fractal of the source operand between adjacent repeats, in units of 512 bytes. Value range: [0, $2^{16}-1$]. |
| dst_gap | Input | Interval between the end address of the previous fractal and the start address of the next fractal of the destination operand between adjacent repeats, in units of 512 bytes. The effective stride of the instruction is the passed value plus 1 (that is, passing 0 means a stride of 1 fractal). Value range: [0, $2^{16}-1$]. |
| dst_frac_gap | Input | Interval between the end address of the previous fractal and the start address of the next fractal of the destination operand within the same repeat, in units of 512 bytes. The effective stride of the instruction is the passed value plus 1, and this parameter takes effect only for b4/b8/b32. Value range: [0, $2^{16}-1$]. |
| src_frac_gap | Input | Interval between the end address of the previous fractal and the start address of the next fractal of the source operand within the same repeat, in units of 512 bytes. The effective stride of the instruction is the passed value plus 1, and this parameter takes effect only for b4/b8/b32. Value range: [0, $2^{16}-1$]. |

## Return Value

None

## Pipeline Type

PIPE_MTE1

## Constraints

- If this API is not called on the AIC, it returns directly.
- The src start address must be 32-byte aligned (L1 Buffer alignment requirement); otherwise, an address alignment exception is triggered.
- The dst start address must be 512-byte aligned (L0B Buffer alignment requirement); otherwise, an address alignment exception is triggered.
- If this instruction has data dependencies with other instructions, insert a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) to serialize multiple instructions and prevent abnormal data.
- L1 Buffer capacity limit: The total capacity of the L1 Buffer is 512 KB. The sum of the src offset and the transfer size must not exceed the boundary; otherwise, an address overflow exception is triggered.
- L0B Buffer capacity limit: The total capacity of the L0B Buffer is 64 KB. The sum of the dst offset and the transfer size must not exceed the boundary; otherwise, an address overflow exception is triggered.
- When `repeat` is 0, no transfer is performed, and this API is treated as a NOP (no operation).
- You must ensure that the transposed fractals of the destination operand do not overlap; otherwise, the transfer result may not meet expectations.

## Examples

After saving the code as `examples.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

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
constexpr uint32_t BYTES = K * N * sizeof(half);

__global__ __cube__ void CopyL12l0bTransKernel(__gm__ half* input)
{
    asc_init();
    __cbuf__ half l1[K * N];
    __cb__ half l0b[K * N];
    asc_copy_gm2l1(l1, input, 1, BYTES / 32, asc_channel_pad_mode::NONE, 0, 0);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_copy_l12l0b_trans(l0b, l1, static_cast<uint16_t>(0), static_cast<uint8_t>(N / 16),
        static_cast<uint16_t>(K / 16), static_cast<uint16_t>(0), static_cast<uint16_t>(0),
        static_cast<uint16_t>(0));
    asc_sync_pipe(PIPE_MTE1);
}

int main()
{
    aclInit(nullptr); aclrtSetDevice(0);
    half* input = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    CopyL12l0bTransKernel<<<1, 0>>>(input);
    const aclError ret = aclrtSynchronizeDevice();
    std::printf("M=%u N=%u K=%u asc_copy_l12l0b_trans=%s\n", M, N, K,
        ret == ACL_SUCCESS ? "PASS" : "FAIL");
    aclrtFree(input); aclrtResetDevice(0); aclFinalize();
    return ret == ACL_SUCCESS ? 0 : 1;
}
```
