---
type: API
title: PairReduceElem
description: 将源寄存器中相邻两个数值相加，结果保存在目的寄存器的低位位置。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.compute.reduction
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reduction_compute/PairReduceElem.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-12T03:09:26Z'
platforms:
- '950'
source_headers:
- include/basic_api/kernel_operator_vec_reduce_intf.h
---

# PairReduceElem<a name="ZH-CN_TOPIC_0000002045329737"></a>

## 产品支持情况<a name="section1550532418810"></a>

<!-- npu="960" id16 -->
- Ascend 960DT系列产品：支持
<!-- end id16 -->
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
<!-- npu="x90" id11 -->
- KirinX90处理器系列产品：支持
<!-- end id11 -->
<!-- npu="9020" id9 -->
- Kirin9020处理器系列产品：支持
<!-- end id9 -->
<!-- npu="9030" id10 -->
- Kirin9030处理器系列产品：支持
<!-- end id10 -->
<!-- npu="9050" id15 -->
- Kirin9050处理器系列产品：支持
<!-- end id15 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reduction_compute/PairReduceElem_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_vec_reduce_intf.h"`。

将源寄存器`srcReg`中的元素按顺序两两分组，计算每组中两个相邻元素的和，并将结果写入目的寄存器`dstReg`。默认情况下，各组的和从`dstReg`的低位开始连续存放。

![PairReduceElem示意图](../../../../figures/reg_pair_reduce_elem.png)

<!-- npu="960" id17 -->
针对Ascend 960DT系列产品，可通过`ReduceSpecificMode`的`pos`指定结果的存放方式。

- 连续分布（`CONTINUOUS`，默认）：各DataBlock的求和结果依次紧邻存放在`dstReg`的前半部分，如上图所示。
- 离散分布（`DATABLOCK_DISCRETE`）：每个源DataBlock的求和结果在对应的目的DataBlock内从低位到高位依次写入偶数下标位置，奇数下标位置填0。

以float类型和全掩码为例，每个DataBlock（32字节）包含8个元素。下图仅展示前两个源DataBlock的计算结果。
蓝色方格表示源元素，浅橙色方格表示相邻两个元素的和，灰色方格表示填入的0。

连续分布时，8个结果紧邻存放在目的DataBlock 0中。
离散分布时，3、7、11、15分别存放在目的DataBlock 0的下标0、2、4、6处，19、23、27、31存放在目的DataBlock 1的相同下标处。

![PairReduceElem连续分布与离散分布对比图](../../../../figures/svg/reg_pair_reduce_elem_discrete.drawio.svg)
<!-- end id17 -->

## 函数原型<a name="section620mcpsimp"></a>

```cpp
template <PairReduce type = PairReduce::SUM, typename T = DefaultType,
    auto mode = MaskMergeMode::ZEROING, typename U>
__simd_callee__ inline void PairReduceElem(U& dstReg, U srcReg, MaskReg mask)
```

## 参数说明<a name="section622mcpsimp"></a>

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| type | 具体的PairReduce类型，当前仅支持归约求和计算。<br>enum class PairReduce {<br>    SUM = 0,<br>}; |
| T | 目的操作数和源操作数的数据类型。 |
| mode | 指定[掩码合并模式](../aux_data_types/MaskMergeMode.md)。使用枚举值时，仅支持`MaskMergeMode::ZEROING`（默认值）。 |
| U | 目的操作数和源操作数的[RegTensor](../register_data_types/RegTensor.md)类型，由编译器自动推导，用户不需要填写。 |

<!-- npu="960" id18 -->
针对Ascend 960DT系列产品，`mode`还可传入[`const ReduceSpecificMode*`](Reduce.md#reduce-specific-mode)类型的配置指针。
通过`mrgMode`指定掩码合并模式，通过`pos`指定结果的分布方式。配置对象应为具有静态存储期的`constexpr`对象。
<!-- end id18 -->

**表2** 函数参数说明

| 参数名 | 描述 |
| --- | --- |
| dstReg | 目的操作数。<br>类型为RegTensor。 |
| srcReg | 源操作数。<br>类型为RegTensor。 |
| mask | 源操作数元素操作的有效指示，详细说明请参考[MaskReg](../register_data_types/MaskReg.md)。 |

## 数据类型

支持的数据类型为：half、float。

## 返回值说明

无

## 约束说明<a name="section177921451558"></a>

- mask指定源操作数是否参与计算，不参与计算的元素，被当作0进行累加。例如：
  - 若连续两个元素a、b均不参与计算，目的操作数结果为0。
  - 若连续两个元素a、b仅元素a参与计算，目的操作数结果为a。
  - 若连续两个元素a、b仅元素b参与计算，目的操作数结果为b。

- 默认情况下，`dstReg`的前半部分存放有效结果，后半部分填充为0。搬出至Unified Buffer（UB）时，可使用`MaskPattern::H`仅搬出前半部分，避免覆盖相邻数据。
<!-- npu="960" id20 -->
- 针对Ascend 960DT系列产品，采用离散分布时，需读取每个DataBlock内偶数下标位置的结果。仅搬出`dstReg`的前半部分会遗漏后半部分DataBlock中的结果。
<!-- end id20 -->

<!-- npu="x90" id13 -->
- 针对KirinX90处理器系列产品，支持数据类型为：half、float。
<!-- end id13 -->
<!-- npu="9020" id8 -->
- 针对Kirin9020处理器系列产品，支持数据类型为：half、float。
<!-- end id8 -->
<!-- npu="9030" id12 -->
- 针对Kirin9030处理器系列产品，支持数据类型为：half、float。
<!-- end id12 -->
<!-- npu="9050" id14 -->
- 针对Kirin9050处理器系列产品，支持数据类型为：half、float。
<!-- end id14 -->

## 调用示例<a name="section642mcpsimp"></a>

- 连续分布示例

  ```cpp
  template<typename T>
  __simd_vf__ inline void PairReduceElemVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr,
      uint32_t count, uint16_t oneRepeatSize, uint16_t repeatTimes)
  {
      AscendC::Reg::RegTensor<T> srcReg;
      AscendC::Reg::RegTensor<T> dstReg;
      AscendC::Reg::MaskReg calMask;
      AscendC::Reg::MaskReg carryMask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::H>();
      uint16_t dstOneRepeatSize = oneRepeatSize >> 1;
      for (uint16_t i = 0; i < repeatTimes; i++) {
          AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
          calMask = AscendC::Reg::UpdateMask<T>(count);
          AscendC::Reg::PairReduceElem<AscendC::Reg::PairReduce::SUM>(dstReg, srcReg, calMask);
          AscendC::Reg::StoreAlign(dstAddr + i * dstOneRepeatSize, dstReg, carryMask);
      }
  }
  ```

<!-- npu="960" id21 -->
- 按DataBlock离散分布示例

  针对Ascend 960DT系列产品，以下示例通过`&mode`指定离散分布，并使用全掩码。

  ```cpp
  #include "kernel_operator.h"

  using namespace AscendC::Reg;
  static constexpr ReduceSpecificMode mode{
      MaskMergeMode::ZEROING, DistributionPos::DATABLOCK_DISCRETE};

  __simd_callee__ inline void PairReduceElemDiscrete(
      RegTensor<float>& dstReg, RegTensor<float> srcReg)
  {
      MaskReg mask = CreateMask<float, MaskPattern::ALL>();
      PairReduceElem<PairReduce::SUM, float, &mode>(dstReg, srcReg, mask);
  }
  ```
<!-- end id21 -->
