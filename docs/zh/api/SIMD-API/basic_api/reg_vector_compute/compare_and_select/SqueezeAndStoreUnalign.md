---
type: API
title: SqueezeAndStoreUnalign
description: 头文件路径为："basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/SqueezeAndStoreUnalign.md
  role: primary
created_at: '2026-12-24T12:38:36Z'
updated_at: '2026-12-24T12:38:36Z'
platforms:
- '950'
source_headers:
- include/basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h
---

# SqueezeAndStoreUnalign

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/SqueezeAndStoreUnalign_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"`。

>[!NOTE]说明
>`SqueezeAndStoreUnalign`的功能等同于先调用`GatherMaskMode::STORE_REG`模式的[Squeeze](Squeeze.md)，再调用使用AR寄存器存储偏移量的[StoreUnalign](../reg_data_store/StoreUnalign_continuous.md#section620mcpsimp)。

将源操作数`srcReg`中被`mask`选中的有效元素压缩到目的寄存器`dstReg`，有效元素在`dstReg`中从低位到高位连续排列，其余位置置为0，并将这些元素连续搬出到Unified Buffer（UB）。

本接口使用AR特殊寄存器记录当前连续搬出的有效数据总字节数。每组首次调用本接口前，需调用[SqueezeAndStoreUnalignInit](SqueezeAndStoreUnalignInit.md)清零AR寄存器。接口执行前，AR寄存器中的值表示相对于`dstAddr`的写入偏移，单位为字节。接口执行后，本次选中元素的总字节数会累加到AR寄存器中。连续调用本接口并保持`dstAddr`和`ureg`不变，可将多组筛选结果连续写入UB，无需手动更新地址。AR寄存器中的值可在VF执行完成并通过`V_S`事件同步后，通过[GetSqueezeStatus](../../special_register_access/GetSqueezeStatus.md)接口在标量侧获取。

接口将可完整组成32B的主块写入UB，未满32B的尾块暂存在非对齐寄存器`ureg`中。完成一次或多次连续搬出后，需调用[SqueezeAndStoreUnalignFinalize](SqueezeAndStoreUnalignFinalize.md)将尾块写入UB。

如需将AR寄存器记录的累计有效字节数保存到UB，可在完成搬出后调用[StoreAlignSqueezeStatus](../reg_data_store/StoreAlignSqueezeStatus.md)。

**图1** 寄存器内的筛选和压缩示意图<a id="figure1"></a>

![寄存器内的筛选和压缩示意图](../../../../figures/svg/reg_squeeze.drawio.svg)

## 函数原型

```cpp
template <typename T = DefaultType, typename U>
__simd_callee__ inline void SqueezeAndStoreUnalign(__ubuf__ T* dstAddr, U& dstReg, UnalignRegForStore& ureg, U& srcReg, MaskReg& mask)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| T | 目的操作数的数据类型。 |
| U | 目的寄存器和源寄存器的[RegTensor](../register_data_types/RegTensor.md)类型，例如`RegTensor<uint32_t>`，由编译器自动推导，用户不需要填写。 |

**表2**  函数参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| dstAddr | 输出 | 目的操作数，UB起始地址，不要求32字节对齐，但需按`sizeof(T)`字节对齐；接口不会修改该地址。 |
| dstReg | 输出 | 目的操作数。<br>类型为`RegTensor`。 |
| ureg | 输入/输出 | 非对齐寄存器，类型为[UnalignRegForStore](../register_data_types/UnalignRegForLoad-UnalignRegForStore.md)，大小为32B，用于暂存跨32B对齐边界的待搬出数据。 |
| srcReg | 输入 | 源操作数。<br>类型为`RegTensor`。 |
| mask | 输入 | 掩码寄存器。<br>类型为[MaskReg](../register_data_types/MaskReg.md)。<br>用于控制每次迭代内参与搬出的元素。 |

## 数据类型

支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、int32_t、uint32_t、float。

## 返回值说明

无

## 约束说明

- `RegTensor`的模板参数`regTrait`仅支持`RegTraitNumOne`，不支持`RegTraitNumTwo`。
- 每组连续搬出开始前，调用一次`SqueezeAndStoreUnalignInit`将AR寄存器清零。同组每次调用传入相同的`dstAddr`和同一个`ureg`。最后一次调用后，调用一次`SqueezeAndStoreUnalignFinalize`写回尾块。
- 如果本指令与其他指令存在数据依赖，需要插入同步指令[LocalMemBar](../sync_control/LocalMemBar.md)，保证多个指令串行化，防止出现异常数据。
<!-- npu="960" id9 -->
- 针对Ascend 960DT系列产品，UB容量上限为384KB，用户可用容量随编译选项与编程场景变化，`dstAddr`加AR寄存器记录的累计字节数不可超过实际可用容量，否则会触发写越界异常。
<!-- end id9 -->

<!-- npu="950" id10 -->
- 针对Ascend 950PR&950DT系列产品，UB容量上限为256KB，用户可用容量随[编译选项与编程场景](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/architecture_spec/npu_arch_3510.md#compile-options-description)变化，`dstAddr`加AR寄存器记录的累计字节数不可超过实际可用容量，否则会触发写越界异常。
<!-- end id10 -->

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
