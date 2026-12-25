---
okftype: reference.api
description: "将矩阵数据从Global Memory预取到L2 Cache并执行ND->NZ（NCHW->NC1HWC0/NCHW->C1HWNC0）格式转换，仅缓存到L2 Cache不写入L1 Buffer，需配合asc_copy_gm2l1_nd2nz与asc_prefetch_stop使用，仅Cube核、仅Ascend 960DT系列产品支持。"
tag:
  - roles: [data_movement]
  - operations: [prefetch]
  - traits: [cache]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/overview.md
    kind: constrained_by
    condition: "需遵循矩阵计算搬运C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz.md
    kind: related
    condition: "预取后配合实际GM->L1的ND转NZ搬入接口使用"
  - path: docs/zh/api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_fractal_intro/key_fractal_format_details.md
    kind: related
    condition: "ND/NZ矩阵分形存储格式说明"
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
# asc_prefetch_gm2l2cache_nd2nz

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

将矩阵数据从Global Memory预加载到L2 Cache中，在此过程中执行ND->NZ/NCHW->NC1HWC0/NCHW->C1HWNC0操作。仅预加载到L2 Cache，不实际搬进L1 Buffer。本接口需与实际执行GM->L1 Buffer搬入的[asc_copy_gm2l1_nd2nz](asc_copy_gm2l1_nd2nz.md)等接口配套使用，后续以相同搬运形式对相同GM地址发起实际搬入时，可命中L2 Cache中已完成转换的数据，降低访问延迟。本接口仅Cube核支持。

GM中的数据以ND类型存储；预加载后在L2 Cache中以NZ形式缓存。ND、NZ等矩阵分形存储格式的定义及转换说明请参见[关键分形格式详解](../../../basic_api/cube_compute_ISASI/cube_compute_fractal_intro/key_fractal_format_details.md)。

ND->NZ的搬运形式参考[asc_copy_gm2l1_nd2nz](asc_copy_gm2l1_nd2nz.md)。

分块迭代场景下，若预加载流程发生变化（如提前退出迭代），可通过[asc_prefetch_stop](asc_prefetch_stop.md)删除尚未执行的预取指令，避免无效预加载占用搬运带宽和L2 Cache空间。

## 函数原型

```c
__aicore__ inline void asc_prefetch_gm2l2cache_nd2nz(__gm__ <dtype>* src,
                                                      uint64_t loop1_src_stride,
                                                      uint16_t n_value,
                                                      uint32_t d_value,
                                                      uint64_t loop4_src_stride)
```

### dtype支持的数据类型

dtype支持的数据类型为`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。

### 典型示例

```c
// 示例：half类型数据的ND2NZ模式预取。
__aicore__ inline void asc_prefetch_gm2l2cache_nd2nz(__gm__ half* src,
                                                      uint64_t loop1_src_stride,
                                                      uint16_t n_value,
                                                      uint32_t d_value,
                                                      uint64_t loop4_src_stride)
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| src | 输入 | 源操作数，存储位置为GM。起始地址需要按照1字节对齐。 |
| loop1_src_stride | 输入 | 源矩阵相邻行起始地址之间的偏移，单位为字节。取值范围：[0, $2^{40}-1$]。 |
| n_value | 输入 | 源矩阵中ND矩阵的行数，单位为元素，取值范围：[1, 65535]。 |
| d_value | 输入 | 源矩阵中ND矩阵的列数，单位为元素，取值范围：[1, $2^{21}-1$]。 |
| loop4_src_stride | 输入 | 源矩阵相邻ND矩阵起始地址间的偏移，单位为字节。取值范围：[0, $2^{40}-1$]。<br>&nbsp;&nbsp;&nbsp;&bull; 源矩阵ND矩阵个数为1时，此参数无意义，设置为0即可。<br>&nbsp;&nbsp;&nbsp;&bull; 源矩阵ND矩阵个数大于1时，当`loop4_src_stride = 0`时，表示重复预取源矩阵的第一个ND矩阵。 |

## 返回值说明

无

## 流水类型

PIPE_MTE2

## 约束说明

- 本接口仅Cube核支持。
- 本接口仅将GM数据预取到L2 Cache，不写入L1 Buffer等片上存储单元，也不改变GM中的数据内容。

## 调用示例

将代码保存为`examples.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

本示例固定`M=128、K=128`（`half`类型），源矩阵在GM中按ND格式存放（128×128（行×列）的行主序矩阵，每行128个元素连续存放）。在Cube核（AIC）上先通过本接口将ND矩阵预加载到L2 Cache（预加载过程中执行ND->NZ格式转换并以NZ分形缓存），随后发起GM到L1 Buffer的ND->NZ搬运以命中L2 Cache；将NZ数据作为A矩阵与同尺寸的`half`单位阵B执行Matrix Multiply，借助单位阵不改变矩阵内容的特性，验证ND->NZ转换后被正确解析的矩阵内容，最终经`asc_copy_l0c2gm`输出，与Host侧Golden结果（源矩阵本身）比较。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng examples.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

```cpp
#include <cstdint>
#include <cstdio>
#include <vector>
#include "acl/acl.h"
#include "c_api/asc_simd.h"

constexpr uint32_t M = 128, K = 128; // 源数据为ND格式：N维共M行，每行K个D维元素
constexpr uint32_t N = K;            // B为N x K单位阵，使C = A，从而在数值上验证ND->NZ结果
constexpr uint32_t TOTAL = M * K;
constexpr uint32_t CUBE_BLOCK = 16;

__global__ __cube__ void PrefetchGm2l2cacheNd2nzKernel(__gm__ half* a, __gm__ half* b, __gm__ float* output)
{
    asc_init();
    __cbuf__ half a_l1[M * K];
    __cbuf__ half b_l1[N * K];
    __ca__ half a_l0[M * K];
    __cb__ half b_l0[K * N];
    __cc__ float c_l0[M * N];
    if ASC_IS_AIC {
        // 1. 先设置NZ形状参数（预取与CopyIn共用同一形状）
        asc_set_gm2l1_nz_para(1, 1, M, 0);
        // 2. Prefetch: 把GM中的ND数据预取到L2 Cache，预取过程会执行ND->NZ格式转换，
        //    以NZ格式暂存，供后续从GM到L1 Buffer的实际搬运使用。
        //    源数据按ND格式摆放（N维共M行，每行K个D维元素），相邻行起始地址步进256字节
        uint64_t loop1SrcStride = K * sizeof(half); // ND数据相邻行起始地址步进，256字节
        uint16_t nValue = M;                        // ND数据N维总数128
        uint32_t dValue = K;                        // ND数据D维总数128
        uint64_t loop4SrcStride = 0;                // 单次预取1个ND矩阵，步进为0
        asc_prefetch_gm2l2cache_nd2nz(a, loop1SrcStride, nValue, dValue, loop4SrcStride);

        // 3. CopyIn: GM -> L1，通过asc_copy_gm2l1_nd2nz接口执行同样的ND->NZ格式转换，
        //    读取模式与预取一致，优先命中L2 Cache中已转换的NZ摆放数据
        asc_copy_gm2l1_nd2nz(a_l1, a, K * sizeof(half), asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM,
            M, K, 0, false);
        // B为N x K单位阵，同样按ND->NZ装入L1
        asc_set_gm2l1_nz_para(1, 1, N, 0);
        asc_copy_gm2l1_nd2nz(b_l1, b, K * sizeof(half), asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM,
            N, K, 0, false);
        asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        // 4. L1中的NZ数据装入L0A/L0B
        asc_copy_l12l0a(a_l0, a_l1, 0, 0, M / CUBE_BLOCK, K / CUBE_BLOCK, M / CUBE_BLOCK, M / CUBE_BLOCK);
        asc_copy_l12l0b(b_l0, b_l1, 0, 0, N / CUBE_BLOCK, K / CUBE_BLOCK, N / CUBE_BLOCK, N / CUBE_BLOCK);
        asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);
        // 5. mmad: C[m][n] = sum_k A[m][k] * B[n][k]，B为单位阵 => C = A = 源数据
        asc_mmad(c_l0, a_l0, b_l0, M, K, N, asc_unit_flag_mode::DISABLE, true, false, true);
        asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
        // 6. CopyOut: L0C -> GM，NZ->ND，float直存
        asc_set_l0c_copy_nz_para(1, 0, 0);
        asc_copy_l0c2gm(output, c_l0, N, M, N, M, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
            asc_unit_flag_mode::DISABLE, asc_quant_mode::NoQuant, asc_relu_pre_mode::NONE,
            false, true, false, false);
    }
    asc_sync_pipe(PIPE_ALL);
}

static uint16_t ToHalfBits(int32_t v)
{
    if (v == 0) {
        return 0x0000;
    }
    const uint16_t sign = (v < 0) ? 0x8000 : 0x0000;
    const uint32_t m = (v < 0) ? static_cast<uint32_t>(-v) : static_cast<uint32_t>(v);
    uint32_t e = 0;
    while ((m >> e) > 1) {
        ++e;
    }
    const uint32_t mant = (m - (1u << e)) << (10 - e);
    return static_cast<uint16_t>(sign | ((e + 15) << 10) | mant);
}

int main()
{
    std::vector<int32_t> aVal(TOTAL);
    std::vector<uint16_t> aBits(TOTAL);
    std::vector<uint16_t> bBits(N * K);
    std::vector<float> golden(TOTAL);
    std::vector<float> output(TOTAL);
    // 源数据按ND格式存放：N维共M行，每行K个D维元素，数值公式沿用原样例
    for (uint32_t n = 0; n < M; ++n) {
        for (uint32_t d = 0; d < K; ++d) {
            const int32_t v = static_cast<int32_t>((n * 31 + d * 7) % 1000) - 500;
            aVal[n * K + d] = v;
            aBits[n * K + d] = ToHalfBits(v);
        }
    }
    // B为单位阵：B[n][k] = (n == k) ? 1 : 0
    for (uint32_t n = 0; n < N; ++n) {
        for (uint32_t k = 0; k < K; ++k) {
            bBits[n * K + k] = ToHalfBits(n == k ? 1 : 0);
        }
    }
    // ND->NZ语义：L1中NZ数据对应逻辑矩阵A[m][k] = a[m*K + k]（源数据本身，不转置），
    // 单位阵mmad后C[m][n] = A[m][n]，故输出out[m*K + n] = a[m*K + n]
    for (uint32_t m = 0; m < M; ++m) {
        for (uint32_t n = 0; n < N; ++n) {
            golden[m * K + n] = static_cast<float>(aVal[m * K + n]);
        }
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    half *ad = nullptr, *bd = nullptr;
    float* od = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&ad), aBits.size() * sizeof(uint16_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&bd), bBits.size() * sizeof(uint16_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&od), output.size() * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(ad, aBits.size() * sizeof(uint16_t), aBits.data(), aBits.size() * sizeof(uint16_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(bd, bBits.size() * sizeof(uint16_t), bBits.data(), bBits.size() * sizeof(uint16_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    PrefetchGm2l2cacheNd2nzKernel<<<1, 0>>>(ad, bd, od);
    const aclError ret = aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(float), od, output.size() * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);
    size_t matchCnt = 0;
    for (size_t i = 0; i < output.size(); ++i) {
        if (output[i] == golden[i]) {
            ++matchCnt;
        }
    }
    const bool passed = ret == ACL_SUCCESS && matchCnt == output.size();
    std::printf("ret=%d match=%zu/%zu\n", static_cast<int32_t>(ret), matchCnt, output.size());
    std::printf("M=%u K=%u asc_prefetch_gm2l2cache_nd2nz=%s\n", M, K, passed ? "PASS" : "FAIL");
    aclrtFree(ad);
    aclrtFree(bd);
    aclrtFree(od);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
