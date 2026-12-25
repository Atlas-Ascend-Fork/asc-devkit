---
type: API
title: ReduceDataBlock
description: 在每个DataBlock内根据ReduceType将数据归约为单一值，支持SUM、MAX和MIN三种模式。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.compute.reduction
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reduction_compute/ReduceDataBlock.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
---

# ReduceDataBlock<a name="ZH-CN_TOPIC_0000001938755198"></a>

## 产品支持情况<a name="section1550532418810"></a>

<!-- npu="960" id15 -->
- Ascend 960DT系列产品：支持
<!-- end id15 -->
<!-- npu="950" id1 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3系列产品：不支持
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2系列产品：不支持
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas训练系列产品：不支持
<!-- end id7 -->
<!-- npu="x90" id12 -->
- KirinX90处理器系列产品：支持
<!-- end id12 -->
<!-- npu="9020" id10 -->
- Kirin9020处理器系列产品：支持
<!-- end id10 -->
<!-- npu="9030" id11 -->
- Kirin9030处理器系列产品：支持
<!-- end id11 -->
<!-- npu="9050" id14 -->
- Kirin9050处理器系列产品：支持
<!-- end id14 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reduction_compute/ReduceDataBlock_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

归约指令根据ReduceType，将数据集合在每个DataBlock（32B）内简化为单一值。

当ReduceType为SUM，将每个DataBlock（32B）中参与计算的元素相加，并将最终的计算结果依次保存在dstReg的最低位。

当ReduceType为MAX，将每个DataBlock（32B）中的最大值依次保存在dstReg中的最低位。

当ReduceType为MIN，将每个DataBlock（32B）中的最小值依次保存在dstReg中的最低位。

<!-- npu="960" id16 -->
针对Ascend 960DT系列产品，可通过`ReduceSpecificMode`的`pos`指定归约结果的分布方式。上述说明以默认的连续分布为例。

- 连续分布（`CONTINUOUS`，默认）：各DataBlock的归约结果按源DataBlock的顺序，从`dstReg`的低位开始紧邻存放。
- 离散分布（`DATABLOCK_DISCRETE`）：每个源DataBlock的归约结果存放在`dstReg`中对应的DataBlock内。
<!-- end id16 -->

## 函数原型<a name="section620mcpsimp"></a>

```cpp
template <ReduceType type = ReduceType::SUM, typename T = DefaultType,
    auto mode = MaskMergeMode::ZEROING, typename U>
__simd_callee__ inline void ReduceDataBlock(U& dstReg, U srcReg, MaskReg mask)

template <ReduceType type = ReduceType::SUM, typename T = DefaultType, typename U = DefaultType,
    auto mode = MaskMergeMode::ZEROING, typename S, typename V>
__simd_callee__ inline void ReduceDataBlock(S& dstReg, V srcReg, MaskReg mask)
```

## 参数说明<a name="section622mcpsimp"></a>

**表** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| type | ReduceType类型，支持SUM、MAX、MIN。<br>enum class ReduceType {<br>    SUM = 0,<br>    MAX,<br>    MIN,<br>}; |
| T | 第一个重载中为源和目的元素类型，第二个重载中为目的元素类型。 |
| mode | 指定[掩码合并模式](../aux_data_types/MaskMergeMode.md)。使用枚举值时，仅支持`MaskMergeMode::ZEROING`（默认值）。 |
| U | 第一个重载中为自动推导的[RegTensor](../register_data_types/RegTensor.md)类型，第二个重载中为源元素类型。 |
| S | 第二个重载中自动推导的目的寄存器类型。 |
| V | 第二个重载中自动推导的源寄存器类型。 |

<!-- npu="960" id21 -->
针对Ascend 960DT系列产品，`mode`还可传入[`const ReduceSpecificMode*`](Reduce.md#reduce-specific-mode)类型的配置指针。
通过`mrgMode`指定掩码合并模式，通过`pos`指定结果的分布方式。配置对象应为具有静态存储期的`constexpr`对象。
<!-- end id21 -->

**表** 函数参数说明

| 参数名 | 描述 |
| --- | --- |
| dstReg | 目的操作数。<br>类型为RegTensor。 |
| srcReg | 源操作数。<br>类型为RegTensor。 |
| mask | 源操作数元素操作的有效指示，详细说明请参考[MaskReg](../register_data_types/MaskReg.md)。 |

## 数据类型

<!-- npu="960" id22 -->
**表** Ascend 960DT系列产品，不同分布方式下的数据类型支持情况

箭头从源类型指向目的类型。单独列出的类型要求源和目的类型相同。

| 操作 | 分布方式 | 支持的元素类型 |
| --- | --- | --- |
| `SUM`（第一个重载） | 连续 | half、int16_t、uint16_t、int32_t、uint32_t、float |
| `SUM`（第一个重载） | 离散 | half、int32_t、uint32_t、float |
| `SUM`（第二个重载） | 连续、离散 | half、int32_t、uint32_t、float、int16_t → int32_t、uint16_t → uint32_t |
| `MAX`、`MIN` | 连续、离散 | half、int16_t、uint16_t、int32_t、uint32_t、float |
<!-- end id22 -->

<!-- npu="950" id8 -->
**表** Ascend 950PR&950DT系列产品，版本ReduceType::SUM数据类型支持情况

| dstReg | srcReg |
| --- | --- |
| half | half |
| int32_t | int32_t |
| int32_t | int16_t |
| uint32_t | uint32_t |
| uint32_t | uint16_t |
| float | float |

**表** Ascend 950PR&950DT系列产品，ReduceType::MAX或ReduceType::MIN数据类型支持情况

| dstReg | srcReg |
| --- | --- |
| half | half |
| int16_t | int16_t |
| uint16_t | uint16_t |
| int32_t | int32_t |
| uint32_t | uint32_t |
| float | float |
<!-- end id8 -->

<!-- npu="x90,9020,9030" id9 -->
**表** KirinX90/Kirin9020/Kirin9030处理器系列产品，版本ReduceType::SUM、ReduceType::MAX、ReduceType::MIN数据类型支持情况

| dstReg | srcReg |
| --- | --- |
| half | half |
| float | float |
<!-- end id9 -->


<!-- npu="9050" id13 -->
**表** Kirin9050处理器系列产品，版本ReduceType::SUM数据类型支持情况

| dstReg | srcReg |
| --- | --- |
| half | half |
| float | float |
| int32_t | int16_t |
| int32_t | int32_t |
| uint32_t | unt16_t |
| uint32_t | uint32_t |

**表** Kirin9050处理器系列产品，版本ReduceType::MAX、ReduceType::MIN数据类型支持情况

| dstReg | srcReg |
| --- | --- |
| half | half |
| float | float |

<!-- end id13 -->

<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reduction_compute/ReduceDataBlock_res.md#id2 -->

## 返回值说明

无

## 约束说明<a name="section177921451558"></a>

- 使用第二个重载时，先指定目的元素类型，再指定源元素类型。`MAX`和`MIN`要求源和目的寄存器类型相同。
- 使用第二个重载时，仅`SUM`支持升精度。
- 对于归约求最大值，max\(-0, +0\) = +0。
- 对于归约求最小值，min\(-0, +0\) = -0。
- 对于归约求数据总和，mask指定源操作数是否参与计算，不参与计算的元素，被当作0进行处理。
- 对于归约求最大值，mask指定源操作数是否参与计算，不参与计算的元素，被当作数据类型的最小值进行处理。
- 对于归约求最小值，mask指定源操作数是否参与计算，不参与计算的元素，被当作数据类型的最大值进行处理。
- mask为空场景及异常值处理参考[mask为空场景及异常值处理](#mask为空场景及异常值处理)。
- 指令内累加顺序采用二叉树累加方式，规则参考[ReduceType::SUM累加顺序](#ReduceType::SUM累加顺序)。


## 关键特性<a name="zh-cn_topic_0000002568852247_section18972943153217"></a>

### ReduceType::SUM累加顺序<a id="ReduceType::SUM累加顺序"></a>

以二叉树累加的方式计算每个DataBlock内的和。

以half类型的数据求和为例，在每个DataBlock内有16个数，通过二叉树的方式，两两相加，计算过程如下图所示：

1. data1和data2相加得到data01，data3和data4相加得到data02，……，data13和data14相加得到data07，data15和data16相加得到data08；
2. data01和data02相加得到data001，data03和data04相加得到data002，……，data07和data08相加得到data004；
3. 以此类推，得到目的操作数为1个half类型的数据sum。

**图1** ReduceDataBlock示意图<a name="zh-cn_topic_0000002568852247_fig10524085414"></a>  
![ReduceDataBlock示意图](../../../../figures/reg_reduce_datablock_index.png "ReduceDataBlock示意图")

### mask为空场景及异常值处理

- 对于归约求数据总和，当DataBlock中的元素均不参与计算时，将目的操作数数据类型的0写入dstReg。
- 对于归约求最大值，当DataBlock中的元素均不参与计算时，将该数据类型的最小值写入dstReg。
- 对于归约求最小值，当DataBlock中的元素均不参与计算时，将该数据类型的最大值写入dstReg。
- 对于归约求最大值/最小值，如果DataBlock中存在nan，将该数据类型的nan写入dstReg。

## 调用示例<a name="section642mcpsimp"></a>

- 连续分布示例

  ```cpp
  template<typename T>
  __simd_vf__ inline void ReduceDataBlockVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr,
      uint32_t count, uint16_t oneRepeatSize, uint16_t repeatTimes)
  {
      AscendC::Reg::RegTensor<T> srcReg;
      AscendC::Reg::RegTensor<T> dstReg;
      AscendC::Reg::MaskReg mask;
      for (uint16_t i = 0; i < repeatTimes; i++) {
          AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
          mask = AscendC::Reg::UpdateMask<T>(count);
          // type = ReduceType::SUM
          AscendC::Reg::ReduceDataBlock<AscendC::Reg::ReduceType::SUM>(dstReg, srcReg, mask);
          // type = ReduceType::MAX
          // AscendC::Reg::ReduceDataBlock<AscendC::Reg::ReduceType::MAX>(dstReg, srcReg, mask);
          // type = ReduceType::MIN
          // AscendC::Reg::ReduceDataBlock<AscendC::Reg::ReduceType::MIN>(dstReg, srcReg, mask);
          AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
      }
  }
  ```

<!-- npu="960" id23 -->
- 按DataBlock离散分布示例

  针对Ascend 960DT系列产品，以下示例通过`&mode`指定离散分布，并使用全掩码。

  ```cpp
  #include "kernel_operator.h"

  using namespace AscendC::Reg;
  // 配置归约结果按DataBlock离散分布。
  static constexpr ReduceSpecificMode mode{
      MaskMergeMode::ZEROING, DistributionPos::DATABLOCK_DISCRETE};

  __simd_callee__ inline void ReduceDataBlockDiscrete(
      RegTensor<int32_t>& dstReg, RegTensor<int16_t> srcReg)
  {
      // 创建全掩码，使所有int16_t源元素参与计算。
      MaskReg mask = CreateMask<int16_t, MaskPattern::ALL>();
      // 使用双类型重载，对每个DataBlock求和并将结果保存为int32_t。
      ReduceDataBlock<ReduceType::SUM, int32_t, int16_t, &mode>(dstReg, srcReg, mask);
  }

  __simd_callee__ inline void ReduceDataBlockFloat(
      RegTensor<float>& dstReg, RegTensor<float> srcReg)
  {
      // 为float源元素创建全掩码。
      MaskReg mask = CreateMask<float, MaskPattern::ALL>();
      // 使用同类型重载，对每个DataBlock求和，结果仍为float类型。
      ReduceDataBlock<ReduceType::SUM, float, &mode>(dstReg, srcReg, mask);
  }
  ```
<!-- end id23 -->
