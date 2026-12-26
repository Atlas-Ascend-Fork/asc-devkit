---
type: API
title: StoreAlignSqueezeStatus
description: 头文件路径为："basic_api/reg_compute/kernel_reg_compute_datacopy_intf.h"。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reg_data_store/StoreAlignSqueezeStatus.md
  role: primary
created_at: '2026-12-24T12:38:36Z'
updated_at: '2026-12-24T12:38:36Z'
platforms:
- '950'
source_headers:
- include/basic_api/reg_compute/kernel_reg_compute_datacopy_intf.h
---

# StoreAlignSqueezeStatus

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reg_data_store/StoreAlignSqueezeStatus_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_datacopy_intf.h"`。

在AIV上将AR寄存器中记录的累计有效数据字节数以一个`uint32_t`值写入UB。AR值由[SqueezeAndStoreUnalign](../compare_and_select/SqueezeAndStoreUnalign.md)在连续搬出过程中累加。如需在VF外直接读取该值，可使用[GetSqueezeStatus](../../special_register_access/GetSqueezeStatus.md)。

## 函数原型

- 单参数重载：将AR值直接写入`dstAddr`指向的位置。

    ```cpp
    __simd_callee__ inline void StoreAlignSqueezeStatus(__ubuf__ uint32_t* dstAddr)
    ```

- 带偏移的普通重载：将AR值写入距`dstAddr`偏移`offset`字节的位置。

    ```cpp
    __simd_callee__ inline void StoreAlignSqueezeStatus(__ubuf__ uint32_t* dstAddr, int32_t offset)
    ```

- PostUpdate重载：先将AR值写入当前`dstAddr`指向的位置，再将`dstAddr`更新为偏移`offset`字节后的地址。

    ```cpp
    template <PostLiteral postMode>
    __simd_callee__ inline void StoreAlignSqueezeStatus(__ubuf__ uint32_t*& dstAddr, int32_t offset)
    ```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| postMode | PostUpdate重载的地址更新模式，显式传入`PostLiteral::POST_MODE_UPDATE`。 |

**表2**  函数参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| dstAddr | 普通重载为输出，PostUpdate重载为输入/输出 | 接收AR值的UB地址。PostUpdate重载以引用传递指针。 |
| offset | 输入 | 字节偏移量。带偏移的普通重载用它指定相对于`dstAddr`的写入位置。PostUpdate重载用它更新指针。 |

## 返回值说明

无

## 约束说明

- 调用前先使用`SqueezeAndStoreUnalign`完成筛选搬出，生成需要保存的AR值。
- 写入地址须4字节对齐，写入范围须落在实际可用UB内。PostUpdate重载更新后的目的地址也须4字节对齐且位于可用UB范围内。
- 本指令与其他指令存在数据依赖时，需按依赖关系插入同步指令[LocalMemBar](../sync_control/LocalMemBar.md)。

## 调用示例

```cpp
__simd_vf__ inline void SqueezeAndSaveStatus(
    __ubuf__ uint32_t* statusAddr, __ubuf__ float* dstAddr, __ubuf__ float* srcAddr, uint32_t oneRepeatSize,
    uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<float> srcReg, dstReg;
    AscendC::Reg::UnalignRegForStore ureg;
    auto mask = AscendC::Reg::CreateMask<float, AscendC::Reg::MaskPattern::M4>();

    AscendC::Reg::SqueezeAndStoreUnalignInit();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign<float, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(srcReg, srcAddr, oneRepeatSize);
        AscendC::Reg::SqueezeAndStoreUnalign(dstAddr, dstReg, ureg, srcReg, mask);
    }
    AscendC::Reg::SqueezeAndStoreUnalignFinalize(dstAddr, ureg);

    AscendC::Reg::StoreAlignSqueezeStatus(statusAddr);
}
```
