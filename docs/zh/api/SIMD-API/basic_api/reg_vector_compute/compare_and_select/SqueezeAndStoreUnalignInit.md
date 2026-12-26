---
type: API
title: SqueezeAndStoreUnalignInit
description: 头文件路径为："basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/SqueezeAndStoreUnalignInit.md
  role: primary
created_at: '2026-12-24T12:38:36Z'
updated_at: '2026-12-24T12:38:36Z'
platforms:
- '950'
source_headers:
- include/basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h
---

# SqueezeAndStoreUnalignInit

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/SqueezeAndStoreUnalignInit_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"`。

本接口用于开始一组连续非对齐搬出操作，将AR特殊寄存器清零。同组后续调用[SqueezeAndStoreUnalign](SqueezeAndStoreUnalign.md)时，搬出的有效数据字节数累加到AR寄存器中。

本接口在AIV上使用。

## 函数原型

```cpp
__simd_callee__ inline void SqueezeAndStoreUnalignInit()
```

## 参数说明

无

## 返回值说明

无

## 约束说明

- 每组连续搬出开始前调用一次本接口。同组搬出过程中再次调用会重置AR字节偏移，后续数据可能覆盖已写入的结果。
- 开始新一组搬出前，需调用[SqueezeAndStoreUnalignFinalize](SqueezeAndStoreUnalignFinalize.md)写回上一组暂存在非对齐寄存器中的尾块。
- 本接口执行后，首次调用`SqueezeAndStoreUnalign`时使用的非对齐寄存器无需预先初始化。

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
