# asc_copy_l12fb (NPU Architecture Version 3510)

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T14:45:22.259Z pushedAt=2026-12-29T08:12:46.089Z nl=2 -->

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

Moves data from the L1 Buffer to the Fixpipe Buffer for subsequent real-time Vector quantization and real-time ReLU in the Fixpipe pipeline. The moved data consists of real-time Vector quantization and real-time ReLU parameters. The two types of parameters are stored independently and have independent address spaces. The quantization parameters and ReLU parameters are distinguished by the upper 4 bits of the dst address (`dst[19:16]`), as follows:

**Figure 1** Fixpipe Buffer diagram

![](../../../../figures/fixpipe_buffer_02.png)

Two call forms are provided:

- **High-dimensional split movement**: Specify `n_burst`, `len_burst`, `src_gap_size`, and `dst_gap_size` to implement consecutive and non-consecutive movement by configuring the number of data blocks, the length of a single data block, and the source/destination intervals.

- **First n data movement**: Specify only `size` to move data as one consecutive data block, with both source and destination intervals set to 0.

This API takes effect only when executed on the AIC.

For the encoding of each column of quantization parameters and the difference between Scalar and Vector, see [real-time quantization](../cube_store_key_features/accompanying_quantization.md). After the parameters are moved in, configure the start address index of the parameter area through [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md), and then call the L0C move-out API of the current architecture. If activation is also enabled, see [real-time quantization and real-time ReLU scenario combination](../cube_store_key_features/accompanying_quantization_and_relu_scenario_combination.md).

## Prototype

- High-dimensional split movement

    ```c
    __aicore__ inline void asc_copy_l12fb(__fbuf__ void* dst, __cbuf__ void* src, uint16_t n_burst, uint16_t len_burst, uint16_t src_gap_size, uint16_t dst_gap_size)
    ```

- First n data movement

    ```c
    __aicore__ inline void asc_copy_l12fb(__fbuf__ void* dst, __cbuf__ void* src, uint32_t size)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand, stored in the Fixpipe Buffer. `dst[15:0]` is the offset in the address space. Each address space is independent, and the address offset must be calculated separately. The destination address has different alignment requirements depending on the function.<br>&nbsp;&nbsp;&bull; Real-time quantization scenario: `dst[16]=0` represents the real-time quantization parameter address space, and the destination address must be 128B-aligned;<br>&nbsp;&nbsp;&bull; Real-time ReLU scenario: `dst[16]=1` represents the real-time ReLU parameter address space, and the destination address must be 64B-aligned. |
| src | Input | Source operand, stored in the L1 Buffer. The source address must be 32-byte aligned. |
| n_burst | Input | Number of consecutive data blocks to be moved. Value range: [1, 4095]. |
| len_burst | Input | Length of each consecutive data block, in units of 64 bytes. Value range: [1, 65535]. For the real-time quantization scenario, the value must be a multiple of 2. |
| src_gap_size | Input | Stride coefficient between two adjacent movements on the source side (L1 Buffer), from the end position of the previous movement to the start position of the next movement, in units of 32 bytes. Value range: [0, 65535]. |
| dst_gap_size | Input | Stride coefficient between two adjacent movements on the destination side (Fixpipe Buffer), from the end position of the previous movement to the start position of the next movement, in units of 64 bytes. Value range: [0, 65535]. For the real-time quantization scenario, the value must be a multiple of 2. |
| size | Input | Total size of the data to be moved, in bytes.<br>**Note: size must be 64-byte aligned. If it is not aligned, the movement amount is rounded down to 64-byte alignment.** |

## Return Value

None

## Pipeline Type

PIPE_FIX

## Constraints

### General Constraints

- If this API is not called on the AIC, it returns directly.
- The src start address must be 32-byte aligned (L1 Buffer alignment requirement); otherwise, a movement exception is triggered.
- The dst start address has different alignment requirements depending on the function. For the real-time quantization scenario, the start address must be 128B-aligned; for the real-time ReLU scenario, the start address must be 64B-aligned. Otherwise, a movement exception is triggered.
- The total L1 Buffer capacity is 512 KB. The sum of the src offset and movement size must not be out-of-bounds; otherwise, an address out-of-bounds exception is triggered.
- For the real-time quantization scenario, the Fixpipe Buffer capacity upper limit is 4 KB; for the real-time ReLU scenario, the capacity upper limit is 2 KB. When the sum of the dst offset and movement size is out-of-bounds, it is truncated, causing the movement result to be unexpected.
- If this instruction has data dependencies with other instructions, insert a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) to serialize multiple instructions and prevent abnormal data.
- For the real-time quantization scenario, the `len_burst` and `dst_gap_size` values must be set to multiples of 2; otherwise, a movement exception is triggered.
- When `n_burst` or `size` is set to `0`, no movement is executed, and this API is treated as a NOP (no operation).

## Examples

Save the code as `examples.asc`, and then compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Take the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example. The compile and run command is as follows:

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

__global__ __cube__ void CopyL12fbKernel(__gm__ half* input)
{
    asc_init();
    __cbuf__ half l1[N];
    __fbuf__ half fbuf[N];
    asc_copy_gm2l1(l1, input, 1, BYTES / 32, asc_channel_pad_mode::NONE, 0, 0);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_copy_l12fb(fbuf, l1, BYTES);
    asc_sync_pipe(PIPE_MTE1);
}

int main()
{
    aclInit(nullptr); aclrtSetDevice(0);
    half* input = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    CopyL12fbKernel<<<1, 0>>>(input);
    const aclError ret = aclrtSynchronizeDevice();
    std::printf("M=%u N=%u K=%u asc_copy_l12fb=%s\n", M, N, K,
        ret == ACL_SUCCESS ? "PASS" : "FAIL");
    aclrtFree(input); aclrtResetDevice(0); aclFinalize();
    return ret == ACL_SUCCESS ? 0 : 1;
}
```
