---
type: API
title: Copy
description: 支持UB之间的数据搬运，支持mask操作和DataBlock间隔操作。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/Copy_UBToUB_mask_highdim_split.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-11-03T03:31:27Z'
platforms:
- '950'
- a2
- a3
- 310b
- kirin_x90
- kirin_9030
source_headers:
- include/basic_api/kernel_operator_data_copy_intf.h
---

# Copy（UBToUB掩码式高维数据搬运）<a name="ZH-CN_TOPIC_0000002575088175"></a>

## 产品支持情况<a name="zh-cn_topic_0000002567699435_section796754519912"></a>

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2推理产品：支持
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
- Kirin9020处理器系列产品：不支持
<!-- end id10 -->
<!-- npu="9030" id11 -->
- Kirin9030处理器系列产品：支持
<!-- end id11 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/Copy_UBToUB_mask_highdim_split_res.md#id1 -->

## 功能说明<a name="zh-cn_topic_0000002567699435_section106841136114319"></a>

头文件路径为：`"basic_api/kernel_operator_data_copy_intf.h"`。

支持Unified Buffer（UB）内部的数据搬运，数据搬运时格式和内容保持不变，支持mask操作和DataBlock间隔操作。

具体支持的数据通路为（以[逻辑位置TPosition](../../aux_data_structures/TPosition.md)表示）：

- UB -> UB
    - VECIN -> VECCALC
    - VECIN -> VECOUT
    - VECCALC -> VECIN
    - VECCALC -> VECOUT
    - VECOUT -> VECIN
    - VECOUT -> VECCALC

## 函数原型<a name="zh-cn_topic_0000002567699435_section82039854412"></a>

- mask逐bit模式

    ```cpp
    template <typename T, bool isSetMask = true>
    __aicore__ inline void Copy(const LocalTensor<T>& dst, const LocalTensor<T>& src, const uint64_t mask[], const uint8_t repeatTime, const CopyRepeatParams& repeatParams)
    ```

- mask连续模式 

    ```cpp
    template <typename T, bool isSetMask = true>
    __aicore__ inline void Copy(const LocalTensor<T>& dst, const LocalTensor<T>& src, const uint64_t mask, const uint8_t repeatTime, const CopyRepeatParams& repeatParams)
    ```

<!-- npu="960,950" id12 -->
- 针对Ascend 960DT系列产品、Ascend 950PR&950DT系列产品，`dst`和`src`可独立传入`__ubuf__ T*`或`LocalTensor`，至少一个操作数为指针。

```cpp
// mask逐bit模式
template <
    typename T = Detail::VecDefault, bool isSetMask = true, typename Operand0, typename Operand1,
    Detail::EnableVecSame<T, Operand0, Operand1> = 0>
__aicore__ inline __inout_pipe__(V) void Copy(
    Operand0 dst, Operand1 src, const uint64_t mask[], const uint8_t repeatTime, const CopyRepeatParams& repeatParams);

// mask连续模式
template <
    typename T = Detail::VecDefault, bool isSetMask = true, typename Operand0, typename Operand1,
    Detail::EnableVecSame<T, Operand0, Operand1> = 0>
__aicore__ inline __inout_pipe__(V) void Copy(
    Operand0 dst, Operand1 src, const uint64_t mask, const uint8_t repeatTime, const CopyRepeatParams& repeatParams);
```

其中`Operand0`、`Operand1`由实参自动推导（最后一个未命名模板参数仅用于类型与可写性检查，用户无需指定）。使用约束请参见[SIMD计算说明中的指针与LocalTensor操作数](../SIMD_compute/overview.md#指针与localtensor操作数)。
<!-- end id12 -->

## 参数说明<a name="zh-cn_topic_0000002567699435_section16128134420472"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | 源操作数或者目的操作数的数据类型。<!-- npu="960,950" id13 -->硬件指针入参时默认从`Operand0`推导；显式指定时须与源、目的元素类型一致。<!-- end id13 -->支持的数据类型请参考[数据类型](#zh-cn_topic_0000002567699435_section4219135304818)。 |
| isSetMask | 是否在接口内部设置mask。<br>&bull; true，表示在接口内部设置mask。<br>&bull; false，表示在接口外部设置mask，开发者需要使用[SetVectorMask](../mask_operations/SetVectorMask.md)接口设置mask值。这种模式下，接口入参中的mask值设置为占位符`MASK_PLACEHOLDER`，用于占位，无实际含义。 |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数，类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor_intro.md)，存储位置为UB，目的地址需要32字节对齐。<!-- npu="960,950" id14 --><br>硬件指针入参时，`dst`为可写的`__ubuf__ T*`，存储位置及对齐要求与LocalTensor相同。<!-- end id14 --> |
| src | 输入 | 源操作数，类型为LocalTensor，存储位置为UB，源地址需要32字节对齐。<!-- npu="960,950" id15 --><br>硬件指针入参时，`src`为`__ubuf__ T*`，存储位置及对齐要求与LocalTensor相同。<!-- end id15 --> |
| mask[]/mask | 输入 | mask用于控制每次迭代内参与计算的元素。详细设置参考[掩码](../SIMD_compute/mask.md)。 |
| repeatTime | 输入 | 重复迭代次数。矢量计算单元，每次读取连续的256字节数据进行计算，为完成对输入数据的处理，必须通过多次迭代（repeat）才能完成所有数据的读取与计算。repeatTime表示迭代的次数。<br>关于该参数的具体描述请参考[高维切分](../SIMD_compute/high_dim_split.md)。|
| repeatParams | 输入 | 控制操作数地址步长的参数。<br>CopyRepeatParams类型，包含操作数相邻迭代间相同DataBlock的地址步长，操作数同一迭代内不同DataBlock的地址步长等参数。CopyRepeatParams参数说明请参考表3。<br>具体定义请参考`${INSTALL_DIR}/asc/include/basic_api/kernel_struct_data_copy.h`，`${INSTALL_DIR}`请替换为CANN软件安装后文件存储路径。 |

**表3**  CopyRepeatParams结构体参数定义

| 参数名 | 描述 |
| --- | --- |
| dstStride | 目的操作数同一迭代内相邻DataBlock的地址步长，数据类型为uint16_t，取值范围：dstStride∈[0, 65535]，单位：DataBlock（32B）。 |
| srcStride | 源操作数同一迭代内相邻DataBlock的地址步长，数据类型为uint16_t，取值范围：srcStride∈[0, 65535]，单位：DataBlock（32B） |
| dstRepeatSize | 目的操作数相邻迭代间相同DataBlock的地址步长，数据类型为uint16_t，取值范围：dstRepeatSize∈[0, 4095]，单位：DataBlock（32B）。 |
| srcRepeatSize | 源操作数相邻迭代间相同DataBlock的地址步长，数据类型为uint16_t，取值范围：srcRepeatSize∈[0, 4095]，单位：DataBlock（32B）。 |

## 数据类型<a name="zh-cn_topic_0000002567699435_section4219135304818"></a>

源操作数和目的操作数支持的数据类型保持一致。

<!-- npu="960" id16 -->

- Ascend 960DT系列产品，支持的数据类型为：int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float。

<!-- end id16 -->

<!-- npu="950" id17 -->

- Ascend 950PR&950DT系列产品，支持的数据类型为：int8_t、uint8_t、fp4x2_e2m1_t、fp4x2_e1m2_t、hifloat8_t、fp8_e8m0_t、fp8_e5m2_t、fp8_e4m3fn_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t。

<!-- end id17 -->

<!-- npu="A3" id18 -->

- Atlas A3系列产品，支持的数据类型为：int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float。

<!-- end id18 -->

<!-- npu="910b" id19 -->

- Atlas A2系列产品，支持的数据类型为：int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float。

<!-- end id19 -->

<!-- npu="310b" id20 -->

- Atlas 200I/500 A2推理产品，支持的数据类型为：int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float。

<!-- end id20 -->

<!-- npu="x90" id21 -->

- KirinX90处理器系列产品，支持的数据类型为：int16_t、uint16_t、half、int32_t、uint32_t、float。

<!-- end id21 -->

<!-- npu="9030" id22 -->

- Kirin9030处理器系列产品，支持的数据类型为：int16_t、uint16_t、half、int32_t、uint32_t、float。

<!-- end id22 -->

## 返回值说明

无

## 约束说明<a name="zh-cn_topic_0000002567699435_section2045914466492"></a>

- 位于UB的地址必须32字节对齐。
- 操作数地址重叠约束请参考[通用地址重叠约束](../../../general_description_and_constraints.md#通用地址重叠约束)。
- CopyRepeatParams结构体参数的值需在取值范围内：

    **表4**  CopyRepeatParams结构体参数取值范围

    | 参数名 | 取值范围 |
    | --- | --- |
    | dstStride | [0, 65535] |
    | srcStride | [0, 65535] |
    | dstRepeatSize | [0, 4095] |
    | srcRepeatSize | [0, 4095] |

<!-- npu="960,950,A3,910b" id23 -->
- 当参数repeatTime取值为0时，该接口的行为如下：
    <!-- npu="960,950" id24 -->
    - 针对如下产品，当参数repeatTime取值为0时，该接口通过VF调用[Reg矢量计算](../../reg_vector_compute/reg_vector_compute.md)API实现兼容，不保证该接口被视为NOP（空操作）。

      <!-- npu="960" id25 -->
      - Ascend 960DT系列产品
      <!-- end id25 -->

      <!-- npu="950" id26 -->
      - Ascend 950PR&950DT系列产品
      <!-- end id26 -->
    <!-- end id24 -->

    <!-- npu="A3,910b" id27 -->
  - 针对如下型号，当参数repeatTime取值为0时，不会执行计算操作，不会对目的操作数进行写入，该接口将被视为NOP（空操作）。
     <!-- npu="A3" id28 -->
    - Atlas A3系列产品
     <!-- end id28 -->
     <!-- npu="910b" id29 -->
    - Atlas A2系列产品
     <!-- end id29 -->
    <!-- end id27 -->
<!-- end id23 -->

- Copy和矢量计算API一样，支持和掩码操作API配合使用。但Counter模式配合高维切分计算API时，和[通用的Counter模式](../SIMD_compute/mask.md#接口内设置mask)有一定差异。具体差异如下：
    - 通用的Counter模式：Mask代表**整个矢量计算参与计算的元素个数，迭代次数不生效。**
    - Copy高维切分计算API的Counter模式：Mask代表**每次Repeat中处理的元素个数，迭代次数生效。**
    图1中Copy高维切分计算API的Counter模式时，迭代次数生效，每次迭代参与计算的DataBlock个数可通过Mask计算得出：

    $$
    \text{N}=\text{ceil}(\text{Mask}*\text{sizeof(T)}/\text{datablockSize})
    $$

    **图1**  Copy高维切分计算API的Counter模式  
    ![](../../../../figures/repeat-times-12.png)

## 调用示例<a name="zh-cn_topic_0000002567699435_section088124295117"></a>

```cpp
    if constexpr (scenarioNum == 1) {
        // 场景1：[1, 512]数据搬运，mask连续模式，源和目的空间一样大。
        // mask=64表示每次迭代处理64个int32元素。
        // repeatTime=8表示迭代8次，共处理512个元素。
        // srcStride=1, dstStride=1：同一迭代内DataBlock无间隙。
        // srcRepeatSize=8, dstRepeatSize=8：相邻迭代间步长为8个block（每个block 8个int32元素）。
        uint64_t mask = 64;
        AscendC::Copy(dstLocal, srcLocal, mask, 8, {1, 1, 8, 8});
    } else if constexpr (scenarioNum == 2) {
        // 场景2：从[18, 64]的数据里搬运[18, 8]的数据量。
        // 源数据shape: [18, 64]，共1152个元素。
        // 目的数据shape: [18, 8]，共144个元素。
        // 每次迭代处理一行中的8个元素，共18次迭代。
        // mask=8：每次迭代处理8个元素。
        // repeatTime=18：迭代18次（对应18行）。
        // srcStride=1, dstStride=1：同一迭代内无间隙。
        // srcRepeatSize=8：源每次迭代后跳过64个元素（跳到下一行起始位置）。
        // dstRepeatSize=1：目的每次迭代后跳过8个元素（紧凑排列下一行）。
        uint64_t mask = 8;
        AscendC::Copy(dstLocal, srcLocal, mask, 18, {1, 1, 1, 8});
    } else if constexpr (scenarioNum == 3) {
        // 场景3：从[18, 64]搬运[18, 8]数据，Counter模式。
        // 源数据shape: [18, 64]，共1152个元素。
        // 目的数据shape: [18, 8]，共144个元素。
        // Counter模式下，Mask代表每次Repeat中处理的元素个数。
        // mask=144：每次迭代处理144个元素。
        // repeatTime=1：迭代1次（对应18行）。
        // srcStride=8：源数据两个DataBlock地址步长为8（每次选择每一行的起始DataBlock）。
        // dstStride=1：目的数据连续存放无间隙。
        // srcRepeatSize=8, dstRepeatSize=8：repeatTime=1场景下该参数无效。
        AscendC::SetMaskCount();
        AscendC::SetVectorMask<int32_t, AscendC::MaskMode::COUNTER>(144);
        AscendC::Copy<int32_t, false>(dstLocal, srcLocal, AscendC::MASK_PLACEHOLDER, 1, {1, 8, 8, 8});
        AscendC::SetMaskNorm();
        AscendC::ResetMask();
    } else {
        uint64_t mask = 64;
        AscendC::Copy(dstLocal, srcLocal, mask, 8, {1, 1, 8, 8});
    }
```

完整样例请参考[Copy样例](../../../../../../../examples/01_simd_cpp_api/03_basic_api/00_data_movement/copy_ub2ub)。

<!-- npu="950" id30 -->
### 指针调用示例

以下示例仅支持Ascend 950PR&950DT系列产品。

```cpp
// dstLocal/srcLocal为按本页要求分配并同步的UB缓冲区，容量至少为64个float。
__ubuf__ float* dstPtr = (__ubuf__ float*)dstLocal.GetPhyAddr();
__ubuf__ float* srcPtr = (__ubuf__ float*)srcLocal.GetPhyAddr();
AscendC::CopyRepeatParams params{1, 1, 8, 8};
AscendC::Copy(dstPtr, srcLocal, uint64_t(64), uint8_t(1), params);
AscendC::PipeBarrier<PIPE_V>();
uint64_t bits[2] = {0xFFFFFFFFFFFFFFFF, 0};
AscendC::Copy(dstLocal, srcPtr, bits, uint8_t(1), params);
```
<!-- end id30 -->
