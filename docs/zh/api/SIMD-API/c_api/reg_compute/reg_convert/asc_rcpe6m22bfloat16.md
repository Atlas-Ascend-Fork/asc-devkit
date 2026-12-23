---
okftype: reference.api
description: "根据mask对fp8_e6m2_t类型元素先取倒数再转换为bfloat16_t类型，并按dst_pos标签选择参与转换的偶数组或奇数组元素，结果可通过引用参数或函数返回值输出，仅在AIV生效。"
tag:
  - roles: [compute]
  - operations: [conversion, reciprocal]
  - traits: [elementwise]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "需遵循Reg矢量计算C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_e6m22bfloat16.md
    kind: related
    condition: "提供不取倒数的fp8_e6m2_t到bfloat16_t转换"
version: ">=9.3.0"
version_changes:
  - since: "9.3.0"
    kind: overload_added
    scope: "page"
    scope_basis: kind_default
    note: "随Ascend 960DT系列产品（9201）类型转换能力提供，仅960支持；公共头中9201实现受ASC_DEVKIT_VERSION_NUM>=90300000门控。"
---

# asc_rcpe6m22bfloat16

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

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

根据`mask`对`src`中参与计算的`fp8_e6m2_t`类型元素先取倒数（RCP），再转换为`bfloat16_t`类型，结果写入`dst`或通过函数返回值返回。本接口为复合转换，不支持舍入模式和饱和模式。

由于源操作数与目的操作数的类型位宽比为1:2，`src`中的元素按索引分为两组，参数`dst_pos`（参数名沿用接口签名）选择参与转换的源元素位置，即索引0、2、4、…（偶数位置）或索引1、3、5、…（奇数位置）。以偶数位置为例，伪代码如下：

```python
# dst按16bit元素索引，src按8bit元素索引；VL表示矢量数据寄存器位宽，取值256字节。
def asc_rcpe6m22bfloat16(dst, src, mask, dst_pos):
    offset = 0 if dst_pos == ASC_POSITION_EVEN else 1
    dst[:] = 0
    for i in range(VL // 2):
        if mask[2 * i + offset]:
            dst[i] = bfloat16(1.0 / src[2 * i + offset])  # 先取倒数再转换为bfloat16_t
```

`mask`中某个元素对应的掩码位为0时，该元素不参与转换，`dst`对应位置的元素置0。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过引用参数输出结果
__simd_callee__ inline void asc_rcpe6m22bfloat16(vector_bfloat16_t& dst,
                                                 vector_fp8_e6m2_t src,
                                                 vector_bool mask,
                                                 std::integral_constant<asc_position_mode,
                                                 asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline void asc_rcpe6m22bfloat16(vector_bfloat16_t& dst,
                                                 vector_fp8_e6m2_t src,
                                                 vector_bool mask,
                                                 std::integral_constant<asc_position_mode,
                                                 asc_position_mode::ODD> dst_pos)

// 通过函数返回值返回结果
__simd_callee__ inline vector_bfloat16_t asc_rcpe6m22bfloat16(vector_fp8_e6m2_t src,
                                                              vector_bool mask,
                                                              std::integral_constant<asc_position_mode,
                                                              asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline vector_bfloat16_t asc_rcpe6m22bfloat16(vector_fp8_e6m2_t src,
                                                              vector_bool mask,
                                                              std::integral_constant<asc_position_mode,
                                                              asc_position_mode::ODD> dst_pos)
```

### 函数原型典型示例

```c
// 通过引用参数输出结果示例：选择偶数位置源元素，取倒数后转换为bfloat16_t。
__simd_callee__ inline void asc_rcpe6m22bfloat16(vector_bfloat16_t& dst,
                                                 vector_fp8_e6m2_t src,
                                                 vector_bool mask,
                                                 std::integral_constant<asc_position_mode,
                                                 asc_position_mode::EVEN> dst_pos)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---- |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与源元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算，`dst`对应元素置0。 |
| dst_pos | 输入 | 位置选择标签（参数名沿用接口签名），选择`src`中参与转换的元素位置：传入`ASC_POSITION_EVEN`时选取索引0、2、4、…（偶数位置）的元素，传入`ASC_POSITION_ODD`时选取索引1、3、5、…（奇数位置）的元素。参数类型为`std::integral_constant<asc_position_mode, asc_position_mode::EVEN/ODD>`。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的原型无返回值。
- 通过函数返回值输出结果的原型返回计算结果，类型与`dst`的数据类型一致。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 位置选择标签参数仅能使用编译期常量，编译器据此在编译期分发至对应的重载。
- `mask`掩码位为0时，`dst`对应元素置0。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "acl/acl.h"
#include "c_api/asc_simd.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;
constexpr uint32_t SOURCE_ELEMENTS = 256;
constexpr uint32_t SOURCE_BYTES = SOURCE_ELEMENTS * sizeof(uint8_t);
constexpr uint16_t DATABLOCK_STRIDE = 1; // 相邻 DataBlock 起始地址步长，单位为 32 字节
constexpr uint16_t DATABLOCK_START = 0;  // 起始 DataBlock 相对 src/dst 的偏移，单位为 32 字节

__simd_vf__ inline void convert(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input)
{
    uint32_t remaining_length = SOURCE_BYTES;
    vector_bool mask = asc_update_mask_b8(remaining_length);
    vector_bfloat16_t dst;
    vector_fp8_e6m2_t src;
    // 清零模式会完整写入 dst，无需预载 dst；输出 UB 也无需预先初始化。
    asc_loadalign(src, reinterpret_cast<__ubuf__ fp8_e6m2_t*>(input), DATABLOCK_STRIDE, DATABLOCK_START, mask);
    asc_rcpe6m22bfloat16(dst, src, mask, ASC_POSITION_EVEN);
    asc_storealign(reinterpret_cast<__ubuf__ bfloat16_t*>(output), dst, DATABLOCK_STRIDE, DATABLOCK_START, mask);
}

__global__ __vector__ void asc_rcpe6m22bfloat16_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[SOURCE_BYTES];
    __ubuf__ uint8_t input_local[SOURCE_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, SOURCE_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<convert>(output_local, input_local);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, SOURCE_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    constexpr uint8_t fp8_one = 0xc0; // fp8_e6m2_t类型的1.0，取倒数后仍为1.0
    constexpr uint8_t bfloat_one[] = {0x80, 0x3f}; // bfloat16_t类型的1.0
    std::vector<uint8_t> input(SOURCE_BYTES, fp8_one);
    std::vector<uint8_t> output(SOURCE_BYTES, 0xff);
    std::vector<uint8_t> golden(SOURCE_BYTES, 0);
    for (uint32_t i = 0; i < SOURCE_BYTES; ++i) {
        golden[i] = bfloat_one[i % sizeof(bfloat_one)];
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), SOURCE_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), SOURCE_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, SOURCE_BYTES, input.data(), SOURCE_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_rcpe6m22bfloat16_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), SOURCE_BYTES, output_device, SOURCE_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_rcpe6m22bfloat16 passed." : "[Failed] asc_rcpe6m22bfloat16 failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
<!-- end id9 -->
