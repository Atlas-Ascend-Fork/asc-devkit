---
okftype: reference.api
description: "将Global Memory数据预取到L2 Cache且不写入L1 Buffer/Unified Buffer，后续对同一GM地址搬运可命中L2 Cache，需配合asc_prefetch_stop清理未执行的预取，仅Ascend 960DT系列产品支持。"
tag:
  - roles: [data_movement]
  - operations: [prefetch]
  - traits: [cache]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/overview.md
    kind: constrained_by
    condition: "需遵循矩阵计算搬运C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1.md
    kind: related
    condition: "预取后配合实际GM->L1搬入接口使用"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md
    kind: related
    condition: "预取后配合对齐搬入接口使用"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_stop.md
    kind: related
    condition: "预取流程变化时清理未执行的预取指令"
version: ">=9.3.0"
version_changes:
  - since: "9.3.0"
    kind: capability_extended
    scope: "page"
    scope_basis: kind_default
    note: "dtype 支持新增 fp8_e8m0_t、fp8_e6m2_t。"
---
# asc_prefetch_gm2l2cache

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

## 功能说明

头文件路径为：`"c_api/cube_datamove/cube_datamove.h"`。

将Global Memory中的数据预加载到L2 Cache中，不实际搬进内核（L1 Buffer/Unified Buffer）。预加载的数据后续被核间指令访问时可命中L2 Cache，从而降低访问延迟。

本接口需与后续实际执行数据搬入的接口如[asc_copy_gm2l1](asc_copy_gm2l1.md)、[asc_copy_gm2l1_align](asc_copy_gm2l1_align.md)等接口配套使用：预取后，再对相同GM地址发起搬入指令，即可命中L2 Cache中已缓存的数据。

分块迭代场景下，若预加载流程发生变化（如提前退出迭代），可通过[asc_prefetch_stop](asc_prefetch_stop.md)删除尚未执行的预取指令，避免无效预加载占用搬运带宽和L2 Cache空间。

## 函数原型

```c
__aicore__ inline void asc_prefetch_gm2l2cache(__gm__ <dtype>* src,
                                                uint32_t burst_num,
                                                uint32_t burst_len,
                                                uint64_t burst_src_stride)
```

### dtype支持的数据类型

dtype支持的数据类型为`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。

### 典型示例

```c
// 示例：half类型数据的burst模式预取。
__aicore__ inline void asc_prefetch_gm2l2cache(__gm__ half* src,
                                                uint32_t burst_num,
                                                uint32_t burst_len,
                                                uint64_t burst_src_stride)
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| src | 输入 | 源操作数，存储位置为GM。起始地址需要按照32字节对齐。 |
| burst_num | 输入 | 预取的连续传输数据块个数。 |
| burst_len | 输入 | 预取的每个连续传输数据块的长度，单位为字节。需满足dtype字节对齐：dtype为`int16_t`、`uint16_t`、`half`、`bfloat16_t`时，burst_len必须为2的倍数；dtype为`int32_t`、`uint32_t`、`float`时，burst_len必须为4的倍数。 |
| burst_src_stride | 输入 | 源操作数相邻连续数据块的距离（前面一个数据块的头与后面一个数据块的头的间隔），单位为字节。<br>只预取1个数据块，即burst_num=1时，可以将此参数设置为0。 |

## 返回值说明

无

## 流水类型

PIPE_MTE2

## 约束说明

- 本接口Cube及Vector核均支持。
- 本接口仅将GM数据预取到L2 Cache，不写入L1 Buffer、Unified Buffer等片上存储单元，也不改变GM中的数据内容。

## 调用示例

将代码保存为`examples.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

本示例固定`M=128、K=128`（`int16_t`类型，GM中按行连续存放），源数据在AIC上先通过本接口预加载到L2 Cache，并同步发起GM到L1 Buffer的搬运；实际数据消费在AIV上通过GM到Unified Buffer的搬运完成（访问已预加载的GM地址时可命中L2 Cache），再经UB回传GM与Host侧原始输入比较，验证预加载不改变数据内容。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng examples.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

```cpp
#include <cstdint>
#include <cstdio>

#include "acl/acl.h"
#include "c_api/asc_simd.h"

constexpr uint32_t M = 128;
constexpr uint32_t K = 128;
constexpr uint32_t TOTAL = M * K;
constexpr uint32_t TOTAL_BYTES = TOTAL * sizeof(int16_t);
constexpr int64_t READY_FLAG = 11;

__global__ __mix__(1, 1) void prefetch_gm2l2cache(__gm__ int16_t* a, __gm__ int16_t* output)
{
    asc_init();
    __cbuf__ int16_t a_l1[TOTAL];
    __ubuf__ int16_t* output_ub = reinterpret_cast<__ubuf__ int16_t*>(0);

    if ASC_IS_AIC {
        // Prefetch: 将GM中的源数据预搬运至L2 Cache（不实际写入L1 Buffer/Unified Buffer）。
        // 每行为1个搬运数据块（128 * 2 = 256字节），共搬运128行（128个数据块），
        // 相邻数据块首地址的间隔为256字节。
        uint32_t burstNum = M;                          // 数据块个数：128
        uint32_t burstLen = K * sizeof(int16_t);        // 每个数据块长度：256字节
        uint64_t burstSrcStride = K * sizeof(int16_t);  // 数据块间隔：256字节
        asc_prefetch_gm2l2cache(a, burstNum, burstLen, burstSrcStride);

        // CopyIn: GM -> L1（Cube核的实际使用场景），访问被预取的GM地址时，
        // 数据会从L2 Cache中命中获取。128个数据块 x 256字节，Compact模式紧密排列。
        asc_copy_gm2l1_align(a_l1, a, M, K * sizeof(int16_t), 0, 0, false,
            asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, K * sizeof(int16_t), K * sizeof(int16_t));

        // 等待MTE2流水（预取 + GM->L1搬运）全部完成后，再通知AIV：数据已就绪
        asc_sync_pipe(PIPE_MTE2);
        asc_sync_block_arrive(PIPE_MTE2, READY_FLAG);
    }
    if ASC_IS_AIV {
        // 阻塞MTE2流水，直到AIC完成预取，保证本核随后的GM读取能命中L2 Cache
        asc_sync_block_wait(PIPE_MTE2, READY_FLAG);
        if (asc_get_sub_block_id() == 0) {
            // AIV作为实际消费者：GM -> UB（访问被预取的GM地址，命中L2 Cache）
            asc_copy_gm2ub_align(output_ub, a, TOTAL_BYTES);
            asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
            asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
            // CopyOut: UB -> GM，用于主机侧校验
            asc_copy_ub2gm_align(output, output_ub, TOTAL_BYTES);
        }
    }
    asc_sync_pipe(PIPE_ALL);
}

#define CHECK_ACL(expr)                                                                                      \
    do {                                                                                                     \
        int32_t __code = static_cast<int32_t>(expr);                                                         \
        if (__code != 0) {                                                                                   \
            fprintf(stderr, "[ERROR] %s failed at %s:%d, ret=%d\n", #expr, __FILE__, __LINE__, __code);      \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

int32_t main(int32_t argc, char* argv[])
{
    (void)argc;
    (void)argv;
    static int16_t a[TOTAL];
    static int16_t output[TOTAL];
    for (uint32_t r = 0; r < M; ++r) {
        for (uint32_t k = 0; k < K; ++k) {
            a[r * K + k] = static_cast<int16_t>((r * 31 + k * 7) % 1000 - 500);
        }
    }

    constexpr int32_t device_id = 0;
    int16_t* a_dev = nullptr;
    int16_t* output_dev = nullptr;

    CHECK_ACL(aclInit(nullptr));
    CHECK_ACL(aclrtSetDevice(device_id));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&a_dev), TOTAL_BYTES, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&output_dev), TOTAL_BYTES, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(a_dev, TOTAL_BYTES, a, TOTAL_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));

    prefetch_gm2l2cache<<<1, 0>>>(a_dev, output_dev);

    aclError ret = aclrtSynchronizeDevice();
    CHECK_ACL(aclrtMemcpy(output, TOTAL_BYTES, output_dev, TOTAL_BYTES, ACL_MEMCPY_DEVICE_TO_HOST));

    bool passed = (ret == ACL_SUCCESS);
    if (passed) {
        for (uint32_t i = 0; i < TOTAL; ++i) {
            if (a[i] != output[i]) {
                passed = false;
                break;
            }
        }
    }
    printf("M=%u K=%u asc_prefetch_gm2l2cache=%s\n", M, K, passed ? "PASS" : "FAIL");

    CHECK_ACL(aclrtFree(a_dev));
    CHECK_ACL(aclrtFree(output_dev));
    CHECK_ACL(aclrtResetDevice(device_id));
    CHECK_ACL(aclFinalize());
    return passed ? 0 : 1;
}
```
