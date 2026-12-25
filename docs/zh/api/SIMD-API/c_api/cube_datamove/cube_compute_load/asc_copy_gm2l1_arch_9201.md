---
okftype: reference.api
description: "在9201架构（Ascend 960DT系列产品）上将数据从Global Memory搬运到L1 Buffer，支持按连续数据块搬运与以512字节分形为单位的2D矩阵搬运（按源矩阵行列起始位置和步长切分分形，不做分形格式转换），2D矩阵搬运可通过L2 Cache管理策略参数控制缓存行为，仅在AIC上生效。"
tag:
  - roles: [data_movement]
  - operations: [load]
  - traits: [datablock_granularity, fractal]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/enum/asc_load_l2_cache_mode.md
    kind: related
version: ">=9.3.0"
version_changes: []
---

# asc_copy_gm2l1（NPU架构版本9201）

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

将数据从Global Memory搬运到L1 Buffer。接口支持按连续数据块搬运，也支持以512字节分形为单位的2D矩阵搬运。2D矩阵搬运根据源矩阵行列方向的起始位置和步长切分分形矩阵，搬运过程中不进行分形格式转换。

本接口仅在AIC上执行有效。

## 函数原型

### 连续数据块搬运

```cpp
__aicore__ inline void asc_copy_gm2l1(__cbuf__ void* dst,
                                       __gm__ void* src,
                                       uint32_t n_burst,
                                       uint32_t len_burst,
                                       asc_channel_pad_mode pad_mode,
                                       uint64_t src_stride,
                                       uint32_t dst_stride);

__aicore__ inline void asc_copy_gm2l1(__cbuf__ void* dst,
                                       __gm__ void* src,
                                       uint32_t burst_count,
                                       uint32_t burst_len,
                                       asc_channel_pad_mode pad_mode,
                                       bool enable_pre_load_ignore_sync,
                                       uint64_t src_stride,
                                       uint32_t dst_stride);
```

### 2D矩阵搬运

```cpp
__aicore__ inline void asc_copy_gm2l1(__cbuf__ <dst_dtype>* dst,
                                       __gm__ <src_dtype>* src,
                                       uint32_t m_start_position,
                                       uint32_t k_start_position,
                                       uint16_t dst_stride,
                                       uint16_t m_step,
                                       uint16_t k_step,
                                       asc_load_l2_cache_mode l2_cache_mode);

__aicore__ inline void asc_copy_gm2l1(__cbuf__ <dst_dtype>* dst,
                                       __gm__ <src_dtype>* src,
                                       uint32_t m_start_position,
                                       uint32_t k_start_position,
                                       uint16_t dst_stride,
                                       uint16_t m_step,
                                       uint16_t k_step,
                                       bool enable_pre_load_ignore_sync,
                                       asc_load_l2_cache_mode l2_cache_mode);
```

2D矩阵搬运支持以下同类型源、目的指针组合：

- `src_dtype`为`int4b_t`、`int8_t`、`uint8_t`、`fp4x2_e2m1_t`、`fp4x2_e1m2_t`、`hif4x2_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`时，`dst_dtype`支持相应相同类型。

### 函数原型典型示例

```cpp
// 示例：将half类型数据从GM搬运到L1 Buffer，使用2D矩阵搬运重载。
// half为用户可替换的固定示例类型；m_step、k_step、m_start_position、k_start_position为用户可调整参数。
__aicore__ inline void asc_copy_gm2l1(__cbuf__ half* dst,
                                       __gm__ half* src,
                                       uint32_t m_start_position,
                                       uint32_t k_start_position,
                                       uint16_t dst_stride,
                                       uint16_t m_step,
                                       uint16_t k_step,
                                       bool enable_pre_load_ignore_sync,
                                       asc_load_l2_cache_mode l2_cache_mode);

__aicore__ inline void asc_copy_gm2l1(__cbuf__ half* dst,
                                       __gm__ half* src,
                                       uint32_t m_start_position,
                                       uint32_t k_start_position,
                                       uint16_t dst_stride,
                                       uint16_t m_step,
                                       uint16_t k_step,
                                       asc_load_l2_cache_mode l2_cache_mode);
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 含义 |
|---|---|---|
| dst | 输出 | 目的操作数，存储位置为L1 Buffer。起始地址需32字节对齐。 |
| src | 输入 | 源操作数，存储位置为Global Memory。起始地址需1字节对齐。 |
| m_start_position | 输入 | 源矩阵中首个分形在行方向的起始位置，单位为16个元素。取值范围为$[0, 2^{32}-1]$。 |
| k_start_position | 输入 | 源矩阵中首个分形在列方向的起始位置，单位为32字节。取值范围为$[0, 2^{32}-1]$。 |
| dst_stride | 输入 | 连续数据块搬运重载：目的端相邻数据块起始地址之间的间隔，单位为32字节。<br>2D矩阵搬运重载：目的矩阵列方向相邻分形起始地址之间的间隔，单位为512字节。 |
| m_step | 输入 | 源矩阵行方向搬运的分形行数，单位为16个元素。取值范围为$[1, 4095]$，超出取值范围属于未定义行为。设为0时不执行搬运，接口被视为空操作。 |
| k_step | 输入 | 源矩阵列方向搬运的分形列数，单位为32字节。取值范围为$[1, 4095]$，超出取值范围属于未定义行为。设为0时不执行搬运，接口被视为空操作。 |
| enable_pre_load_ignore_sync | 输入 | 是否开启预加载忽略同步功能。`false`表示关闭，`true`表示开启。开启前需确保本次搬运与前序访问相同地址的指令不存在数据依赖，否则属于未定义行为。 |
| l2_cache_mode | 输入 | 仅2D矩阵搬运使用。配置源端Global Memory数据在L2 Cache中的管理策略，类型为[asc_load_l2_cache_mode](../../defs/enum/asc_load_l2_cache_mode.md)，具体取值及含义请参见该枚举说明。 |
| burst_count、n_burst | 输入 | 搬运数据块个数。取值范围为$[1, 2^{21}-1]$，超出取值范围属于未定义行为。 |
| burst_len、len_burst | 输入 | 每个数据块长度，单位为32字节。取值范围为$[1, 2^{21}-1]$，超出取值范围属于未定义行为。 |
| pad_mode | 输入 | 仅连续数据块搬运使用。通道填充模式，类型为`asc_channel_pad_mode`。 |
| src_stride | 输入 | 源端相邻数据块起始地址之间的间隔，单位为字节。取值范围为$[0, 2^{40}-1]$，超出取值范围属于未定义行为。 |

## 返回值说明

无

## 流水类型

PIPE_MTE2

## 约束说明

- 本接口非AIC调用直接返回。
- `dst`起始地址需32字节对齐，`src`起始地址需1字节对齐，不满足属于未定义行为。
- 使用连续数据块搬运重载时，搬运参数和步长需满足硬件指令取值范围，超出取值范围属于未定义行为。
- 使用2D矩阵搬运重载时，以512字节完整分形为最小搬运粒度，不支持搬运分形内的部分元素。
- `m_step`或`k_step`为0时不执行搬运，本接口被视为空操作。
- `dst_stride`、`m_step`和`k_step`超出取值范围属于未定义行为，搬运结果不符合预期。
- 开启`enable_pre_load_ignore_sync`前，需确保本次搬运与前序访问相同地址的指令不存在数据依赖，否则属于未定义行为。
- `dst`偏移量与搬运大小之和不可超出L1 Buffer容量，否则属于未定义行为。

## 调用示例

将代码保存为`examples.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

本示例通过2D矩阵搬运将A矩阵分形从GM搬入L1 Buffer，结合ND2NZ搬运B矩阵，使用MMAD矩阵乘法闭环验证搬运结果的正确性。示例占用1KB L1 Buffer、512B L0A Buffer、512B L0B Buffer和1KB L0C Buffer，使用`EVENT_ID0`完成流水同步。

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

constexpr uint16_t MA = 16, KA = 32, NB = 16;
constexpr uint32_t CUBE_M = 16, CUBE_K = 32;
constexpr uint32_t ELEMENTS = MA * NB;

__global__ __cube__ void AscCopyGm2l1Kernel(__gm__ int8_t* a, __gm__ int8_t* b,
    __gm__ int32_t* output)
{
    asc_init();
    __cbuf__ int8_t a_l1[MA * KA], b_l1[NB * KA];
    __ca__ int8_t a_l0[MA * KA];
    __cb__ int8_t b_l0[KA * NB];
    __cc__ int32_t c_l0[ELEMENTS];

    // MA、KA、NB为用户可调整的固定示例维度，需满足各参数取值约束及L0 / L1容量上限。

    // 使用2D矩阵搬运将A矩阵（1个分形）从GM搬入L1 Buffer。
    asc_copy_gm2l1(a_l1, a, 0, 0, 1, 1, 1, false,
        asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM);
    // 使用ND2NZ将B矩阵（ND排布）从GM搬入L1 Buffer并转换为Nz格式。
    asc_set_gm2l1_nz_para(1, 1, NB, 0);
    asc_copy_gm2l1_nd2nz(b_l1, b, KA,
        asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, NB, KA, 0, false, false);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);

    // 将L1中的矩阵搬运到L0A/L0B。
    asc_copy_l12l0a(a_l0, a_l1, 0, 0, MA / CUBE_M, KA / CUBE_K, MA / CUBE_M, MA / CUBE_M);
    asc_copy_l12l0b(b_l0, b_l1, 0, 0, NB / CUBE_M, KA / CUBE_K, NB / CUBE_M, NB / CUBE_M);
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);

    // 执行矩阵乘法 C = A × B^T。
    asc_mmad(c_l0, a_l0, b_l0, MA, KA, NB, asc_unit_flag_mode::DISABLE, true, false, true);
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);

    // 将L0C结果搬回GM用于校验。
    asc_set_l0c_copy_nz_para(1, 0, 0);
    asc_copy_l0c2gm(output, c_l0, NB, MA, NB, MA,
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
    std::vector<int8_t> a(MA * KA), b(NB * KA);
    std::vector<int32_t> output(ELEMENTS), golden(ELEMENTS);

    // A矩阵按ND排布（行主序）存储。
    for (uint32_t row = 0; row < MA; ++row)
        for (uint32_t col = 0; col < KA; ++col)
            a[row * KA + col] = static_cast<int8_t>(static_cast<int32_t>((row + 2 * col) % 5) - 2);
    for (uint32_t row = 0; row < NB; ++row)
        for (uint32_t col = 0; col < KA; ++col)
            b[row * KA + col] = static_cast<int8_t>(static_cast<int32_t>((3 * row + col) % 5) - 2);

    // Host侧计算Golden结果。
    for (uint32_t i = 0; i < MA; ++i)
        for (uint32_t j = 0; j < NB; ++j) {
            int32_t acc = 0;
            for (uint32_t k = 0; k < KA; ++k)
                acc += static_cast<int32_t>(a[i * KA + k]) * static_cast<int32_t>(b[j * KA + k]);
            golden[i * NB + j] = acc;
        }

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

    AscCopyGm2l1Kernel<<<1, 0>>>(a_device, b_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(int32_t), output_device,
        output.size() * sizeof(int32_t), ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_copy_gm2l1 result is correct."
                         : "[Failed] asc_copy_gm2l1 result mismatch.") << std::endl;

    aclrtFree(a_device); aclrtFree(b_device); aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
