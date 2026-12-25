---
type: API
title: Exp
description: 单目矢量计算接口，对输入tensor按元素取自然指数。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/basic_arithmetic/Exp.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-11-03T03:31:27Z'
platforms:
- '950'
- a2
- a3
- 310p
- 310b
- '910'
- kirin_x90
- kirin_9030
source_headers:
- include/basic_api/kernel_operator_vec_unary_intf.h
---

# Exp<a name="ZH-CN_TOPIC_0000001530181537"></a>

## 产品支持情况<a name="section1550532418810"></a>

### 不传入config的原型

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：不支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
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
- Atlas推理系列产品AI Core：支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：支持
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/basic_arithmetic/Exp_res.md#id1 -->

### 传入config的原型

<!-- npu="960" id12 -->
- Ascend 960DT系列产品：支持
<!-- end id12 -->
<!-- npu="950" id13 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id13 -->
<!-- npu="A3" id14 -->
- Atlas A3系列产品：不支持
<!-- end id14 -->
<!-- npu="910b" id15 -->
- Atlas A2系列产品：不支持
<!-- end id15 -->
<!-- npu="310b" id16 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id16 -->
<!-- npu="310p" id17 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id17 -->
<!-- npu="310p" id18 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id18 -->
<!-- npu="910" id19 -->
- Atlas训练系列产品：不支持
<!-- end id19 -->
<!-- npu="x90" id20 -->
- KirinX90处理器系列产品：不支持
<!-- end id20 -->
<!-- npu="9020" id21 -->
- Kirin9020处理器系列产品：不支持
<!-- end id21 -->
<!-- npu="9030" id22 -->
- Kirin9030处理器系列产品：不支持
<!-- end id22 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/basic_arithmetic/Exp_res.md#id2 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/kernel_operator_vec_unary_intf.h"`。

Exp属于单目矢量类计算接口，负责将输入的tensor按元素取自然指数。计算公式如下：

$dst_i = e^{src_i}$

## 函数原型<a name="section620mcpsimp"></a>

- 传入config的原型

    - tensor前n个数据连续计算

        ```cpp
        template <typename T, const ExpConfig& config = DEFAULT_EXP_CONFIG>
        __aicore__ inline void Exp(const LocalTensor<T>& dst, const LocalTensor<T>& src, const int32_t& count)
        ```

    - tensor高维切分计算
        - mask逐bit模式

            ```cpp
            template <typename T, bool isSetMask = true, const ExpConfig& config = DEFAULT_EXP_CONFIG>
            __aicore__ inline void Exp(const LocalTensor<T>& dst, const LocalTensor<T>& src, uint64_t mask[], const uint8_t repeatTime, const UnaryRepeatParams& repeatParams)
            ```

        - mask连续模式

            ```cpp
            template <typename T, bool isSetMask = true, const ExpConfig& config = DEFAULT_EXP_CONFIG>
            __aicore__ inline void Exp(const LocalTensor<T>& dst, const LocalTensor<T>& src, uint64_t mask, const uint8_t repeatTime, const UnaryRepeatParams& repeatParams)
            ```

- 不传入config的原型

    - tensor前n个数据连续计算

        ```cpp
        template <typename T>
        __aicore__ inline void Exp(const LocalTensor<T>& dst, const LocalTensor<T>& src, const int32_t& count)
        ```

    - tensor高维切分计算
        - mask逐bit模式

            ```cpp
            template <typename T, bool isSetMask = true>
            __aicore__ inline void Exp(const LocalTensor<T>& dst, const LocalTensor<T>& src, uint64_t mask[], const uint8_t repeatTime, const UnaryRepeatParams& repeatParams)
            ```

        - mask连续模式

            ```cpp
            template <typename T, bool isSetMask = true>
            __aicore__ inline void Exp(const LocalTensor<T>& dst, const LocalTensor<T>& src, uint64_t mask, const uint8_t repeatTime, const UnaryRepeatParams& repeatParams)
            ```

## 参数说明<a name="section176711403104"></a>

**表1** 模板参数说明

| 参数名 | 描述 |
|---|---|
| T | 操作数数据类型。 |
| isSetMask | 是否在接口内部设置mask。<br>&bull; true，表示在接口内部设置mask。<br>&bull; false，表示在接口外部设置mask，开发者需要使用[SetVectorMask](../mask_operations/SetVectorMask.md)接口设置mask值。这种模式下，接口入参中的mask值设置为占位符`MASK_PLACEHOLDER`，用于占位，无实际含义。 |
| <!-- npu="950,960" id23 -->config<!-- end id23 --> | <!-- npu="950,960" id24 --><!-- npu="960" id25 -->该参数支持Ascend 960DT系列产品。<br><!-- end id25 --><!-- npu="950" id26 -->该参数支持Ascend 950PR&950DT系列产品。<br><!-- end id26 -->用于配置精度计算模式，ExpConfig类型，定义如下：<br>enum&nbsp;class&nbsp;ExpAlgo&nbsp;{<br>&nbsp;&nbsp;&nbsp;&nbsp;INTRINSIC&nbsp;=&nbsp;0,<br>&nbsp;&nbsp;&nbsp;&nbsp;PRECISION_1ULP_FTZ_TRUE,<br>&nbsp;&nbsp;&nbsp;&nbsp;PRECISION_1ULP_FTZ_FALSE,<br>};<br>struct&nbsp;ExpConfig&nbsp;{<br>&nbsp;&nbsp;&nbsp;&nbsp;ExpAlgo&nbsp;algo&nbsp;=&nbsp;ExpAlgo::INTRINSIC;<br>};<br>通过ExpConfig结构体的参数algo来选择Exp算法并配置[Subnormal](../../data_structures/builtin_data_types.md#p7381131713310)模式，详细说明请参考[关键特性说明](#exp-key-features)。<br>algo的取值如下：<br>&bull; ExpAlgo::INTRINSIC：默认算法，最大精度误差为1ulp。对于half、float类型，Subnormal处理受编译选项--cce-ftz控制（默认值为true）。<br>&bull; ExpAlgo::PRECISION_1ULP_FTZ_TRUE：使用单指令计算，最大精度误差为1ulp。<br>&bull; ExpAlgo::PRECISION_1ULP_FTZ_FALSE：通过软件仿真实现，支持Subnormal数据计算，最大精度误差为1ulp。<br><!-- npu="960" id27 -->针对Ascend 960DT系列产品，通过ExpConfig结构体的参数precision来设置half数据类型的计算精度，precision取值如下：<br>&bull;ExpPrecision::NORMAL，以half数据类型直接参与运算，最大误差为1ULP。<br>&bull;ExpPrecision::HIGH，升精度到float类型进行计算，输出仍为half类型，误差为0ULP。<br><!-- end id27 --><br>该参数的默认值DEFAULT_EXP_CONFIG的取值如下：<br><pre>constexpr&nbsp;ExpConfig&nbsp;DEFAULT_EXP_CONFIG&nbsp;=&nbsp;{&nbsp;ExpAlgo::INTRINSIC,&nbsp;ExpPrecision::NORMAL};</pre>调用本原型时若不显式传入config参数，则默认使用DEFAULT_EXP_CONFIG，此时行为与不传入config参数的原型等价。<!-- end id24 --> |

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输出 | 目的操作数。<br>类型为LocalTensor，支持的TPosition为VECIN/VECCALC/VECOUT。<br>地址对齐约束参考[通用地址对齐约束](../../../general_description_and_constraints.md)。 |
| src | 输入 | 源操作数。<br>类型为LocalTensor，支持的TPosition为VECIN/VECCALC/VECOUT。<br>地址对齐约束参考[通用地址对齐约束](../../../general_description_and_constraints.md)。 |
| count | 输入 | 参与计算的元素个数。关于该参数的具体说明请参考[连续计算](../SIMD_compute/continuous_compute.md)。 |
| mask[]/mask | 输入 | mask用于控制每次迭代内参与计算的元素。详细设置参考[掩码](../SIMD_compute/mask.md)。 |
| repeatTime | 输入 | 重复迭代次数。矢量计算单元，每次读取连续的256Bytes数据进行计算，为完成对输入数据的处理，必须通过多次迭代（repeat）才能完成所有数据的读取与计算。repeatTime表示迭代的次数。<br>关于该参数的具体说明请参考[高维切分](../SIMD_compute/high_dim_split.md)。 |
| repeatParams | 输入 | 控制操作数地址步长的参数。[UnaryRepeatParams](../../aux_data_structures/UnaryRepeatParams.md)类型，包含操作数相邻迭代间相同DataBlock的地址步长，操作数同一迭代内不同DataBlock的地址步长等参数。<br>相邻迭代间的地址步长参数说明请参考[repeatStride](../SIMD_compute/high_dim_split.md)；同一迭代内DataBlock的地址步长参数说明请参考[dataBlockStride](../SIMD_compute/high_dim_split.md)。 |

## 数据类型

T支持的数据类型为：half、float。
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/basic_arithmetic/Exp_res.md#id3 -->

## 返回值说明<a name="section14483414194"></a>

无

## 约束说明<a name="section633mcpsimp"></a>

- 操作数地址对齐要求请参见[通用地址对齐约束](../../../general_description_and_constraints.md)。
- 操作数地址重叠约束请参考[通用地址重叠约束](../../../general_description_and_constraints.md)。

<!-- npu="A3,910b,950,960" id28 -->
- 当参数count或repeatTime取值为0时，该接口的行为如下：
  <!-- npu="950,960" id29 -->
  - 针对如下型号，该接口通过VF调用[Reg矢量计算API](../../reg_vector_compute/reg_vector_compute.md)实现兼容，当参数count或repeatTime取值为0时，软仿行为不保证该接口被视为NOP（空操作）。
    <!-- npu="960" id30 -->
    - Ascend 960DT系列产品
    <!-- end id30 -->

    <!-- npu="950" id31 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id31 -->
  <!-- end id29 -->

  <!-- npu="A3,910b" id32 -->
  - 针对如下型号，当参数count或repeatTime取值为0时，不会执行计算操作，不会对目的操作数进行写入，该接口将被视为NOP（空操作）。
    <!-- npu="A3" id33 -->
    - Atlas A3系列产品
    <!-- end id33 -->

    <!-- npu="910b" id34 -->
    - Atlas A2系列产品
    <!-- end id34 -->
  <!-- end id32 -->
<!-- end id28 -->

<!-- npu="950,960" id35 -->
- 对Unified Buffer（UB）空间的占用说明。针对Ascend 950PR&950DT系列产品<!-- npu="960" id36 -->、Ascend 960DT系列产品<!-- end id36 -->：
  - tensor高维切分计算占用8KB UB。
  - tensor前n个数据连续计算不涉及8KB UB的占用。
<!-- end id35 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/basic_arithmetic/Exp_res.md#id4 -->

<!-- npu="950,960" id37 -->
## 关键特性<a id="exp-key-features"></a>

- 针对如下产品：
  <!-- npu="960" id38 -->
  - Ascend 960DT系列产品
  <!-- end id38 -->

  <!-- npu="950" id39 -->
  - Ascend 950PR&950DT系列产品
  <!-- end id39 -->

### 最大精度误差

ExpAlgo::INTRINSIC、ExpAlgo::PRECISION_1ULP_FTZ_TRUE和ExpAlgo::PRECISION_1ULP_FTZ_FALSE的最大精度误差均为1ulp。

### 配置Subnormal模式

FTZ（Flush-To-Zero）：一种浮点运算模式，当结果为[Subnormal](../../data_structures/builtin_data_types.md#p7381131713310)时，将其直接清零（近似为0），而非保留其精确的微小数值。

#### 默认算法

ExpAlgo::INTRINSIC为默认算法。--cce-ftz=false时保留Subnormal；--cce-ftz=true（默认值）时采用FTZ模式。

#### 显式指定的算法

- ExpAlgo::PRECISION_1ULP_FTZ_TRUE使用单指令计算，始终采用FTZ模式。
- ExpAlgo::PRECISION_1ULP_FTZ_FALSE通过软件仿真实现，支持Subnormal数据计算。

<!-- npu="960" id40 -->
#### 配置half精度模式

该特性仅支持Ascend 960DT系列产品，配置后half数据类型会先升精度到float类型进行计算，再将计算结果以饱和模式转化为half数据类型输出。
<!-- end id40 -->

#### 使用建议

由于保留Subnormal的计算行为通过软件仿真实现，在--cce-ftz=true（默认值）时，一般场景建议使用默认的ExpAlgo::INTRINSIC或显式选择ExpAlgo::PRECISION_1ULP_FTZ_TRUE，以获得更好的性能；需要精确输出Subnormal时，使用ExpAlgo::PRECISION_1ULP_FTZ_FALSE。
<!-- end id37 -->

## 调用示例<a name="section176061616102911"></a>

- tensor高维切分计算样例-mask连续模式

    ```cpp
    uint64_t mask = 256 / sizeof(half);
    // repeatTime = 4, 128 elements one repeat, 512 elements total.
    // dstBlkStride, srcBlkStride = 1, no gap between blocks in one repeat.
    // dstRepStride, srcRepStride = 8, no gap between repeats.
    AscendC::Exp(dstLocal, srcLocal, mask, 4, { 1, 1, 8, 8 });
    ```

- tensor高维切分计算样例-mask逐bit模式

    ```cpp
    uint64_t mask[2] = { UINT64_MAX, UINT64_MAX };
    // repeatTime = 4, 128 elements one repeat, 512 elements total.
    // dstBlkStride, srcBlkStride = 1, no gap between blocks in one repeat.
    // dstRepStride, srcRepStride = 8, no gap between repeats.
    AscendC::Exp(dstLocal, srcLocal, mask, 4, { 1, 1, 8, 8 });
    ```

- tensor前n个数据计算接口样例

    ```cpp
    AscendC::Exp(dstLocal, srcLocal, 512);
    ```

    <!-- npu="950,960" id41 -->
    <!-- npu="960" id42 -->
    以下示例支持Ascend 960DT系列产品。
    <!-- end id42 -->

    <!-- npu="950" id43 -->
    以下示例支持Ascend 950PR&950DT系列产品。
    <!-- end id43 -->

    ```cpp
    static constexpr ExpConfig config = { ExpAlgo::PRECISION_1ULP_FTZ_FALSE , ExpPrecision::NORMAL};
    AscendC::Exp<T, config>(dstLocal, srcLocal, 512);
    ```
    <!-- end id41 -->

结果示例如下：

```bash
输入数据srcLocal：[0.0 1.0 2.0 3.0 ...]
输出数据dstLocal：[1.0 2.719 7.391 20.08 ...]
```
