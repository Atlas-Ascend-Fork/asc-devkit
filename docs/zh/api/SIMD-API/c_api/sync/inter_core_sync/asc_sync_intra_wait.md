---
okftype: reference.api
description: "单AI Core内AIC与单个AIV核间同步的等待侧接口，与asc_sync_intra_arrive配对实现模式4同步：阻塞指定流水后续指令直到sync_id计数器非0并减1，须遵守AIC与AIV的跨核ID映射。"
tag:
  - roles: [control]
  - operations: [synchronization]
  - traits: [inter_core_synchronization]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_intra_arrive.md
    kind: requires
    condition: "必须与该到达侧按跨核ID映射配对使用，否则出现未定义行为"
  - path: docs/zh/api/SIMD-API/c_api/sync/overview.md
    kind: related
    condition: "四种核间同步模式与模式4的总体说明"
version: ">=9.1.0"
version_changes:
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增对 Ascend 960DT 系列产品（NPU 架构版本 9201）的支持。"
---
# asc_sync_intra_wait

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/sync/inter_core_sync/asc_sync_intra_wait_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/sync/sync.h"`。

本接口与[asc_sync_intra_arrive](asc_sync_intra_arrive.md)配对使用，实现单AI Core内AIC与单个AIV之间的同步（[四种核间同步模式](../overview.md#fig_sync_control_mode)中的模式4），核间同步实现的原理如下：

- 单个AIV等待AIC的场景：
  - 单AI Core内AIC执行`asc_sync_intra_arrive`后向调度模块发送通知，接着调度模块将该AI Core内单个AIV对应`sync_id`的计数器增加1。
  - 单个AIV上配对的`asc_sync_intra_wait`检测到对应`sync_id`的计数器非0后解除阻塞并将计数器减1。
- AIC等待单个AIV的场景：
  - 单AI Core内单个AIV执行`asc_sync_intra_arrive`后向调度模块发送通知，接着调度模块将AIC对应`sync_id`的计数器增加1。
  - AIC上配对的`asc_sync_intra_wait`检测到对应`sync_id`的计数器非0后解除阻塞并将计数器减1。

<!-- npu="950" id9 -->
该同步模式的具体执行原理，请参考[单个AI Core中AIC与单个AIV同步（模式4）](key_features.md#single_ai_core_aic_single_aiv_sync)中的代码片段及配套时序图。
<!-- end id9 -->

## 函数原型

```c
__aicore__ inline void asc_sync_intra_wait(pipe_t pipe,
                                           uint64_t sync_id)
```

## 参数说明

<!-- npu="960" id10 -->
**表** 参数说明（Ascend 960DT系列产品）

| 参数名 | 输入/输出 | 描述 |
| :---  | :--- | :--- |
| pipe | 输入 | 标识阻塞哪条流水的后续指令，直到对应`sync_id`的计数器非0。<br>参数的类型是`pipe_t`枚举，各个枚举取值的含义请参考[硬件流水类型](../overview.md#硬件流水类型)。<br>AIC和AIV支持的`pipe`取值请参考[约束说明](#supported_pipe_combinations_9201)。 |
| sync_id | 输入 | 核间同步的标记，用于标识同一组同步信号。每个`sync_id`各自拥有独立的4位计数器。一个AI Core由1个AIC与1个AIV构成，AIC侧拥有16个`sync_id`（0~15），AIV侧拥有16个`sync_id`（0~15）。<br>同步时`asc_sync_intra_arrive`与`asc_sync_intra_wait`的`sync_id`对应关系请参考[约束说明](#约束说明)。 |
<!-- end id10 -->

<!-- npu="950" id11 -->
**表** 参数说明（Ascend 950PR&950DT系列产品）

| 参数名 | 输入/输出 | 描述 |
| :---  | :--- | :--- |
| pipe | 输入 | 标识阻塞哪条流水的后续指令，直到对应`sync_id`的计数器非0。<br>参数的类型是`pipe_t`枚举，各个枚举取值的含义请参考[硬件流水类型](../overview.md#硬件流水类型)。<br>AIC和AIV支持的`pipe`取值请参考[约束说明](#supported_pipe_combinations_3510)。 |
| sync_id | 输入 | 核间同步的标记，用于标识同一组同步信号。每个`sync_id`各自拥有独立的4位计数器。一个AI Core由1个AIC与2个AIV构成，AIC侧拥有32个`sync_id`（0~31），每个AIV侧各拥有16个`sync_id`（0~15）。<br>同步时`asc_sync_intra_arrive`与`asc_sync_intra_wait`的`sync_id`对应关系请参考[约束说明](#约束说明)。 |
<!-- end id11 -->

## 返回值说明

无

## 流水类型

PIPE_S

## 约束说明

<!-- npu="960" id12 -->
针对Ascend 960DT系列产品，约束如下：

- 调用本接口的核函数（Kernel）不能使用`__cube__`或`__vector__`[函数执行空间限定符](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#函数执行空间限定符)。使用这两种函数执行空间限定符时，硬件不会开启调度模块，无法正常进行核间同步。对于`asc_sync_intra_arrive`和`asc_sync_intra_wait`这对接口，支持的函数执行空间限定符为`__mix__(1, 1)`。
- 针对`asc_sync_intra_wait`接口，传入的`pipe`参数**生效**，AIC和AIV支持的`pipe`取值如[表2](#aic_aiv_supported_pipe_9201)所示。<a id="supported_pipe_combinations_9201"></a>

  **表2** AIC和AIV支持的`pipe`取值<a id="aic_aiv_supported_pipe_9201"></a>

  | 核类型 | 支持的pipe取值 |
  | :--- | :--- |
  | AIC | `PIPE_S`、`PIPE_M`、`PIPE_MTE1`、`PIPE_MTE2`、`PIPE_FIX` |
  | AIV | `PIPE_S`、`PIPE_MTE2`、`PIPE_MTE3`、`PIPE_V` |

- 用户需要确保配套使用（`sync_id`必须完全一致）`asc_sync_intra_arrive`和`asc_sync_intra_wait`，否则会出现未定义行为。
- 每个计数器最多连续累加15次（此时计数器的值为15），必须保证计数器的值不超过15，否则触发异常。
- 本接口会阻塞`pipe`流水中的后续指令；对应`sync_id`的计数器非0时解除阻塞，并将计数器减1。
- AIC的`sync_id`取值范围为[0, 15]，超出范围值会被按位宽截断处理为低4位（例如，syncId=16时，截取后为0；syncId=17时，截取后为1）。
- AIV的`sync_id`取值范围为[0, 15]，超出范围值会被按位宽截断处理为低4位（例如，syncId=16时，截取后为0；syncId=17时，截取后为1）。

- 9201架构通过软仿兼容`__mix__(1, 2)`类型算子，详细说明请参考[mix(1,2)算子兼容模式迁移指导](../../../../../guide/cross_gen_migration_guide/9201_arch_migration/3510_to_9201_guide/aic_aiv_ratio_migration.md)，若追求算子的极致性能，推荐按照9201原生的1:1核配比进行算子改写。
<!-- end id12 -->

<!-- npu="950" id13 -->
针对Ascend 950PR&950DT系列产品，约束如下：

- 调用本接口的核函数（Kernel）不能使用`__cube__`或`__vector__`[函数执行空间限定符](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#函数执行空间限定符)。使用这两种函数执行空间限定符时，硬件不会开启调度模块，无法正常进行核间同步。对于`asc_sync_intra_arrive`和`asc_sync_intra_wait`这对接口，支持的函数执行空间限定符为`__mix__(1, 2)`。
- 针对`asc_sync_intra_wait`接口，传入的`pipe`参数**生效**，AIC和AIV支持的`pipe`取值如[表3](#aic_aiv_supported_pipe_3510)所示。<a id="supported_pipe_combinations_3510"></a>

  **表3** AIC和AIV支持的`pipe`取值<a id="aic_aiv_supported_pipe_3510"></a>

  | 核类型 | 支持的pipe取值 |
  | :--- | :--- |
  | AIC | `PIPE_S`、`PIPE_M`、`PIPE_MTE1`、`PIPE_MTE2`、`PIPE_FIX` |
  | AIV | `PIPE_S`、`PIPE_MTE2`、`PIPE_MTE3`、`PIPE_V` |

- 与其它核间同步模式不同，本接口与`asc_sync_intra_arrive`配对使用时，**不要求**`arrive`与`wait`传入的`sync_id`相同，而是要求二者符合如下跨核ID映射关系，否则会出现未定义行为。<a id="sync_id_mapping"></a>
    - AIV0中调用的`asc_sync_intra_arrive`接口的`sync_id`取值为0~15，分别与AIC中调用的`asc_sync_intra_wait`接口的`sync_id`取值0~15对应。
    - AIV1中调用的`asc_sync_intra_arrive`接口的`sync_id`取值为0~15，分别与AIC中调用的`asc_sync_intra_wait`接口的`sync_id`取值16~31对应。
    - AIC中调用的`asc_sync_intra_arrive`接口的`sync_id`取值为0~15，分别与AIV0中调用的`asc_sync_intra_wait`接口的`sync_id`取值0~15对应。
    - AIC中调用的`asc_sync_intra_arrive`接口的`sync_id`取值为16~31，分别与AIV1中调用的`asc_sync_intra_wait`接口的`sync_id`取值0~15对应。
- 每个计数器最多连续累加15次（此时计数器的值为15），必须保证计数器的值不超过15，否则触发异常。
- 本接口会阻塞`pipe`流水中的后续指令；对应`sync_id`的计数器非0时解除阻塞，并将计数器减1。
- AIC的`sync_id`取值范围为[0, 31]，超出范围值会被按位宽截断处理为低5位（例如，syncId=32时，截取后为0；syncId=33时，截取后为1）。
- AIV的`sync_id`取值范围为[0, 15]，超出范围值会被按位宽截断处理为低4位（例如，syncId=16时，截取后为0；syncId=17时，截取后为1）。
<!-- end id13 -->

## 调用示例

`asc_sync_intra_wait`需与`asc_sync_intra_arrive`配对使用，具体调用示例请参考[asc_sync_intra_arrive调用示例](asc_sync_intra_arrive.md#调用示例)。
