# asc_copy_gm2l1_align (Deprecated)

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:01:22.326Z pushedAt=2026-12-29T08:12:46.122Z nl=2 -->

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

**The old regular overload of `asc_copy_gm2l1_align` and the `asc_copy_gm2l1_align_sync` API are deprecated. Use the [asc_copy_gm2l1_align](../cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md) API with the `asc_load_l2_cache_mode l2_cache_mode` parameter instead; for synchronous scenarios, additionally call [asc_sync](../sync/intra_core_sync/asc_sync.md).**

The header file paths are `"c_api/cube_datamove/cube_datamove.h"` and `"c_api/composite/cube_datamove_composite.h"`.

Transfers data from Global Memory to the L1 Buffer, providing non-32-byte-aligned transfer capability and supporting data padding during the transfer.

If the transferred data length is not 32-byte aligned, the transferred data is padded to 32-byte alignment. The Normal mode or Compact mode can be selected through the `burst_dst_stride` parameter. The following two padding methods are supported in non-32-byte-aligned scenarios:

- Manual padding: Before the transfer, call [asc_set_gm2l1_pad](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_pad.md) to set the padding value, and set `data_select_bit` to `true`.
- Automatic padding: Set `data_select_bit` to `false`, and the hardware automatically fills dummy data, whose value is the value of the first element of the data block.

The movement modes are described as follows:

- Compact mode: Set `burst_dst_stride` to `len_burst`, and set `left_padding_count` and `right_padding_count` to 0. Multiple data blocks are tightly packed in L1 and treated as a whole for 32-byte padding. If the total length of all data blocks, that is, `n_burst * len_burst`, is not 32-byte aligned, padding is performed only at the overall end to 32-byte alignment through the manual or automatic padding method described above. The data size of the padding data is `32 - n_burst * len_burst % 32`, in bytes.
- Normal mode: Set `burst_dst_stride` to a value that is not equal to `len_burst` and satisfies 32-byte alignment. The interval between the start addresses of adjacent destination data blocks is specified by `burst_dst_stride`. Intervals can be reserved between data blocks, and tight packing is not required.
  - When both `left_padding_count` and `right_padding_count` are 0, each data block is padded to 32-byte alignment through the manual or automatic padding method described above. The data size of the padding data for each data block is `32 - len_burst % 32`, in bytes.
  - When `left_padding_count` or `right_padding_count` is non-zero, this is the left/right padding mode. `data_select_bit` does not take effect, and `asc_set_gm2l1_pad` must be called before the transfer to configure the padding value. If the data block length plus the total number of bytes of left/right padding is not 32-byte aligned, the hardware continues to fill dummy data on the right side to 32-byte alignment, and the value of the dummy data is the value configured by `asc_set_gm2l1_pad`.

For example, when transferring three data blocks with `len_burst` of 48 bytes:

- In Normal mode, set `burst_dst_stride` to 64. The start offsets of the data blocks in L1 are 0, 64, and 128, respectively, and each data block is supplemented with 16 bytes of padding data.

  **Figure 1** Normal padding mode diagram

  ![Normal padding mode diagram](../../../figures/asc_copy_gm2l1_align_normal_padding.png "Normal padding mode diagram")

- In Compact mode, set `burst_dst_stride` to 48. The start offsets of the data blocks in L1 are 0, 48, and 96, respectively, and 16 bytes of padding data are supplemented only at the end of the 144 bytes of valid data.

  **Figure 2** Compact padding mode diagram

  ![Compact padding mode diagram](../../../figures/asc_copy_gm2l1_align_compact_padding.png "Compact padding mode diagram")

When only one data block is transferred, or when `len_burst` is already 32-byte aligned and there is no left/right padding, the transfer results of the two modes are the same.

The cyclic padding mode supports multiple cyclic calls of the Normal padding mode and the Compact padding mode, but does not support multiple cyclic calls of the left/right padding mode. It must be used together with [asc_set_gm2l1_loop_size](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_loop_size.md), [asc_set_gm2l1_loop1_stride](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_loop1_stride.md), and [asc_set_gm2l1_loop2_stride](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_loop2_stride.md). The transfer counts and source/destination strides of loop1/loop2 are configured through the APIs above.

This API takes effect only when executed on the AIC.

## Prototype

```c
// Placeholder form.
__aicore__ inline void asc_copy_gm2l1_align(__cbuf__ <dtype>* dst,
                                            __gm__ <dtype>* src,
                                            uint32_t n_burst,
                                            uint32_t len_burst,
                                            uint8_t left_padding_count,
                                            uint8_t right_padding_count,
                                            bool data_select_bit,
                                            uint8_t l2_cache_ctl,
                                            uint64_t burst_src_stride,
                                            uint32_t burst_dst_stride)
// Placeholder form.
__aicore__ inline void asc_copy_gm2l1_align_sync(__cbuf__ <dtype>* dst,
                                                 __gm__ <dtype>* src,
                                                 uint32_t n_burst,
                                                 uint32_t len_burst,
                                                 uint8_t left_padding_count,
                                                 uint8_t right_padding_count,
                                                 bool data_select_bit,
                                                 uint8_t l2_cache_ctl,
                                                 uint64_t burst_src_stride,
                                                 uint32_t burst_dst_stride)
```

### Supported Data Types for dtype

The values of `dtype` are `int8_t`, `uint8_t`, `hifloat8_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, and `float`.

### Typical Function Prototype Example

```c
// Example: Transfer of the int8_t type.
__aicore__ inline void asc_copy_gm2l1_align(__cbuf__ int8_t* dst,
                                            __gm__ int8_t* src,
                                            uint32_t n_burst,
                                            uint32_t len_burst,
                                            uint8_t left_padding_count,
                                            uint8_t right_padding_count,
                                            bool data_select_bit,
                                            uint8_t l2_cache_ctl,
                                            uint64_t burst_src_stride,
                                            uint32_t burst_dst_stride)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination operand, stored in the L1 Buffer. The destination address must be 32-byte aligned. |
| src | Input | Source operand, stored in GM. The source address must be 1-byte aligned. |
| n_burst | Input | Number of consecutive data blocks to be transferred. Value range: [1, $2^{21}-1$]. |
| len_burst | Input | Length of each consecutive data block to be transferred, in bytes. Value range: [1, $2^{21}-1$]. Must satisfy dtype byte alignment: when dtype is `b16`, len_burst must be a multiple of 2; when dtype is `b32`, len_burst must be a multiple of 4. |
| left_padding_count | Input | Number of left padding elements. The number of padding bytes must satisfy `left_padding_count × sizeof(dtype) ≤ 32` bytes. The corresponding dtype upper limits are: when dtype is `b8`, the value range is [0, 32]; when dtype is `b16`, the value range is [0, 16]; when dtype is `b32`, the value range is [0, 8]. |
| right_padding_count | Input | Number of right padding elements. The number of padding bytes must satisfy `right_padding_count × sizeof(dtype) ≤ 32` bytes. The corresponding dtype upper limits are: when dtype is `b8`, the value range is [0, 32]; when dtype is `b16`, the value range is [0, 16]; when dtype is `b32`, the value range is [0, 8]. |
| data_select_bit | Input | Selection of the padding data source.<br>&nbsp;&nbsp;&bull; `false`: First-element padding mode, where the padding data is the first element of each burst.<br>&nbsp;&nbsp;&bull; `true`: Constant padding mode, where the padding data is the padding value preconfigured by [asc_set_gm2l1_pad](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_pad.md). When at least one of `left_padding_count` and `right_padding_count` is non-zero, the hardware forces the use of the preconfigured constant padding value, and this parameter is invalid. |
| l2_cache_ctl | Input | Configures the management policy of data in the L2 Cache. See [Table 2](#l2_cache_ctl_values) for the value description. |
| burst_src_stride | Input | Stride of adjacent consecutive data blocks on the source side (Global Memory), in bytes. Value range: [1, $2^{40}-1$]. |
| burst_dst_stride | Input | Stride of adjacent consecutive data blocks on the destination side (L1 Buffer), in bytes. Value range: [1, $2^{21}-1$]. When `burst_dst_stride` is not equal to `len_burst` (that is, padding exists), `burst_dst_stride` must be 32-byte aligned; otherwise, an exception is triggered (even if `n_burst` is 1). |

**Table 2** `l2_cache_ctl` value description <a id="l2_cache_ctl_values"></a>

| Value | Mode | Meaning |
|------|------|------|
| 0 | Normal mode | Enables the L2 Cache and marks the allocated Cache Lines as high replacement priority. |
| 1 | Last mode | &bull; Enables the L2 Cache and marks the allocated Cache Lines as low replacement priority.<br>&bull; **Last mode is not supported yet.**|
| 2 | Persistent mode | &bull; Enables the L2 Cache. Data already stored in the L2 Cache may be replaced. To ensure that data of specific GM always remains in the L2 Cache, the resident mode can be used.<br>&bull; Cache Lines marked as resident mode can only be replaced by other Cache Lines also marked as resident mode.<br>&bull; **Persistent mode is not supported yet.**|
| 4 | Disable mode | Does not enable the L2 Cache. Each read is directly from GM, and the state of existing Cache Lines remains unchanged. |

## Return Value

None

## Pipeline Type

PIPE_MTE2

## Constraints

### General Constraints

- When this API is not called on the AIC, it returns directly.
- The start address of `dst` must be 32-byte aligned (L1 Buffer alignment requirement); otherwise, an exception is triggered.
- The start address of `src` must be 1-byte aligned (Global Memory alignment requirement); otherwise, an exception is triggered.
- If this instruction overlaps with other instructions in destination addresses, synchronization instructions ([asc_sync_notify](../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../sync/intra_core_sync/asc_sync_wait.md)) must be inserted to serialize multiple instructions and prevent abnormal data.
- L1 Buffer capacity upper limit: The total L1 Buffer capacity is 512KB. The sum of the dst offset and the transfer size must not exceed the boundary; otherwise, a destination address out-of-bounds exception is triggered.
- `len_burst`, `n_burst`, `burst_src_stride`, `burst_dst_stride`, `left_padding_count`, and `right_padding_count` must satisfy the value ranges in the parameter description; otherwise, the transfer result may not meet expectations.
- When `data_select_bit` is set to true, or in the left/right padding mode (when either `left_padding_count` or `right_padding_count` is non-zero), [asc_set_gm2l1_pad](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_pad.md) must be called first to configure the padding value.

### Normal Padding Mode Constraints

- When `burst_dst_stride` is not equal to `len_burst`, `burst_dst_stride` must be 32-byte aligned; otherwise, an exception is triggered. This constraint still takes effect even if `n_burst` is 1.

### Left/Right Padding Mode Constraints

- In the left/right padding mode, `left_padding_count×sizeof(dtype) + right_padding_count×sizeof(dtype) + len_burst + pad` must be 32-byte aligned, where `pad` is the portion that needs to be padded to satisfy 32-byte alignment. The padding value is not controlled by `data_select_bit`, and [asc_set_gm2l1_pad](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_pad.md) must be called first to configure the padding value.

### Cyclic Padding Mode Constraints

- The cyclic padding mode cannot be enabled simultaneously with the left/right padding mode.
- In the cyclic padding mode, `loop1 dst stride` and `loop2 dst stride` must be 32-byte aligned. This constraint still takes effect even if the loop size is 1.

## Examples

The following example covers the three padding modes at once. All three scenarios transfer three 48-byte data blocks: in the Normal scenario, the tail of each block is padded with 16 bytes; in the Compact scenario, 16 bytes are padded only at the overall tail of the 144 bytes of valid data; in the left/right padding scenario, 4 bytes are padded on the left and 12 bytes on the right of each block. The example uses physical L1/UB addresses to pass results between the AIC and AIV, and compares the results byte by byte on the Host side.

After saving the code as `examples.asc`, it can be compiled and run through the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [`__NPU_ARCH__`](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
```

```cpp
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

#include "acl/acl.h"
#include "c_api/asc_simd.h"

namespace {
constexpr uint32_t BURST_COUNT = 3;
constexpr uint32_t BURST_BYTES = 48;
constexpr uint32_t NORMAL_STRIDE = 64;
constexpr uint32_t INPUT_BYTES = BURST_COUNT * BURST_BYTES;
constexpr uint32_t NORMAL_OUTPUT_BYTES = BURST_COUNT * NORMAL_STRIDE;
constexpr uint32_t COMPACT_OUTPUT_BYTES = 160;
constexpr uint8_t PAD_BYTE = 0xA5;
constexpr uint32_t PAD_DWORD = 0xA5A5A5A5;
constexpr uint8_t LEFT_PADDING = 4;
constexpr uint8_t RIGHT_PADDING = 12;
constexpr int64_t CROSS_CORE_FLAG_ID = 0x8;
constexpr uint64_t AIV_TO_AIC_SYNC_ID = 0x1;
constexpr uint64_t AIC_TO_AIV_SYNC_ID = 0x2;

enum class PaddingMode : uint32_t { NORMAL, COMPACT, LEFT_RIGHT };

__global__ __mix__(1, 2) void asc_copy_gm2l1_align_modes_kernel(  // __mix__: One AIC and two AIVs execute cooperatively.
    __gm__ uint8_t* output, __gm__ uint8_t* input, uint32_t mode)
{
    asc_init();
    // The AIC writes to L1 and the AIV writes to GM; cross-core shared buffers use physical addresses and cannot be mixed with array-form local buffers.
    __cbuf__ uint8_t* l1 = (__cbuf__ uint8_t*)asc_get_phy_buf_addr(0);
    __ubuf__ uint8_t* staging_ub = (__ubuf__ uint8_t*)asc_get_phy_buf_addr(0);
    __ubuf__ uint8_t* result_ub = (__ubuf__ uint8_t*)asc_get_phy_buf_addr(NORMAL_OUTPUT_BYTES);
    uint32_t output_bytes = NORMAL_OUTPUT_BYTES;

    if ASC_IS_AIV {
        const bool is_output_core = asc_get_sub_block_id() == 0;
        if (is_output_core) {
            // Initialize the physical UB on the AIV side, and notify the AIC after ensuring its MTE2 operation is complete.
            asc_copy_gm2ub(staging_ub, input, INPUT_BYTES);
            asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
            asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
            asc_sync_intra_arrive(PIPE_MTE3, AIV_TO_AIC_SYNC_ID);
        }
        asc_sync_block_arrive(PIPE_MTE3, CROSS_CORE_FLAG_ID);
        if (is_output_core) {
            output_bytes = mode == static_cast<uint32_t>(PaddingMode::COMPACT) ?
                COMPACT_OUTPUT_BYTES : NORMAL_OUTPUT_BYTES;
            asc_sync_intra_wait(PIPE_MTE3, AIC_TO_AIV_SYNC_ID);
            asc_copy_ub2gm(output, result_ub, output_bytes);
        }
    }

    if ASC_IS_AIC {
        asc_sync_intra_wait(PIPE_MTE1, AIV_TO_AIC_SYNC_ID);
        asc_sync_block_wait(PIPE_MTE1, CROSS_CORE_FLAG_ID);
        asc_set_gm2l1_pad(PAD_DWORD);
        if (mode == static_cast<uint32_t>(PaddingMode::NORMAL)) {
            // Normal: dst stride is 64B, and the tail of each 48B burst is padded with 16B using the first byte of that burst.
            asc_copy_gm2l1_align(l1, input, BURST_COUNT, BURST_BYTES, 0, 0, false,
                4, BURST_BYTES, NORMAL_STRIDE);
        } else if (mode == static_cast<uint32_t>(PaddingMode::COMPACT)) {
            // Compact: dst stride is equal to 48B; 16B is padded with 0xA5 only at the end of the overall 144B data.
            output_bytes = COMPACT_OUTPUT_BYTES;
            asc_copy_gm2l1_align(l1, input, BURST_COUNT, BURST_BYTES, 0, 0, true,
                4, BURST_BYTES, BURST_BYTES);
        } else {
            // Left/right padding: each burst is 4B left padding + 48B data + 12B right padding, forcing the use of 0xA5.
            asc_copy_gm2l1_align(l1, input, BURST_COUNT, BURST_BYTES, LEFT_PADDING, RIGHT_PADDING, false,
                4, BURST_BYTES, NORMAL_STRIDE);
        }
        // GM to L1 is executed in MTE2, and L1 to UB is executed in MTE1; cross-pipeline dependencies are established through events.
        asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        // The L1 result is read back to another physical UB and handed to the AIV to write back to GM for host verification.
        asc_copy_l12ub(result_ub, l1, 0, 1, output_bytes / 32, 0, 0);
        asc_sync_pipe(PIPE_MTE1);
        asc_sync_intra_arrive(PIPE_MTE1, AIC_TO_AIV_SYNC_ID);
    }
    asc_sync();
}

std::vector<uint8_t> MakeInput()
{
    std::vector<uint8_t> input(INPUT_BYTES);
    for (uint32_t burst = 0; burst < BURST_COUNT; ++burst) {
        for (uint32_t i = 0; i < BURST_BYTES; ++i) {
            input[burst * BURST_BYTES + i] = static_cast<uint8_t>(0x10 * (burst + 1) + i);
        }
    }
    return input;
}

std::vector<uint8_t> MakeGolden(const std::vector<uint8_t>& input, PaddingMode mode)
{
    const uint32_t output_bytes = mode == PaddingMode::COMPACT ? COMPACT_OUTPUT_BYTES : NORMAL_OUTPUT_BYTES;
    std::vector<uint8_t> golden(output_bytes, PAD_BYTE);
    for (uint32_t burst = 0; burst < BURST_COUNT; ++burst) {
        const uint32_t src_offset = burst * BURST_BYTES;
        if (mode == PaddingMode::NORMAL) {
            const uint32_t dst_offset = burst * NORMAL_STRIDE;
            std::memcpy(golden.data() + dst_offset, input.data() + src_offset, BURST_BYTES);
            std::memset(golden.data() + dst_offset + BURST_BYTES, input[src_offset], NORMAL_STRIDE - BURST_BYTES);
        } else if (mode == PaddingMode::COMPACT) {
            std::memcpy(golden.data() + src_offset, input.data() + src_offset, BURST_BYTES);
        } else {
            const uint32_t dst_offset = burst * NORMAL_STRIDE;
            std::memcpy(golden.data() + dst_offset + LEFT_PADDING, input.data() + src_offset, BURST_BYTES);
        }
    }
    return golden;
}

const char* ModeName(PaddingMode mode)
{
    return mode == PaddingMode::NORMAL ? "normal" :
        (mode == PaddingMode::COMPACT ? "compact" : "left_right");
}

bool RunMode(PaddingMode mode, const std::vector<uint8_t>& input,
    uint8_t* input_device, uint8_t* output_device)
{
    const std::vector<uint8_t> golden = MakeGolden(input, mode);
    std::vector<uint8_t> output(golden.size(), 0);
    asc_copy_gm2l1_align_modes_kernel<<<1, 0>>>(output_device, input_device, static_cast<uint32_t>(mode));
    if (aclrtSynchronizeDevice() != ACL_SUCCESS ||
        aclrtMemcpy(output.data(), output.size(), output_device, output.size(), ACL_MEMCPY_DEVICE_TO_HOST) != ACL_SUCCESS) {
        return false;
    }
    const bool passed = output == golden;
    std::cout << "RESULT mode=" << ModeName(mode) << " status=" << (passed ? "PASS" : "FAIL")
              << " output_bytes=" << output.size() << std::endl;
    return passed;
}
} // namespace

int main()
{
    const std::vector<uint8_t> input = MakeInput();
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    if (aclInit(nullptr) != ACL_SUCCESS || aclrtSetDevice(0) != ACL_SUCCESS ||
        aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST) != ACL_SUCCESS ||
        aclrtMalloc(reinterpret_cast<void**>(&output_device), NORMAL_OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST) != ACL_SUCCESS ||
        aclrtMemcpy(input_device, INPUT_BYTES, input.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE) != ACL_SUCCESS) {
        return 1;
    }
    const bool passed = RunMode(PaddingMode::NORMAL, input, input_device, output_device) &&
        RunMode(PaddingMode::COMPACT, input, input_device, output_device) &&
        RunMode(PaddingMode::LEFT_RIGHT, input, input_device, output_device);
    std::cout << "SUMMARY total=3 passed=" << (passed ? 3 : 0) << std::endl;
    aclrtFree(output_device);
    aclrtFree(input_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
<!-- end id8 -->
