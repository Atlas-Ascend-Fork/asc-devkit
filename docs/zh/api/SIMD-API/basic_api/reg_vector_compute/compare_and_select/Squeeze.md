---
type: API
title: Squeeze
description: 将srcReg中被mask选择的有效元素依次复制到dstReg中连续排列，剩余位置置0。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.compute.elementwise.comparison_logic
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/Squeeze.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-12T03:09:26Z'
platforms:
- '950'
source_headers:
- include/basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h
---

# Squeeze<a name="ZH-CN_TOPIC_0000002009320090"></a>

## 产品支持情况<a name="section1550532418810"></a>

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
<!-- npu="x90" id9 -->
- KirinX90处理器系列产品：支持
<!-- end id9 -->
<!-- npu="9020" id10 -->
- Kirin9020处理器系列产品：支持
<!-- end id10 -->
<!-- npu="9030" id11 -->
- Kirin9030处理器系列产品：支持
<!-- end id11 -->
<!-- npu="9050" id12 -->
- Kirin9050处理器系列产品：支持
<!-- end id12 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/Squeeze_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"`。

<!-- npu="960,950" id13 -->
>[!NOTE]说明
>针对如下型号：
><!-- npu="960" id14 -->
>- Ascend 960DT系列产品
><!-- end id14 -->
>
><!-- npu="950" id15 -->
>- Ascend 950PR&950DT系列产品
><!-- end id15 -->
>
>上述型号支持使用[SqueezeAndStoreUnalign](SqueezeAndStoreUnalign.md)一次完成`GatherMaskMode::STORE_REG`模式的筛选和使用AR偏移量的连续搬出。每组搬出开始前，调用一次[SqueezeAndStoreUnalignInit](SqueezeAndStoreUnalignInit.md)清零AR寄存器。最后一次搬出结束后，调用一次[SqueezeAndStoreUnalignFinalize](SqueezeAndStoreUnalignFinalize.md)将剩余尾块写入UB。
<!-- end id13 -->

将传入的srcReg中被mask选择的有效元素依次复制到dstReg中，有效元素在dstReg中从低到高连续排列，剩余位置元素置为0，如[图1](#figure1)所示。

**图1**  Squeeze计算示意图<a id="figure1"></a>

![Squeeze计算示意图](../../../../figures/svg/reg_squeeze.drawio.svg)

特别地，当模板参数store取值为`GatherMaskMode::STORE_REG`时，`Squeeze`会将有效元素的总字节数存入[AR特殊寄存器](../../special_register_access/GetSpr.md#table37531617424)。此时配合使用[连续非对齐搬出](../reg_data_store/StoreUnalign_continuous.md)的场景3接口（无需显式传入偏移量），`StoreUnalign`会自动从AR寄存器读取有效字节数作为地址偏移，参考[调用示例](#调用示例)。

## 函数原型<a name="section620mcpsimp"></a>

```cpp
template <typename T = DefaultType, GatherMaskMode store = GatherMaskMode::NO_STORE_REG, typename U>
__simd_callee__ inline void Squeeze(U& dstReg, U& srcReg, MaskReg& mask)
```

## 参数说明<a name="section622mcpsimp"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| :----- | :--- |
| T | 目的操作数和源操作数的数据类型。 |
| store | GatherMaskMode选择是否将有效元素的总字节数存入AR寄存器，AR寄存器描述参考[表 模板参数说明](../../special_register_access/GetSpr.md#table37531617424)。<br>• NO_STORE_REG，有效元素的总字节数不存入AR寄存器；<br>• STORE_REG，有效元素的总字节数存入AR寄存器。 |
| U | 目的操作数和源操作数的[RegTensor](../register_data_types/RegTensor.md)类型，例如`RegTensor<uint32_t>`，由编译器自动推导，用户不需要填写。 |

**表2**  函数参数说明

| 参数名 | 输入/输出 | 描述 |
| :----- | :-------- | :--- |
| dstReg | 输出 | 目的操作数。<br>类型为RegTensor。 |
| srcReg | 输入 | 源操作数。<br>类型为RegTensor。 |
| mask | 输入 | mask用于控制每次迭代内参与计算的元素。 |

## 返回值说明

无

## 数据类型<a name="zh-cn_topic_0000002568284054_section1962315623118"></a>

支持的数据类型为：int8\_t、uint8\_t、int16\_t、uint16\_t、half、int32\_t、uint32\_t、float。

## 约束说明<a name="section177921451558"></a>

- 当模板参数store取值为`GatherMaskMode::STORE_REG`时，由于硬件约束，`StoreUnalign`指令和`Squeeze`指令必须交替使用，例如：

  ```cpp
  AscendC::Reg::Squeeze<T, AscendC::Reg::GatherMaskMode::STORE_REG>(dstVreg, srcVreg, mask);
  AscendC::Reg::StoreUnalign(dstAddr, dstVreg, ureg);
  AscendC::Reg::Squeeze<T, AscendC::Reg::GatherMaskMode::STORE_REG>(dstVreg, srcVreg, mask);
  AscendC::Reg::StoreUnalign(dstAddr, dstVreg, ureg);
  ```

- 当`store`取值为`GatherMaskMode::NO_STORE_REG`时，`Squeeze`不更新AR寄存器，因此不能与`StoreUnalign`三参数重载配合使用。

## 调用示例<a name="section642mcpsimp"></a>

以下示例展示了`Squeeze`与`StoreUnalign`的典型配合方式（`Squeeze`的STORE_REG模式，`StoreUnalign`使用AR寄存器中的有效元素字节数作为偏移量）。每组连续搬出开始前，调用一次`ClearSpr`将AR寄存器清零。

```cpp
template<typename T>
__simd_vf__ inline void SqueezeVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> srcReg0;
    AscendC::Reg::RegTensor<T> srcReg1;
    AscendC::Reg::UnalignRegForStore ureg;
    AscendC::Reg::MaskReg sqzMask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::H>();
    AscendC::Reg::ClearSpr<AscendC::SpecialPurposeReg::AR>();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(srcReg0, srcAddr, oneRepeatSize);
        AscendC::Reg::Squeeze<T, AscendC::Reg::GatherMaskMode::STORE_REG>(srcReg1, srcReg0, sqzMask);
        AscendC::Reg::StoreUnalign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(dstAddr, srcReg1, ureg);
    }
    AscendC::Reg::StoreUnalignPost(dstAddr, ureg);
}
```
