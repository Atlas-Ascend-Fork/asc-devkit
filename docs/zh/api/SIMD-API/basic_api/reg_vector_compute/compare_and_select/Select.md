---
type: API
title: Select
description: 根据mask比特位值从两个源操作数中选取元素，比特位为1选srcReg0，为0选srcReg1。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.compute.elementwise.comparison_logic
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/Select.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-08T03:31:04Z'
platforms:
- '950'
source_headers:
- include/basic_api/reg_compute/kernel_reg_compute_vec_cmpsel_intf.h
---

# Select<a name="ZH-CN_TOPIC_0000001929668292"></a>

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
<!-- npu="kirin1" id13 -->
- KirinDev0001处理器系列产品：支持
<!-- end id13 -->
<!-- npu="kirin2" id14 -->
- KirinDev0002处理器系列产品：支持
<!-- end id14 -->
<!-- npu="kirin3" id15 -->
- KirinDev0003处理器系列产品：支持
<!-- end id15 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/Select_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_vec_cmpsel_intf.h"`。

给定两个源操作数srcReg0和srcReg1，根据mask的比特位值选取元素，得到目的操作数dstReg。当mask的比特位是1时，从srcReg0中选取对应位置的数，比特位是0时从srcReg1选取对应位置的数。

## 函数原型<a name="section620mcpsimp"></a>

```cpp
template <typename T = DefaultType, typename U>
__simd_callee__ inline void Select(U& dstReg, U& srcReg0, U& srcReg1, MaskReg& mask)
```

## 参数说明<a name="section622mcpsimp"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| :----- | :--- |
| T | 操作数数据类型。 |
| U | 源操作数和目的操作数的[RegTensor](../register_data_types/RegTensor.md)类型，例如`RegTensor<half>`，由编译器自动推导，用户不需要填写。 |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| :----- | :-------- | :--- |
| dstReg | 输出 | 目的操作数。<br>类型为RegTensor。 |
| srcReg0、srcReg1 | 输入 | 源操作数。<br>类型为RegTensor。<br>两个源操作数的数据类型需要与目的操作数保持一致。 |
| mask | 输入 | 指定选择源操作数的规则：mask的比特位是1时，选取srcReg0，比特位是0时，选取srcReg1。 |

## 返回值说明<a name="section640mcpsimp"></a>

无

## 数据类型<a name="zh-cn_topic_0000002598723617_section1962315623118"></a>

支持的数据类型为：bool、int8\_t、uint8\_t、int16\_t、uint16\_t、half、bfloat16\_t、int32\_t、uint32\_t、float、int64\_t、uint64\_t。

**表3**  数据类型组合

| srcReg0和srcReg1数据类型 | dst数据类型 |
| :----------------------- | :---------- |
| bool | bool |
| uint8_t | uint8_t |
| int8_t | int8_t |
| uint16_t | uint16_t |
| int16_t | int16_t |
| uint32_t | uint32_t |
| int32_t | int32_t |
| half | half |
| float | float |
| bfloat16_t | bfloat16_t |
| uint64_t | uint64_t |
| int64_t | int64_t |

<!-- npu="x90" id16 -->
KirinX90处理器系列产品，支持数据类型为：uint8、int8_t、uint16_t、int16_t、uint32_t、int32_t、half、float、bool。
<!-- end id16 -->

<!-- npu="9020" id17 -->
Kirin9020处理器系列产品，支持数据类型为：uint8、int8_t、uint16_t、int16_t、uint32_t、int32_t、half、float、bool。
<!-- end id17 -->

<!-- npu="9030" id18 -->
Kirin9030处理器系列产品，支持数据类型为：uint8、int8_t、uint16_t、int16_t、uint32_t、int32_t、half、float、bool。
<!-- end id18 -->

<!-- npu="9050" id19 -->
Kirin9050处理器系列产品，支持数据类型为：uint8、int8_t、uint16_t、int16_t、uint32_t、int32_t、half、float、bool。
<!-- end id19 -->


## 约束说明<a name="section633mcpsimp"></a>

通过mask参数控制的未选中的元素保持源操作数的值而非清零。

## 调用示例<a name="section12223121385116"></a>

```cpp
template<typename T>
__simd_vf__ inline void SelectVF(__ubuf__ T* dstAddr, __ubuf__ T* src0Addr, __ubuf__ T* src1Addr, uint32_t count, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> srcReg0;
    AscendC::Reg::RegTensor<T> srcReg1;
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::MaskReg mask;
    AscendC::Reg::MaskReg cmpReg;
    for (uint16_t i = 0; i < repeatTimes; i++) {
        mask = AscendC::Reg::UpdateMask<T>(count);        
        AscendC::Reg::LoadAlign(srcReg0, src0Addr + i * oneRepeatSize);
        AscendC::Reg::LoadAlign(srcReg1, src1Addr + i * oneRepeatSize);      
        AscendC::Reg::Compare<T, AscendC::CMPMODE::EQ>(cmpReg, srcReg0, srcReg1, mask);
        AscendC::Reg::Select(dstReg, srcReg0, srcReg1, cmpReg);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```
