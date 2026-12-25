---
okftype: reference.api
description: "在9201架构（Ascend 960DT系列产品）上将源端ND格式数据搬运到L1 Buffer并转换为Nz分形排布，适用于将卷积场景的NHWC（ND）格式转换为NC1HWC0格式，调用前需通过asc_set_gm2l1_nz_para配置目的Nz矩阵步长和ND矩阵搬运个数，仅在AIC上生效。"
tag:
  - roles: [data_movement]
  - operations: [load]
  - traits: [format_conversion]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_load_aux_config/asc_set_gm2l1_nz_para.md
    kind: related
version: ">=9.3.0"
version_changes: []
---

# asc_copy_gm2l1_nd2nz（NPU架构版本9201）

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

将数据从Global Memory搬运到L1 Buffer，并在搬运过程中将源端按N维连续排布的ND格式数据转换为L1 Buffer侧的Nz分形排布。该接口也适用于将卷积场景的NHWC（ND）格式转换为NC1HWC0格式。

调用本接口前，需通过[asc_set_gm2l1_nz_para](../cube_load_aux_config/asc_set_gm2l1_nz_para.md)配置目的Nz矩阵步长和ND矩阵搬运个数。

本接口仅在AIC上执行有效。

## 函数原型

```c
__aicore__ inline void asc_copy_gm2l1_nd2nz(__cbuf__ <dst_dtype>* dst,
                                              __gm__ <src_dtype>* src,
                                              uint64_t src_d_value,
                                              asc_load_l2_cache_mode l2_cache_mode,
                                              uint16_t n_value,
                                              uint32_t d_value,
                                              uint64_t src_nd_matrix_stride,
                                              bool enable_small_c0);

__aicore__ inline void asc_copy_gm2l1_nd2nz(__cbuf__ <dst_dtype>* dst,
                                              __gm__ <src_dtype>* src,
                                              uint64_t src_d_value,
                                              asc_load_l2_cache_mode l2_cache_mode,
                                              uint16_t n_value,
                                              uint32_t d_value,
                                              uint64_t src_nd_matrix_stride,
                                              bool enable_small_c0,
                                              bool enable_pre_load_ignore_sync);
```

`src_dtype`与`dst_dtype`支持以下组合（`src_dtype`和`dst_dtype`需保持一致）：

- `src_dtype`为`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`时，`dst_dtype`支持相应相同类型。

### 函数原型典型示例

```c
// 示例：将half类型ND矩阵从GM搬运到L1 Buffer并转换为Nz格式。
// half为用户可替换的固定示例类型；n_value、d_value、src_d_value等为用户可调整参数。
__aicore__ inline void asc_copy_gm2l1_nd2nz(__cbuf__ half* dst,
                                              __gm__ half* src,
                                              uint64_t src_d_value,
                                              asc_load_l2_cache_mode l2_cache_mode,
                                              uint16_t n_value,
                                              uint32_t d_value,
                                              uint64_t src_nd_matrix_stride,
                                              bool enable_small_c0,
                                              bool enable_pre_load_ignore_sync);

__aicore__ inline void asc_copy_gm2l1_nd2nz(__cbuf__ half* dst,
                                              __gm__ half* src,
                                              uint64_t src_d_value,
                                              asc_load_l2_cache_mode l2_cache_mode,
                                              uint16_t n_value,
                                              uint32_t d_value,
                                              uint64_t src_nd_matrix_stride,
                                              bool enable_small_c0);
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 含义 |
|---|---|---|
| dst | 输出 | 目的操作数，存储位置为L1 Buffer。起始地址需32字节对齐。 |
| src | 输入 | 源操作数，存储位置为Global Memory。起始地址需1字节对齐。 |
| src_d_value | 输入 | 源矩阵相邻行起始地址之间的偏移，单位为字节。取值范围为$[0, 2^{40}-1]$，超出取值范围属于未定义行为。 |
| l2_cache_mode | 输入 | 配置源端Global Memory数据在L2 Cache中的管理策略，类型为[asc_load_l2_cache_mode](../../defs/enum/asc_load_l2_cache_mode.md)，具体取值及含义请参见该枚举说明。 |
| n_value | 输入 | 单个ND矩阵的行数，单位为元素。取值范围为$[1, 65535]$，超出取值范围属于未定义行为。 |
| d_value | 输入 | 单个ND矩阵的列数，单位为元素。取值范围为$[1, 2^{21}-1]$。当$d\_value \times \operatorname{sizeof}(\mathit{src\_dtype})$不满足32字节对齐时，硬件在目的矩阵中自动补0至32字节对齐。超出取值范围属于未定义行为。 |
| src_nd_matrix_stride | 输入 | 源端相邻ND矩阵起始地址之间的偏移，单位为字节。取值范围为$[0, 2^{40}-1]$。搬运一个ND矩阵时设置为0；搬运多个ND矩阵且设置为0时，将重复读取第一个ND矩阵。超出取值范围属于未定义行为。 |
| enable_small_c0 | 输入 | SmallC0模式开关。`false`表示按标准Nz格式的C0（32字节）排布，`true`表示开启SmallC0模式。开启时需满足`d_value <= 4`，否则属于未定义行为。 |
| enable_pre_load_ignore_sync | 输入 | 是否开启预加载忽略同步功能。`false`表示关闭，`true`表示开启。开启前需确保本次搬运与前序访问相同地址的指令不存在数据依赖，否则属于未定义行为。 |

## 返回值说明

无

## 流水类型

PIPE_MTE2

## 约束说明

- 本接口非AIC调用直接返回。
- 调用本接口前，需先调用[asc_set_gm2l1_nz_para](../cube_load_aux_config/asc_set_gm2l1_nz_para.md)配置目的Nz矩阵步长与ND矩阵搬运个数。
- `dst`起始地址需32字节对齐，`src`起始地址需1字节对齐，不满足属于未定义行为。
- `src_d_value`和`src_nd_matrix_stride`超出取值范围属于未定义行为，搬运结果不符合预期。
- `n_value`或`d_value`超出取值范围属于未定义行为，搬运结果不符合预期。
- `enable_small_c0`设置为`true`时需满足`d_value <= 4`，否则属于未定义行为。
- 开启`enable_pre_load_ignore_sync`前，需确保本次搬运与前序访问相同地址的指令不存在数据依赖，否则属于未定义行为。
- `dst`偏移量与搬运大小之和不可超出L1 Buffer容量，否则属于未定义行为。

## 调用示例

将代码保存为`examples.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

本示例占用32KB L1 Buffer、16KB L0A Buffer、16KB L0B Buffer和64KB L0C Buffer，使用`EVENT_ID0`完成流水同步，并通过MMAD矩阵乘法闭环验证搬运结果的正确性。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng examples.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t ASC_L0C_COPY_NZ_PARA_SRC_SHIFT = 16;
constexpr uint8_t ASC_L0C_COPY_NZ_PARA_DST_SHIFT = 32;

__aicore__ inline void asc_set_gm2l1_nz_para(uint16_t matrix_num,
                                             uint16_t dst_nz_n_stride,
                                             uint16_t dst_nz_c0_stride,
                                             uint16_t dst_nz_matrix_stride)
{
    if ASC_IS_AIC {
        uint64_t config = (static_cast<uint64_t>(dst_nz_matrix_stride) << 48) |
                          (static_cast<uint64_t>(dst_nz_c0_stride) << 32) |
                          (static_cast<uint64_t>(dst_nz_n_stride) << 16) |
                          static_cast<uint64_t>(matrix_num);
        set_mte2_nz_para(config);
    }
}

__aicore__ inline void asc_set_l0c_copy_nz_para(uint16_t matrix_num,
                                                uint16_t src_nz_matrix_stride,
                                                uint32_t dst_matrix_stride)
{
    if ASC_IS_AIC {
        uint64_t config = (static_cast<uint64_t>(dst_matrix_stride)
                           << ASC_L0C_COPY_NZ_PARA_DST_SHIFT) |
                          (static_cast<uint64_t>(src_nz_matrix_stride)
                           << ASC_L0C_COPY_NZ_PARA_SRC_SHIFT) |
                          matrix_num;
        set_loop3_para(config);
    }
}

constexpr uint16_t M = 128, K = 128, N = 128;
constexpr uint32_t CUBE_M = 16, CUBE_K = 32;
constexpr uint32_t ELEMENTS = M * N;

__global__ __cube__ void AscCopyGm2l1Nd2nzKernel(__gm__ int8_t* a, __gm__ int8_t* b,
    __gm__ int32_t* output)
{
    asc_init();
    __cbuf__ int8_t a_l1[M * K], b_l1[N * K];
    __ca__ int8_t a_l0[M * K];
    __cb__ int8_t b_l0[K * N];
    __cc__ int32_t c_l0[ELEMENTS];

    // M、K、N为用户可调整的固定示例维度，需满足各参数取值约束及L1 / L0A / L0B / L0C容量上限。

    // 配置Nz格式，并将两个ND矩阵从GM搬运到L1 Buffer并转换为Nz格式。
    asc_set_gm2l1_nz_para(1, 1, 128, 0);
    asc_copy_gm2l1_nd2nz(a_l1, a, K,
        asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, K, 0, false, false);
    asc_set_gm2l1_nz_para(1, 1, 128, 0);
    asc_copy_gm2l1_nd2nz(b_l1, b, K,
        asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, N, K, 0, false, false);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);

    // 将Nz格式的A、B矩阵从L1搬运到L0A/L0B。
    asc_copy_l12l0a(a_l0, a_l1, 0, 0, M / CUBE_M, K / CUBE_K, M / CUBE_M, M / CUBE_M);
    asc_copy_l12l0b(b_l0, b_l1, 0, 0, N / CUBE_M, K / CUBE_K, N / CUBE_M, N / CUBE_M);
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);

    // 执行矩阵乘法 C = A × B^T。
    asc_mmad(c_l0, a_l0, b_l0, M, K, N, asc_unit_flag_mode::DISABLE, true, false, true);
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);

    // 将L0C中的Nz结果转换为ND格式并搬回GM用于校验。
    asc_set_l0c_copy_nz_para(1, 0, 0);
    asc_copy_l0c2gm(output, c_l0, N, M, N, M,
        asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
        asc_unit_flag_mode::DISABLE,
        asc_quant_mode::NoQuant,
        asc_relu_pre_mode::NONE,
        false, true, false, false);
    asc_sync_pipe(PIPE_FIX);
}
} // namespace

int main()
{
    std::vector<int8_t> a(M * K), b(N * K);
    std::vector<int32_t> output(ELEMENTS), golden(ELEMENTS);

    // 构造非对称输入（ND排布）。
    for (uint32_t row = 0; row < M; ++row)
        for (uint32_t col = 0; col < K; ++col)
            a[row * K + col] = static_cast<int8_t>(static_cast<int32_t>((row + 2 * col) % 5) - 2);
    for (uint32_t row = 0; row < N; ++row)
        for (uint32_t col = 0; col < K; ++col)
            b[row * K + col] = static_cast<int8_t>(static_cast<int32_t>((3 * row + col) % 5) - 2);

    // Host侧计算Golden结果。
    for (uint32_t row = 0; row < M; ++row)
        for (uint32_t col = 0; col < N; ++col)
            for (uint32_t k = 0; k < K; ++k)
                golden[row * N + col] += a[row * K + k] * b[col * K + k];

    aclInit(nullptr);
    aclrtSetDevice(0);
    int8_t *a_device = nullptr, *b_device = nullptr;
    int32_t *output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&a_device), a.size(), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&b_device), b.size(), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), output.size() * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(a_device, a.size(), a.data(), a.size(), ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(b_device, b.size(), b.data(), b.size(), ACL_MEMCPY_HOST_TO_DEVICE);

    AscCopyGm2l1Nd2nzKernel<<<1, 0>>>(a_device, b_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(int32_t), output_device,
        output.size() * sizeof(int32_t), ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_copy_gm2l1_nd2nz result is correct."
                         : "[Failed] asc_copy_gm2l1_nd2nz result mismatch.") << std::endl;

    aclrtFree(a_device); aclrtFree(b_device); aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
