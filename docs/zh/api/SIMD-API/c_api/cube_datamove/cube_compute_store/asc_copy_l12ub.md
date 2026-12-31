---
okftype: reference.api
description: "将 L1 Buffer 数据按连续数据块个数、块长度与源/目间隔搬运到 Unified Buffer，搬运时格式与内容保持不变，仅在 AIC 上执行。3510可指定目的 Vector Core。"
tag:
  - roles: [data_movement]
  - operations: [copy]
  - traits: [aligned_transfer]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/sync/overview.md
    kind: requires
    condition: "与其它指令存在数据依赖时需插入同步指令串行化"
version: ">=9.1.0"
version_changes:
  - since: "9.2.0"
    kind: parameter_changed
    scope: "param:sub_blockid"
    scope_basis: resolved
    note: "sub_blockid 由 bool 调整为 int8_t，取值 0 选择 AIV0、1 选择 AIV1；该调整仅涉及 Ascend 950PR&950DT 原型，9.1.0 的 bool 形式不再出现在当前 include 声明中。"
  - since: "9.2.0"
    kind: parameter_changed
    scope: "param:burst_count"
    scope_basis: resolved
    note: "搬运参数名与含义对齐：9.1.0 的 n_burst 改为 burst_count、len_burst 改为 burst_len（单位仍为 32 字节），参数类型与取值范围不变；Release Notes CANN_9_2_0 记录为「其余搬运参数名称同步调整为与功能含义一致的 burst_count 和 burst_len」。"
---
# asc_copy_l12ub

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：不支持
<!-- end id8 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/cube_datamove/cube_compute_store/asc_copy_l12ub_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/cube_datamove/cube_datamove.h"`。

将数据从L1 Buffer搬运到Unified Buffer（UB），按数据块个数、单个数据块长度以及源/目间隔实现连续与非连续搬运。数据搬运时格式和内容保持不变。

本接口仅在AIC上执行有效。

## 函数原型

```c
__aicore__ inline void asc_copy_l12ub(__ubuf__ void* dst_addr,
                                      __cbuf__ void* src_addr,
                                      int8_t sub_blockid,
                                      uint16_t burst_count,
                                      uint16_t burst_len,
                                      uint16_t src_gap,
                                      uint16_t dst_gap)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst_addr | 输出 | 目的操作数，存储位置为UB。目的地址需32字节对齐。 |
| src_addr | 输入 | 源操作数，存储位置为L1 Buffer。源地址需32字节对齐。 |
| sub_blockid | 输入 | <!-- npu="960" id9 -->未启用[mix(1, 2)算子兼容模式](../../../../../guide/cross_gen_migration_guide/9201_arch_migration/3510_to_9201_guide/aic_aiv_ratio_migration.md)时，Ascend 960DT系列产品忽略此参数；启用兼容模式时，通过此参数选择目标Vector Core：<br>&nbsp;&nbsp;&bull; `0`：AIV0；<br>&nbsp;&nbsp;&bull; `1`：AIV1。<br><!-- end id9 --><!-- npu="950" id10 -->Ascend 950PR&950DT系列产品通过此参数选择目的Vector Core：<br>&nbsp;&nbsp;&bull; `0`：AIV0；<br>&nbsp;&nbsp;&bull; `1`：AIV1。<!-- end id10 --> |
| burst_count | 输入 | 待搬运的连续数据块个数。取值范围 [1, 4095]。 |
| burst_len | 输入 | 每个连续数据块的长度，单位32字节。取值范围 [1, 65535]。 |
| src_gap | 输入 | 源操作数（L1 Buffer）相邻两次搬运之间的间隔，单位32字节，从上一次搬运结束位置到下一次搬运起始位置。取值范围 [0, 65535]。 |
| dst_gap | 输入 | 目的操作数（UB）相邻两次搬运之间的间隔，单位32字节，从上一次搬运结束位置到下一次搬运起始位置。取值范围 [0, 65535]。 |

## 返回值说明

无

## 流水类型

PIPE_MTE1

## 约束说明

- 本接口非AIC调用直接返回。
<!-- npu="960" id16 -->
- 针对Ascend 960DT系列产品，本接口仅适用于Mix算子场景。未启用[mix(1, 2)算子兼容模式](../../../../../guide/cross_gen_migration_guide/9201_arch_migration/3510_to_9201_guide/aic_aiv_ratio_migration.md)时，Cube核与Vector核的数量比必须为1:1，函数执行空间限定符为`__mix__(1, 1)`。
- 针对Ascend 960DT系列产品，启用[mix(1, 2)算子兼容模式](../../../../../guide/cross_gen_migration_guide/9201_arch_migration/3510_to_9201_guide/aic_aiv_ratio_migration.md)后，9201架构通过软仿方式兼容`__mix__(1, 2)`类型算子。由于兼容模式存在性能损失，若追求最佳性能，建议按照9201原生架构的1:1核配比进行算子改写。
<!-- end id16 -->
<!-- npu="950" id15 -->
- 针对Ascend 950PR&950DT系列产品，本接口仅适用于Mix算子场景，且仅支持Cube核数与Vector核数比例为**1:2**的配置，执行空间修饰符为`__mix__(1,2)`。
<!-- end id15 -->
- dst_addr起始地址需32字节对齐（UB对齐要求），否则会导致搬运异常。
- src_addr起始地址需32字节对齐（L1 Buffer对齐要求），否则会导致搬运异常。
- 如果本指令与其他指令存在数据依赖，需要插入[同步指令](../../sync/overview.md#同步控制概述)，保证多个指令串行化，防止出现异常数据。
- L1 Buffer容量上限：L1 Buffer总容量512KB，src偏移量与搬运大小之和不可超过L1 Buffer容量，否则触发读溢出异常。
<!-- npu="960" id11 -->
- UB容量上限：针对Ascend 960DT系列产品，UB总容量为384KB，默认预留6KB SIMD VF栈与2KB Ascend C预留空间后可用376KB；SIMD与SIMT混编时再划分32KB~128KB作Data Cache，可用容量进一步减少。dst偏移量与搬运大小之和不可超过实际可用容量，否则触发写溢出异常。
<!-- end id11 -->

<!-- npu="950" id12 -->
- UB容量上限：针对Ascend 950PR&950DT系列产品，UB总容量为256KB，默认预留6KB SIMD VF栈与2KB Ascend C预留空间后可用248KB；SIMD与SIMT混编时再划分32KB~128KB作Data Cache，可用容量进一步减少。dst偏移量与搬运大小之和不可超过实际可用容量，否则触发写溢出异常。
<!-- end id12 -->
- `burst_count`、`burst_len`、`src_gap`、`dst_gap`取值需满足参数说明中取值范围，不满足导致搬运结果不符合预期。
<!-- npu="960" id13 -->
- 针对Ascend 960DT系列产品，未启用[mix(1, 2)算子兼容模式](../../../../../guide/cross_gen_migration_guide/9201_arch_migration/3510_to_9201_guide/aic_aiv_ratio_migration.md)时，`sub_blockid`为无效配置。
<!-- end id13 -->

## 调用示例

将代码保存为`examples.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

本示例使用`M=N=K=128`，将128×128个`uint8_t`元素从GM搬入L1 Buffer，再通过本接口搬至UB并回传GM，与Host侧输入进行比较。

<!-- npu="950" id14 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id14 -->

```cpp
#include <cstdint>
#include <cstdio>
#include <vector>
#include "acl/acl.h"
#include "c_api/asc_simd.h"

namespace {
constexpr uint32_t M = 128;
constexpr uint32_t N = 128;
constexpr uint32_t K = 128;
constexpr uint32_t BYTES = M * N;
constexpr int64_t READY_FLAG = 11;

__global__ __mix__(1, 2) void CopyL12ubKernel(__gm__ uint8_t* input, __gm__ uint8_t* output)
{
    asc_init();
    __cbuf__ uint8_t l1[BYTES];
    __ubuf__ uint8_t* ub = reinterpret_cast<__ubuf__ uint8_t*>(0);
    if ASC_IS_AIC {
        // 将GM输入搬入L1 Buffer，等待搬入完成后再搬至AIV0的UB。
        asc_copy_gm2l1(l1, input, 1, BYTES / 32, asc_channel_pad_mode::NONE, 0, 0);
        asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_copy_l12ub(ub, l1, 0, 1, BYTES / 32, 0, 0);
        asc_sync_pipe(PIPE_MTE1);
        asc_sync_block_arrive(PIPE_MTE1, READY_FLAG);
    }
    if ASC_IS_AIV {
        // 等待AIC写入UB，再由目标Vector Core将结果回传GM。
        asc_sync_block_wait(PIPE_MTE3, READY_FLAG);
        if (asc_get_sub_block_id() == 0) {
            asc_copy_ub2gm_align(output, ub, BYTES);
        }
    }
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(BYTES), output(BYTES);
    for (uint32_t i = 0; i < BYTES; ++i)
        input[i] = static_cast<uint8_t>(i % 251);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t *inputDevice = nullptr, *outputDevice = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&inputDevice), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&outputDevice), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(inputDevice, BYTES, input.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    CopyL12ubKernel<<<1, 0>>>(inputDevice, outputDevice);
    const aclError ret = aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BYTES, outputDevice, BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed = ret == ACL_SUCCESS && input == output;
    std::printf("M=%u N=%u K=%u asc_copy_l12ub=%s\n", M, N, K, passed ? "PASS" : "FAIL");
    aclrtFree(inputDevice);
    aclrtFree(outputDevice);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
