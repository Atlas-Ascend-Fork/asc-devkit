---
type: API
title: SqueezeAndStoreUnalignFinalize
description: 头文件路径为："basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/SqueezeAndStoreUnalignFinalize.md
  role: primary
created_at: '2026-12-24T12:38:36Z'
updated_at: '2026-12-24T12:38:36Z'
platforms:
- '950'
source_headers:
- include/basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h
---

# SqueezeAndStoreUnalignFinalize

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/SqueezeAndStoreUnalignFinalize_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"`。

本接口用于结束一组[SqueezeAndStoreUnalign](SqueezeAndStoreUnalign.md)连续搬出操作，将暂存在非对齐寄存器中的尾块写入Unified Buffer（UB）。

本接口在AIV上使用。

## 函数原型

```cpp
template <typename T>
__simd_callee__ inline void SqueezeAndStoreUnalignFinalize(__ubuf__ T* dstAddr, UnalignRegForStore& ureg)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| T | 目的操作数的数据类型。 |

**表2**  函数参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| dstAddr | 输出 | 目的操作数的UB起始地址，与同组主接口调用传入的地址保持一致。地址无需32字节对齐，需按`sizeof(T)`字节对齐。 |
| ureg | 输入 | 暂存尾块的[UnalignRegForStore](../register_data_types/UnalignRegForLoad-UnalignRegForStore.md)寄存器，长度为32B。传入同组主接口调用使用的寄存器。 |

## 数据类型

支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、int32_t、uint32_t、float。

## 返回值说明

无

## 约束说明

- 每组连续搬出操作中，在一次或多次`SqueezeAndStoreUnalign`调用结束后调用一次本接口。
<!-- npu="960" id9 -->
- 针对Ascend 960DT系列产品，尾块的写入范围须落在实际可用的UB容量内。
<!-- end id9 -->

<!-- npu="950" id10 -->
- 针对Ascend 950PR&950DT系列产品，尾块的写入范围须落在实际可用的[UB容量](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/architecture_spec/npu_arch_3510.md#compile-options-description)内。
<!-- end id10 -->
- 本指令与其他指令存在数据依赖时，需按依赖关系插入同步指令[LocalMemBar](../sync_control/LocalMemBar.md)。

## 调用示例

```cpp
template <typename T>
__simd_vf__ inline void SqueezeAndStoreUnalignVF(
    __ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> srcReg;
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::UnalignRegForStore ureg;
    AscendC::Reg::MaskReg squeezeMask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::M4>();

    AscendC::Reg::SqueezeAndStoreUnalignInit();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(srcReg, srcAddr, oneRepeatSize);
        AscendC::Reg::SqueezeAndStoreUnalign(dstAddr, dstReg, ureg, srcReg, squeezeMask);
    }
    AscendC::Reg::SqueezeAndStoreUnalignFinalize(dstAddr, ureg);
}
```
