---
okftype: reference.api
description: "在9201架构（Ascend 960DT系列产品）上将数据从Global Memory搬运到L1 Buffer，支持非32字节对齐数据搬运与左右Padding填充，可配置L2 Cache管理策略，仅在AIC上生效。"
tag:
  - roles: [data_movement]
  - operations: [load]
  - traits: [datablock_granularity, padding]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_load_aux_config/asc_set_gm2l1_pad.md
    kind: related
version: ">=9.3.0"
version_changes: []
---

# asc_copy_gm2l1_align（NPU架构版本9201）

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2 推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas 推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas 推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas 训练系列产品：不支持
<!-- end id8 -->

## 功能说明

头文件路径为：`"c_api/cube_datamove/cube_datamove.h"`。

将数据从Global Memory搬运到L1 Buffer，支持非32字节对齐搬运和左右Padding。本接口仅在AIC上执行有效。

## 函数原型

```c
__aicore__ inline void asc_copy_gm2l1_align(__cbuf__ <dst_dtype>* dst,
                                              __gm__ <src_dtype>* src,
                                              uint32_t burst_count,
                                              uint32_t burst_len,
                                              uint8_t left_padding_count,
                                              uint8_t right_padding_count,
                                              bool enable_data_select,
                                              asc_load_l2_cache_mode l2_cache_mode,
                                              uint64_t src_stride,
                                              uint32_t dst_stride);

__aicore__ inline void asc_copy_gm2l1_align(__cbuf__ <dst_dtype>* dst,
                                              __gm__ <src_dtype>* src,
                                              uint32_t burst_count,
                                              uint32_t burst_len,
                                              uint8_t left_padding_count,
                                              uint8_t right_padding_count,
                                              bool enable_data_select,
                                              bool enable_pre_load_ignore_sync,
                                              asc_load_l2_cache_mode l2_cache_mode,
                                              uint64_t src_stride,
                                              uint32_t dst_stride);
```

`src_dtype`与`dst_dtype`支持以下组合（`src_dtype`和`dst_dtype`需保持一致）：

- `src_dtype`为`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`时，`dst_dtype`支持相应相同类型。

### 函数原型典型示例

```c
// 示例：将half类型数据从GM搬运到L1 Buffer。
// half为用户可替换的固定示例类型；burst_count、burst_len、src_stride、dst_stride等为用户可调整参数。
__aicore__ inline void asc_copy_gm2l1_align(__cbuf__ half* dst,
                                              __gm__ half* src,
                                              uint32_t burst_count,
                                              uint32_t burst_len,
                                              uint8_t left_padding_count,
                                              uint8_t right_padding_count,
                                              bool enable_data_select,
                                              bool enable_pre_load_ignore_sync,
                                              asc_load_l2_cache_mode l2_cache_mode,
                                              uint64_t src_stride,
                                              uint32_t dst_stride);

__aicore__ inline void asc_copy_gm2l1_align(__cbuf__ half* dst,
                                              __gm__ half* src,
                                              uint32_t burst_count,
                                              uint32_t burst_len,
                                              uint8_t left_padding_count,
                                              uint8_t right_padding_count,
                                              bool enable_data_select,
                                              asc_load_l2_cache_mode l2_cache_mode,
                                              uint64_t src_stride,
                                              uint32_t dst_stride);
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 含义 |
|---|---|---|
| dst | 输出 | 目的操作数，存储位置为L1 Buffer。起始地址需32字节对齐。 |
| src | 输入 | 源操作数，存储位置为Global Memory。起始地址需1字节对齐。 |
| burst_count | 输入 | 搬运的数据块个数。取值范围为$[1, 2^{21}-1]$，超出取值范围属于未定义行为，搬运结果不符合预期。 |
| burst_len | 输入 | 每个数据块的长度，单位为字节。取值范围为$[1, 2^{21}-1]$，需满足`src_dtype`字节对齐，超出取值范围属于未定义行为。 |
| left_padding_count | 输入 | 每个数据块左侧填充的元素个数。填充字节数需满足$\mathrm{left\_padding\_count} \times \operatorname{sizeof}(\mathit{src\_dtype}) \le 32$。 |
| right_padding_count | 输入 | 每个数据块右侧填充的元素个数。填充字节数需满足$\mathrm{right\_padding\_count} \times \operatorname{sizeof}(\mathit{src\_dtype}) \le 32$。 |
| enable_data_select | 输入 | 填充数据来源选择。`false`表示使用数据块首元素，`true`表示使用预先配置的填充值。 |
| enable_pre_load_ignore_sync | 输入 | 是否开启预加载忽略同步功能。`false`表示关闭，`true`表示开启。开启前需确保本次搬运与前序访问相同地址的指令不存在数据依赖，否则属于未定义行为。 |
| l2_cache_mode | 输入 | 配置源端Global Memory数据在L2 Cache中的管理策略，类型和取值说明请参见[asc_load_l2_cache_mode](../../defs/enum/asc_load_l2_cache_mode.md)。 |
| src_stride | 输入 | 源端相邻数据块起始地址之间的间隔，单位为字节。取值范围为$[0, 2^{40}-1]$，超出取值范围属于未定义行为。 |
| dst_stride | 输入 | 目的端相邻数据块起始地址之间的间隔，单位为字节。取值范围为$[1, 2^{21}-1]$，超出取值范围属于未定义行为。当`dst_stride`不等于`burst_len`时，需满足32字节对齐，否则触发异常。 |

## 返回值说明

无

## 流水类型

PIPE_MTE2

## 约束说明

- 本接口非AIC调用直接返回。
- `burst_count`、`burst_len`和`dst_stride`超出取值范围属于未定义行为，搬运结果不符合预期。
- `src_stride`超出取值范围属于未定义行为，搬运结果不符合预期。
- 当`dst_stride`不等于`burst_len`时，`dst_stride`需满足32字节对齐，否则触发异常。
- `enable_data_select`设置为`true`或使用左右Padding时，需先调用[asc_set_gm2l1_pad](../cube_load_aux_config/asc_set_gm2l1_pad.md)配置填充值。
- 开启`enable_pre_load_ignore_sync`前，需确保本次搬运与前序访问相同地址的指令不存在数据依赖，否则属于未定义行为。
- `dst`偏移量与搬运大小之和不可超出L1 Buffer容量，否则属于未定义行为。

## 调用示例

将代码保存为`examples.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

本示例分别以Normal、Compact和左右填充三种方式，将3个48B的`uint8_t`数据块从GM搬入L1 Buffer。Normal和左右填充方式均输出192B，Compact方式输出160B。AIC将L1结果搬到AIV的UB，AIV写回GM，供Host逐字节校验。示例最多使用192B L1 Buffer。AIV的输入暂存从UB偏移0开始，占144B，结果区从偏移192B开始，最多占192B。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng examples.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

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
constexpr uint8_t LEFT_PADDING = 4;
constexpr uint8_t RIGHT_PADDING = 12;
constexpr int64_t CROSS_CORE_FLAG_ID = 0x8;
constexpr uint64_t AIV_TO_AIC_SYNC_ID = 0x1;
constexpr uint64_t AIC_TO_AIV_SYNC_ID = 0x2;

enum class PaddingMode : uint32_t { NORMAL, COMPACT, LEFT_RIGHT };

__global__ __mix__(1, 1) void asc_copy_gm2l1_align_modes_kernel(
    __gm__ uint8_t* output, __gm__ uint8_t* input, uint32_t mode)
{
    asc_init();
    // AIC写L1、AIV写GM；跨核共享缓冲区使用物理地址，不能与数组形式的局部缓冲区混用。
    __cbuf__ uint8_t* l1 = (__cbuf__ uint8_t*)asc_get_phy_buf_addr(0);
    __ubuf__ uint8_t* staging_ub = (__ubuf__ uint8_t*)asc_get_phy_buf_addr(0);
    __ubuf__ uint8_t* result_ub = (__ubuf__ uint8_t*)asc_get_phy_buf_addr(NORMAL_OUTPUT_BYTES);
    uint32_t output_bytes = NORMAL_OUTPUT_BYTES;

    if ASC_IS_AIV {
        const bool is_output_core = asc_get_sub_block_id() == 0;
        if (is_output_core) {
            // 初始化AIV侧物理UB，并确保其MTE2操作完成后再通知AIC。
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
        uint8_t PAD_VALUE = 0xA5;
        asc_set_gm2l1_pad(*reinterpret_cast<uint8_t*>(&PAD_VALUE));
        if (mode == static_cast<uint32_t>(PaddingMode::NORMAL)) {
            // Normal：dst stride为64B，每个48B burst尾部用该burst首字节填充16B。
            asc_copy_gm2l1_align(l1, input, BURST_COUNT, BURST_BYTES, 0, 0, false, false,
                asc_load_l2_cache_mode::NOTALLOC_KEEP, BURST_BYTES, NORMAL_STRIDE);
        } else if (mode == static_cast<uint32_t>(PaddingMode::COMPACT)) {
            // Compact：dst stride等于48B；仅在144B整体数据末尾用0xA5填充16B。
            output_bytes = COMPACT_OUTPUT_BYTES;
            asc_copy_gm2l1_align(l1, input, BURST_COUNT, BURST_BYTES, 0, 0, true, false,
                asc_load_l2_cache_mode::NOTALLOC_KEEP, BURST_BYTES, BURST_BYTES);
        } else {
            // 左右填充：每个burst为4B左填充 + 48B数据 + 12B右填充，强制使用0xA5。
            asc_copy_gm2l1_align(l1, input, BURST_COUNT, BURST_BYTES, LEFT_PADDING, RIGHT_PADDING, false, false,
                asc_load_l2_cache_mode::NOTALLOC_KEEP, BURST_BYTES, NORMAL_STRIDE);
        }
        // GM到L1在MTE2执行，L1到UB在MTE1执行；通过事件建立跨流水依赖。
        asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        // L1结果回读到另一个物理UB，交由AIV写回GM进行主机校验。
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
    int passed_count = 0;
    passed_count += RunMode(PaddingMode::NORMAL, input, input_device, output_device);
    passed_count += RunMode(PaddingMode::COMPACT, input, input_device, output_device);
    passed_count += RunMode(PaddingMode::LEFT_RIGHT, input, input_device, output_device);
    std::cout << "SUMMARY total=3 passed=" << passed_count << std::endl;
    aclrtFree(output_device);
    aclrtFree(input_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed_count == 3 ? 0 : 1;
}
```
