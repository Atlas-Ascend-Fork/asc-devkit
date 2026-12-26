---
type: API
title: DeInterleave
description: 将源操作数src0和src1中的元素解交织存入目的操作数dst0和dst1中。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/MaskReg_compute/DeInterleave.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-12T03:09:26Z'
platforms:
- '950'
source_headers:
- include/basic_api/reg_compute/kernel_reg_compute_maskreg_intf.h
---

# DeInterleave<a name="ZH-CN_TOPIC_0000001985577789"></a>

## 产品支持情况<a name="section1550532418810"></a>

### 单输出的函数原型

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

### 双输出的函数原型

<!-- npu="960" id9 -->
- Ascend 960DT系列产品：支持
<!-- end id9 -->
<!-- npu="950" id10 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id10 -->
<!-- npu="A3" id11 -->
- Atlas A3系列产品：不支持
<!-- end id11 -->
<!-- npu="910b" id12 -->
- Atlas A2系列产品：不支持
<!-- end id12 -->
<!-- npu="310b" id13 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id13 -->
<!-- npu="310p" id14 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id14 -->
<!-- npu="310p" id15 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id15 -->
<!-- npu="910" id16 -->
- Atlas训练系列产品：不支持
<!-- end id16 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/MaskReg_compute/DeInterleave_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_maskreg_intf.h"`。

<!-- npu="960" id17 -->

### 单输出解交织

将源操作数srcMask0和srcMask1中的元素解交织存入目的操作数dstMask中。解交织排列方式如下图所示，其中每个方格代表一个分组：

**图1** 单输出 DeInterleave 解交织排列示意图

![DeInterleave示意图](../../../../figures/svg/mask_deinterleave.drawio.svg)

通过模板参数`part`控制输出dstMask保留解交织结果的低半部分还是高半部分：

- `HighLowPart::LOWEST`：低位模式，保留解交织结果的低半部分。
- `HighLowPart::HIGHEST`：高位模式，保留解交织结果的高半部分。

<!-- end id17 -->

<!-- npu="950,960" id18 -->

### 双输出解交织

将源操作数src0和src1中的元素解交织存入目的操作数dst0和dst1中。解交织排列方式如下图所示，其中每个方格代表一个分组：

**图** 双输出 DeInterleave 解交织排列示意图

![DeInterleave示意图](../../../../figures/svg/mask_deinterleave_2.drawio.svg)

<!-- end id18 -->

## 函数原型<a name="section620mcpsimp"></a>

<!-- npu="960" id19 -->
- 单输出解交织（仅适用于Ascend 960DT系列产品）：由`part`选择解交织结果的低半部分或高半部分，写入`dstMask`。

```cpp
template <typename T, HighLowPart part>
__simd_callee__ inline void DeInterleave(MaskReg& dstMask, MaskReg& srcMask0, MaskReg& srcMask1)
```

<!-- end id19 -->

<!-- npu="950,960" id20 -->
- 双输出解交织（适用于Ascend 950PR&950DT、960DT系列产品）：将解交织结果的低半部分写入`dst0`，高半部分写入`dst1`。

```cpp
template <typename T>
__simd_callee__ inline void DeInterleave(MaskReg& dst0, MaskReg& dst1, MaskReg& src0, MaskReg& src1)
```

<!-- end id20 -->

## 参数说明<a name="section622mcpsimp"></a>

<!-- npu="960" id21 -->

### 单输出解交织

**模板参数说明**

| 参数名 | 描述 |
| :----- | :--- |
| T | MaskReg所支持的数据类型，决定了解交织的位宽大小，例如对于uint32_t类型，解交织时以4bit为一组。|
| part | 枚举类型，用于控制输出dstMask保留解交织结果的低半部分还是高半部分。<br>• HighLowPart::LOWEST，低位模式，保留解交织结果的低半部分。<br>• HighLowPart::HIGHEST，高位模式，保留解交织结果的高半部分。|

**参数说明**

| 参数名 | 输入/输出 | 描述 |
| :----- | :-------- | :--- |
| dstMask | 输出 | 目的操作数。<br>类型为MaskReg。 |
| srcMask0 | 输入 | 源操作数。<br>类型为MaskReg。 |
| srcMask1 | 输入 | 源操作数。<br>类型为MaskReg。 |

<!-- end id21 -->

<!-- npu="950,960" id22 -->

### 双输出解交织

**模板参数说明**

| 参数名 | 描述 |
| :----- | :--- |
| T | MaskReg所支持的数据类型，决定了解交织的位宽大小，例如对于uint32_t类型，解交织时以4bit为一组。|

**参数说明**

| 参数名 | 输入/输出 | 描述 |
| :----- | :-------- | :--- |
| dst0 | 输出 | 目的操作数。<br>类型为MaskReg。 |
| dst1 | 输出 | 目的操作数。<br>类型为MaskReg。 |
| src0 | 输入 | 源操作数。<br>类型为MaskReg。 |
| src1 | 输入 | 源操作数。<br>类型为MaskReg。 |

<!-- end id22 -->

## 返回值说明<a name="section640mcpsimp"></a>

无

## 数据类型

支持的数据类型为：b8、b16、b32。

## 约束说明<a name="section633mcpsimp"></a>

无

## 调用示例<a name="section932512912207"></a>

<!-- npu="960" id23 -->
单输出解交织

```cpp
template <typename T>
__simd_vf__ inline void DeInterleaveVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t calCount)
{
    uint32_t oneRepeatSize = static_cast<uint32_t>(AscendC::GetVecLen() / sizeof(T));
    uint16_t repeatTimes = static_cast<uint16_t>(AscendC::CeilDivision(calCount, oneRepeatSize));
    AscendC::Reg::RegTensor<T> srcReg;
    AscendC::Reg::MaskReg maskFull = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::ALL>();
    AscendC::Reg::MaskReg maskAllF = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::ALLF>();
    AscendC::Reg::MaskReg newMaskLow;
    AscendC::Reg::MaskReg newMaskHigh;
    AscendC::Reg::DeInterleave<T, AscendC::Reg::HighLowPart::LOWEST>(newMaskLow, maskFull, maskAllF);
    AscendC::Reg::DeInterleave<T, AscendC::Reg::HighLowPart::HIGHEST>(newMaskHigh, maskFull, maskAllF);
    for (uint16_t i = 0; i < repeatTimes; i++) {
        AscendC::Reg::MaskReg mask = AscendC::Reg::UpdateMask<T>(calCount);
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
        AscendC::Reg::Adds(srcReg, srcReg, 0, newMaskLow);
        AscendC::Reg::Adds(srcReg, srcReg, 0, newMaskHigh);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, srcReg, mask);
    }
}
```

<!-- end id23 -->

<!-- npu="950,960" id24 -->
双输出解交织

```cpp
template <typename T>
__simd_vf__ inline void InterleaveDeInterleaveVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t count, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> srcReg;
    AscendC::Reg::MaskReg maskFull = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::ALL>();
    AscendC::Reg::MaskReg maskM3 = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::M3>();
    AscendC::Reg::MaskReg newMask0;
    AscendC::Reg::MaskReg newMask1;
    AscendC::Reg::Interleave<T>(newMask0, newMask1, maskFull, maskM3);
    AscendC::Reg::DeInterleave<T>(newMask0, newMask1, newMask0, newMask1);
    AscendC::Reg::MaskReg mask;
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        mask = AscendC::Reg::UpdateMask<T>(count);
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
        AscendC::Reg::Adds(srcReg, srcReg, 0, newMask0);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, srcReg, mask);
    }
}
```

<!-- end id24 -->
