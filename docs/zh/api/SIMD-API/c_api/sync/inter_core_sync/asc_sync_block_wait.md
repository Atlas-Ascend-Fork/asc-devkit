---
okftype: reference.api
description: "单AI Core内AIC与全部AIV核间同步的等待侧接口，与asc_sync_block_arrive配对实现模式2同步：阻塞流水后续指令直到flag_id计数器非0并减1，2201架构上pipe参数不生效而阻塞全部流水。"
tag:
  - roles: [control]
  - operations: [synchronization]
  - traits: [inter_core_synchronization]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_block_arrive.md
    kind: requires
    condition: "必须与该到达侧成对使用且flag_id完全一致，否则出现未定义行为"
  - path: docs/zh/api/SIMD-API/c_api/sync/overview.md
    kind: related
    condition: "四种核间同步模式与模式2的总体说明"
version: ">=9.0.0"
version_changes:
  - since: "9.1.0"
    kind: parameter_added
    scope: "param:pipe"
    scope_basis: resolved
    note: "由9.0.0的asc_sync_block_wait(flagID)调整为asc_sync_block_wait(pipe, flag_id)：新增pipe流水线参数并把flagID更名为flag_id；新增的pipe在3510上生效、在2201上不生效。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增对 Ascend 960DT 系列产品（NPU 架构版本 9201）的支持。"
---
# asc_sync_block_wait

## 产品支持情况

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_block_wait_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/sync/sync.h"`。

本接口与[asc_sync_block_arrive](asc_sync_block_arrive.md)配对使用，实现单AI Core内AIC与全部AIV之间的同步（[四种核间同步模式](../overview.md#fig_sync_control_mode)中的模式2），核间同步实现的原理如下：

- 全部AIV等待单个AIC的场景：
  - 单AI Core内AIC执行`asc_sync_block_arrive`后向调度模块发送通知，接着调度模块将该AI Core内M个AIV各自对应`flag_id`的计数器增加1。
  - 各AIV上配对的`asc_sync_block_wait`检测到对应`flag_id`的计数器非0后解除阻塞并将计数器减1。
- 单个AIC等待全部AIV的场景：
  - 单AI Core内M个AIV都执行`asc_sync_block_arrive`后向调度模块发送通知，接着调度模块将AIC对应`flag_id`的计数器增加1。
  - AIC上配对的`asc_sync_block_wait`检测到对应`flag_id`的计数器非0后解除阻塞并将计数器减1。

<!-- npu="950,A3,910b" id9 -->
该同步模式的具体执行原理，请参考[单个AI Core中AIC与AIV全核同步（模式2）](key_features.md#single_ai_core_aic_aiv_full_sync)中的代码片段及配套时序图。
<!-- end id9 -->

## 函数原型

```c
__aicore__ inline void asc_sync_block_wait(pipe_t pipe,
                                           int64_t flag_id)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| :---  | :--- | :--- |
| pipe | 输入 | 标识阻塞哪条流水上后续指令，直到对应`flag_id`的计数器非0。<br>参数的类型是`pipe_t`枚举，各个枚举取值的含义请参考[硬件流水类型](../overview.md#硬件流水类型)。<br>本接口参数`pipe`是否生效与NPU架构有关，具体请参考[约束说明](#约束说明)。 |
| flag_id | 输入 | 核间同步的标记，用于标识同一组同步信号。取值范围为[0, 15]，每个`flag_id`各自拥有独立的4位计数器。 |

## 返回值说明

无

## 流水类型

PIPE_S

## 约束说明

- 调用本接口的核函数（Kernel）不能使用`__cube__`或`__vector__`[函数执行空间限定符](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#函数执行空间限定符)。使用这两种函数执行空间限定符时，硬件不会开启调度模块，无法正常进行核间同步。
- 对于`asc_sync_block_arrive`和`asc_sync_block_wait`这对接口，不同NPU架构支持的函数执行空间限定符如下：
    <!-- npu="960" id10 -->
    - 针对[NPU架构版本9201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)，支持的函数执行空间限定符为`__mix__(1, 1)`。
    <!-- end id10 -->

    <!-- npu="950,A3,910b" id11 -->
    - 针对[NPU架构版本3510/2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)，支持的函数执行空间限定符为`__mix__(1, 1)`、`__mix__(1, 2)`。
    <!-- end id11 -->
- 针对`asc_sync_block_arrive`接口，传入的`pipe`参数在不同NPU架构中**均生效**；针对`asc_sync_block_wait`接口，传入的`pipe`参数**是否生效与NPU架构有关**，具体情况如下：
    <!-- npu="960,950" id12 -->
    - 针对[NPU架构版本3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)<!-- npu="960" id13 -->、[NPU架构版本9201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)<!-- end id13 -->，硬件支持配置核间同步模式和流水类型，输入参数`pipe`**生效**，此时`asc_sync_block_wait`会阻塞由**`pipe`指定的流水**的后续指令。AIC和AIV支持的`pipe`取值如[表2](#aic_aiv_supported_pipe_3510)所示。

        **表2** NPU架构3510<!-- npu="960" id14 -->、9201<!-- end id14 -->中AIC和AIV支持的`pipe`取值<a id="aic_aiv_supported_pipe_3510"></a>

        | 核类型 | 支持的pipe取值 |
        | :--- | :--- |
        | AIC | `PIPE_S`、`PIPE_M`、`PIPE_MTE1`、`PIPE_MTE2`、`PIPE_FIX` |
        | AIV | `PIPE_S`、`PIPE_MTE2`、`PIPE_MTE3`、`PIPE_V` |
    <!-- end id12 -->
    <!-- npu="A3,910b" id15 -->
    - 针对[NPU架构版本2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)，硬件不支持配置核间同步模式和流水类型，输入参数`pipe`**不生效**，此时`asc_sync_block_wait`会阻塞**全部流水**的后续指令。
    <!-- end id15 -->
- 用户需要确保配套使用（`flag_id`必须完全一致）`asc_sync_block_arrive`和`asc_sync_block_wait`，否则会出现未定义行为。
- 每个计数器最多连续累加15次（此时计数器的值为15），必须保证计数器的值不超过15，否则触发异常。
- `flag_id`取值范围为[0, 15]，超出范围值会被按位宽截断处理为低4位（例如，flag_id=16时，截取后为0；flag_id=17时，截取后为1）。

<!-- npu="960" id16 -->
- 9201架构通过软仿兼容`__mix__(1, 2)`类型算子，详细说明请参考[mix(1,2)算子兼容模式迁移指导](../../../../../guide/cross_gen_migration_guide/9201_arch_migration/3510_to_9201_guide/aic_aiv_ratio_migration.md)，若追求算子的极致性能，推荐按照9201原生的1:1核配比进行算子改写。
<!-- end id16 -->

## 调用示例

`asc_sync_block_wait`需与`asc_sync_block_arrive`配对使用，具体调用示例请参考[asc_sync_block_arrive调用示例](asc_sync_block_arrive.md#调用示例)。
