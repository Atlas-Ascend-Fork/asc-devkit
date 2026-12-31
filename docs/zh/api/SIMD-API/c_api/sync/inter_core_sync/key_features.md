---
okftype: reference.concept
description: "核间同步关键特性：按模式0、模式1、模式2和模式4分别说明AI Core核间、AIV核间、AIC与AIV之间、AIC与单个AIV之间同步的计数器加减与阻塞解除原理，给出arrive与wait配对约束，并说明不同NPU架构上的pipe参数生效范围、模式4的架构限制及模式2与模式4的使用关系。"
---
# 关键特性说明<a id="inter_core_sync_key_features"></a>

如图1所示，本章节将配合时序图介绍四对核间同步接口支持的四种同步控制模式各自实现的原理。

- 模式0：AI Core核间的同步控制。对于AIC全核场景，同步所有的AIC核，直到所有的AIC核都执行到`asc_sync_inter_arrive`时，`asc_sync_inter_wait`后续的全部流水或者由`pipe`参数指定的流水（与NPU架构有关）中的指令才会执行；对于AIV全核场景，同步所有的AIV核，直到所有的AIV核都执行到`asc_sync_inter_arrive`时，`asc_sync_inter_wait`后续的全部流水或者由`pipe`参数指定的流水（与NPU架构有关）中的指令才会执行。
- 模式1：AI Core内部，AIV核之间的同步控制。如果两个AIV核都运行了`asc_sync_subblock_arrive`，`asc_sync_subblock_wait`后续的全部流水或者由`pipe`参数指定的流水（与NPU架构有关）中的指令才会执行。
- 模式2：AI Core内部，AIC与AIV之间的同步控制。在AIC核执行`asc_sync_block_arrive`之后，两个AIV上`asc_sync_block_wait`后续的全部流水或者由`pipe`参数指定的流水（与NPU架构有关）中的指令才会继续执行；两个AIV都执行`asc_sync_block_arrive`后，AIC上`asc_sync_block_wait`后续的全部流水或者由`pipe`参数指定的流水（与NPU架构有关）中的指令才能执行。
- 模式4：AI Core内部，AIC与单个AIV之间的同步控制。在AIC核执行`asc_sync_intra_arrive`之后，单个AIV上`asc_sync_intra_wait`后续的由`pipe`参数指定的流水中的指令才会继续执行；单个AIV执行`asc_sync_intra_arrive`后，AIC上`asc_sync_intra_wait`后续的由`pipe`参数指定的流水中的指令才能执行。该模式在[NPU架构版本3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)<!-- npu="960" id1 -->和[NPU架构版本9201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)<!-- end id1 -->上支持。

> [!NOTE]说明
> `asc_sync_inter_wait`、`asc_sync_subblock_wait`、`asc_sync_block_wait`接口阻塞的流水类型因NPU架构而异：
>
> - 在[NPU架构版本2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)上，上述接口传入的`pipe`参数无效，无论取何值都阻塞全部流水的后续指令。
> - 在[NPU架构版本3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)<!-- npu="960" id2 -->和[NPU架构版本9201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)<!-- end id2 -->上，上述接口传入的`pipe`参数生效，阻塞由`pipe`参数指定的流水的后续指令。

**图1**  同步控制模式示意图<a id="sync_control_mode_diagram"></a>    
![](../../../../figures/3510_sync_control_mode_diagram.png "同步控制模式示意图")

<!-- npu="960" id3 -->
**9201架构**（Ascend 960DT系列产品）上，每个AI Core内至多有一个AIV。各模式的同步范围如下：

- **跨AI Core的全核同步**：使用模式0同步所有AIC或所有AIV。
- **单个AI Core内的AIV同步**：模式1中的“所有AIV”仅指本AI Core内的一个AIV，不涉及其他AI Core。模式1的`arrive`接口等待指定流水的前序指令完成后发送通知，`wait`接口阻塞指定流水的后续指令，两个接口的`pipe`参数可以分别配置。
- **单个AI Core内的AIC与AIV同步**：模式2和模式4均可用于AIC与单个AIV之间的同步，模式2的行为与模式4一致。推荐使用模式4，模式4支持更完整的流水类型（包含`PIPE_S`），发送方和等待方均需显式指定相同的`sync_id`。

模式0支持`__mix__(0, 1)`、`__mix__(1, 0)`和`__mix__(1, 1)`核函数，模式1、模式2和模式4使用`__mix__(1, 1)`核函数。模式0、模式1、模式2和模式4下，等待接口阻塞`pipe`参数指定的流水。模式4的具体使用方法参见[9201架构：单个AI Core中AIC与单个AIV同步（模式4）](#single_ai_core_aic_single_aiv_sync_960)。

**图** 9201架构同步控制模式示意图<a id="sync_control_mode_diagram_960"></a>

![](../../../../figures/9201_sync_control_mode_diagram.png "9201架构同步控制模式示意图")
<!-- end id3 -->

<!-- npu="950,A3,910b" id4 -->
模式0、模式1和模式2在NPU架构版本2201和3510上均支持。以下各节的同步流程对上述架构均适用，架构差异仅体现在`wait`接口传入的`pipe`参数是否生效以及阻塞的流水范围上，具体以各节的说明为准。

下述同步特性均以如下场景配置为例：核函数（Kernel）使用`__mix__(1, 2)`修饰，即每个AI Core包含1个AIC和2个AIV，并设置逻辑核数`numBlocks=2`，即共启动2个AI Core，因此存在2个AIC和4个AIV。为便于描述，将2个AIC分别编号为AIC0、AIC1；AI Core0中的2个AIV分别编号为AIV0-0、AIV0-1，AI Core1中的2个AIV分别编号为AIV1-0、AIV1-1。**各核中与`flag_id`或`sync_id`对应的计数器初始值均为0。**
<!-- end id4 -->

<!-- npu="950" id6 -->

> [!NOTE]说明
> 以下针对模式0的描述，仅针对[NPU架构版本3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)有效。调用相关接口时必须显式传入`pipe`参数，`arrive`和`wait`接口传入的`pipe`参数均生效，`wait`接口会阻塞由`pipe`参数指定的流水的后续指令。

## 多AI Core中AIC或者AIV全核同步（模式0）<a id="multi_ai_core_aic_aiv_full_sync"></a>

多AI Core中AIC或者AIV全核同步需要配套使用模式0的[asc_sync_inter_arrive](asc_sync_inter_arrive.md)和[asc_sync_inter_wait](asc_sync_inter_wait.md)接口。该场景可细分为两类：

- 2个AI Core中的2个AIC进行全核同步。

    当2个AIC都执行完`asc_sync_inter_arrive`时，每个AIC对应`flag_id`的计数器增加1。若AIC该`flag_id`的计数器为非0，被`asc_sync_inter_wait`所阻塞的指定流水中的指令才会执行下去，该`flag_id`的计数器减去1。

    对于每个AIC，`asc_sync_inter_arrive`和`asc_sync_inter_wait`都必须配对使用。

- 2个AI Core中的4个AIV进行全核同步。

    当4个AIV都执行完`asc_sync_inter_arrive`时，每个AIV核对应`flag_id`的计数器增加1。若AIV该`flag_id`的计数器为非0，被`asc_sync_inter_wait`所阻塞的指定流水中的指令才会执行下去，该`flag_id`的计数器减去1。

    对于每个AIV，`asc_sync_inter_arrive`和`asc_sync_inter_wait`都必须配对使用。

以图2为例，演示2个AI Core中的2个AIC（AIC0、AIC1）进行全核同步，代码片段如下：

```cpp
// 进行核间同步时，即使只有AIC参与同步也不能用__cube__修饰核函数（Kernel），具体原因请参考asc_sync_inter_arrive的约束说明。
if ASC_IS_AIC {
    // 每个核都应该有类似如下的成对调用asc_sync_inter_arrive和asc_sync_inter_wait。
    // 两个接口的flag_id必须一致；两个接口都必须显式传入pipe，asc_sync_inter_wait会阻塞pipe参数指定的流水。
    asc_sync_inter_arrive(PIPE_M, 0); // 待前置PIPE_M流水任务完成后，通知调度模块。
    // 直到所有AIC都完成前置PIPE_M流水，调度模块更新flag_id=0的计数器后，解除PIPE_FIX流水后续指令的阻塞。
    asc_sync_inter_wait(PIPE_FIX, 0);
}
```

AIC0中在执行`asc_sync_inter_wait`后，此时AIC0 `flag_id=0`的计数器为0，后续PIPE_FIX流水中的指令被阻塞，需要等到2个AIC核均执行完`asc_sync_inter_arrive`。

AIC1的`asc_sync_inter_arrive`执行完后，此时调度模块感知到2个AIC均已执行完`asc_sync_inter_arrive`，因此所有AIC各自的`flag_id=0`的计数器值增加为1。AIC0和AIC1检测到各自对应的`flag_id=0`的计数器变为1，都解除PIPE_FIX流水后续指令的阻塞，继续执行后续指令，并且将计数器值减去1。

**图2**  模式0：多AI Core中AIC全核同步<a id="multi_ai_core_aic_full_sync"></a>    
![](../../../../figures/inter_core_aic_all_sync_c_api.png "多AI Core中AIC全核同步")
<!-- end id6 -->

<!-- npu="A3,910b" id7 -->

> [!NOTE]说明
> 以下针对模式1的描述，仅针对[NPU架构版本2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)有效。调用相关接口时必须显式传入`pipe`参数。其中，`arrive`接口传入的`pipe`参数生效，`wait`接口传入的`pipe`参数不生效，`wait`接口会阻塞全部流水的后续指令。

## 单个AI Core中AIV全核同步（模式1）<a id="single_ai_core_aiv_full_sync"></a>

该场景需要配套使用模式1的[asc_sync_subblock_arrive](asc_sync_subblock_arrive.md)和[asc_sync_subblock_wait](asc_sync_subblock_wait.md)接口。

1个AI Core中的2个AIV进行全核同步。当2个AIV全部都执行完`asc_sync_subblock_arrive`时，每个AIV对应`flag_id`的计数器增加1。若AIV该`flag_id`的计数器为非0，被`asc_sync_subblock_wait`所阻塞的所有流水中的指令才会执行下去，该`flag_id`的计数器减去1。对于每个AIV，`asc_sync_subblock_arrive`和`asc_sync_subblock_wait`都必须配对使用。

> [!CAUTION]注意
> 该模式中，不同AI Core的AIV核之间不会互相影响同步。

以图3为例，演示第0个AI Core中的2个AIV（AIV0-0、AIV0-1）进行全核同步，代码片段如下：

```cpp
// 进行核间同步时，即使只有AIV参与同步也不能用__vector__修饰核函数（Kernel），具体原因请参考asc_sync_subblock_arrive的约束说明。
if ASC_IS_AIV {
    if (block_idx == 0) {
        // 参与同步的2个AIV属于第0个AI Core。
        // 每个AIV都应该有类似如下的成对调用asc_sync_subblock_arrive和asc_sync_subblock_wait。
        // 两个接口的flag_id必须一致；两个接口都必须显式传入pipe，asc_sync_subblock_wait的pipe参数在2201架构下不生效。
        asc_sync_subblock_arrive(PIPE_MTE3, 0);  // 待前置PIPE_MTE3流水任务完成后，通知调度模块。
        asc_sync_subblock_wait(PIPE_MTE2, 0);    // 直到该AI Core中的所有AIV都完成前置PIPE_MTE3流水，调度模块更新flag_id=0的计数器后，解除所有流水后续指令的阻塞。
    }
}
```

AIV0-0中在执行`asc_sync_subblock_wait`后，此时AIV0-0 `flag_id=0`的计数器为0，后续所有流水中的指令全部被阻塞，需要等到2个AIV均执行完`asc_sync_subblock_arrive`。

AIV0-1的`asc_sync_subblock_arrive`执行完后，此时调度模块感知到2个AIV均已执行完`asc_sync_subblock_arrive`，因此将AIV0-0和AIV0-1各自的`flag_id=0`的计数器值增加为1。AIV0-0和AIV0-1检测到各自对应的`flag_id=0`的计数器变为1，都解除所有流水后续指令的阻塞，继续执行后续指令，并且将计数器值减去1。

**图3**  模式1：单个AI Core中AIV全核同步<a id="single_ai_core_aiv_full_sync_diagram"></a>    
![](../../../../figures/single_core_aiv_all_sync_c_api.png "单AI Core中AIV全核同步")
<!-- end id7 -->

<!-- npu="950" id8 -->

> [!NOTE]说明
> 以下针对模式2的描述，仅针对[NPU架构版本3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)有效。调用相关接口时必须显式传入`pipe`参数，`arrive`和`wait`接口传入的`pipe`参数均生效，`wait`接口会阻塞由`pipe`参数指定的流水的后续指令。

## 单个AI Core中AIC与AIV全核同步（模式2）<a id="single_ai_core_aic_aiv_full_sync"></a>

单个AI Core中AIC与AIV全核同步需要配套使用模式2的[asc_sync_block_arrive](asc_sync_block_arrive.md)和[asc_sync_block_wait](asc_sync_block_wait.md)接口。该场景可细分为两类：

- 1个AI Core中的AIC执行`asc_sync_block_arrive`，对应的2个AIV都执行`asc_sync_block_wait`。

    当AIC执行完`asc_sync_block_arrive`时，2个AIV对应`flag_id`的计数器增加1。若AIV该`flag_id`的计数器为非0，则解除AIV由`pipe`参数指定的流水后续指令的阻塞，`asc_sync_block_wait`后的指令继续发射，该`flag_id`的计数器减去1。

    总计AIC 1次调用`asc_sync_block_arrive`，对应2个AIV各1次`asc_sync_block_wait`才算配对使用。

- 1个AI Core中的2个AIV都执行`asc_sync_block_arrive`，对应的AIC执行`asc_sync_block_wait`。

    当2个AIV全都执行完`asc_sync_block_arrive`时，AIC对应`flag_id`的计数器增加1。若AIC该`flag_id`的计数器为非0，则解除AIC由`pipe`参数指定的流水后续指令的阻塞，`asc_sync_block_wait`后的指令继续发射，该`flag_id`的计数器减去1。

    总计2个AIV各1次`asc_sync_block_arrive`，对应AIC 1次调用`asc_sync_block_wait`才算配对使用。

以图4为例，演示第0个AI Core中AIC0与AIV0-0、AIV0-1进行同步（AIV发起`asc_sync_block_arrive`），代码片段如下：

```cpp
// AIC和AIV均参与核间同步，需分别使用对应宏包裹代码段，具体原因请参考asc_sync_block_arrive的约束说明。
if ASC_IS_AIV {
    if (block_idx == 0) {
        // 参与同步的AIV属于第0个AI Core。
        // 每个AIV都应该有类似如下的asc_sync_block_arrive调用，且flag_id必须一致。
        asc_sync_block_arrive(PIPE_MTE3, 0); // 待前置PIPE_MTE3流水任务完成后，通知调度模块。必须由所有AIV执行。
    }
}
if ASC_IS_AIC {
    if (block_idx == 0) {
        // 参与同步的AIC属于第0个AI Core。
        // asc_sync_block_wait必须显式传入pipe，并阻塞pipe参数指定的流水。
        // 直到该AI Core中的所有AIV都完成前置PIPE_MTE3流水，调度模块更新flag_id=0的计数器后，AIC解除PIPE_MTE2流水后续指令的阻塞。
        asc_sync_block_wait(PIPE_MTE2, 0);
    }
}
```

AIC0中在执行`asc_sync_block_wait`后，此时AIC0 `flag_id=0`的计数器为0，后续PIPE_MTE2流水中的指令被阻塞，需要等到2个AIV均执行完`asc_sync_block_arrive`。

当AIV0-1的`asc_sync_block_arrive`在Vector指令1执行完后，前置PIPE\_V的指令全部完成，`asc_sync_block_arrive`执行完成，但是此时AIV0-0未执行`asc_sync_block_arrive`。因此AIC0 `flag_id=0`的计数器还是为0，AIC的PIPE_MTE2流水中的指令依然被阻塞。

当AIV0-0的Vector指令1、2全部执行完毕后，前置PIPE\_V的指令全部完成，`asc_sync_block_arrive`生效。此时调度模块感知到2个AIV均已执行完`asc_sync_block_arrive`，因此将AIC0 `flag_id=0`的计数器值增加为1。AIC0检测到对应的`flag_id=0`的计数器变为1，则AIC0核解除PIPE_MTE2流水后续指令的阻塞，继续执行后续Matrix指令2，并且将计数器值减去1。

**图4**  模式2：单个AI Core中AIC与AIV全核同步（AIV进行asc_sync_block_arrive）<a id="single_ai_core_aic_aiv_full_sync_diagram"></a>    
![](../../../../figures/single_core_aic_aiv_sync_aiv_setflag_c_api.png "单AI Core中AIC与AIV全核同步（AIV进行asc_sync_block_arrive）")
<!-- end id8 -->

<!-- npu="950" id9 -->
> [!NOTE]说明
> 以下针对模式4的描述，仅针对[NPU架构版本3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)有效。调用相关接口时必须显式传入`pipe`参数，`arrive`和`wait`接口传入的`pipe`参数均生效，`wait`接口会阻塞由`pipe`参数指定的流水的后续指令。

## 3510架构：单个AI Core中AIC与单个AIV同步（模式4）<a id="single_ai_core_aic_single_aiv_sync"></a>

单个AI Core中AIC与单个AIV同步需要配套使用模式4的[asc_sync_intra_arrive](asc_sync_intra_arrive.md)和[asc_sync_intra_wait](asc_sync_intra_wait.md)接口。该场景可细分为两类：

- 1个AI Core中的AIC执行`asc_sync_intra_arrive`，对应的AIV执行`asc_sync_intra_wait`。

    当AIC执行完`asc_sync_intra_arrive`时，AIV对应`sync_id`的计数器增加1。若AIV该`sync_id`的计数器为非0，则解除AIV由`pipe`参数指定的流水的阻塞，`asc_sync_intra_wait`后的指令继续发射，该`sync_id`的计数器减去1。

    总计AIC 1次调用`asc_sync_intra_arrive`，单个AIV完成一次`asc_sync_intra_wait`才算配对使用。

- 1个AI Core中的1个AIV执行`asc_sync_intra_arrive`，对应的AIC执行`asc_sync_intra_wait`。

    当AIV执行完`asc_sync_intra_arrive`时，AIC对应`sync_id`的计数器增加1。若AIC该`sync_id`的计数器为非0，则解除AIC由`pipe`参数指定的流水的阻塞，`asc_sync_intra_wait`后的指令继续发射，该`sync_id`的计数器减去1。

    总计单个AIV 1次`asc_sync_intra_arrive`，对应AIC 1次调用`asc_sync_intra_wait`才算配对使用。

以图5为例，演示第0个AI Core中AIV0-1与AIC0进行同步（AIV0-1发起`asc_sync_intra_arrive`），代码片段如下：

```cpp
// AIC和AIV均参与核间同步，需分别使用对应宏包裹代码段，具体原因请参考asc_sync_intra_arrive的约束说明。
if ASC_IS_AIV {
    if ((block_idx == 0) && (asc_get_sub_block_id() == 1)) {
        // AIV0-1上的sync_id 0~15对应AIC0上的sync_id 16~31。
        asc_sync_intra_arrive(PIPE_MTE3, 0); // 待AIV0-1上前置PIPE_MTE3流水任务完成后，通知调度模块。
    }
}
if ASC_IS_AIC {
    if (block_idx == 0) {
        // asc_sync_intra_wait的pipe参数生效，此处阻塞PIPE_FIX流水。
        // 直到该AI Core中的AIV0-1完成前置PIPE_MTE3流水，调度模块更新sync_id=16的计数器后，AIC0解除阻塞。
        asc_sync_intra_wait(PIPE_FIX, 16);
    }
}
```

AIC0中在执行`asc_sync_intra_wait`后，此时AIC0 `sync_id=16`的计数器为0，后续由`pipe`参数指定的流水（此处为PIPE_FIX）的指令全部被阻塞，需要等到1个AIV执行完`asc_sync_intra_arrive`。

- AIV0-0不需要执行`asc_sync_intra_arrive`，也不需要参与同步。
- AIV0-1的PIPE_MTE3指令全部执行完毕后，`asc_sync_intra_arrive`生效。此时调度模块感知1个AIV已执行完`asc_sync_intra_arrive`，因此将AIC0 `sync_id=16`的计数器值增加为1。AIC0检测到对应的`sync_id=16`的计数器变为1，则AIC0核解除由`pipe`参数指定的流水后续指令的阻塞，继续执行后续PIPE_FIX的指令，并且将计数器值减去1。

**图5**  模式4：单个AI Core中AIC与单个AIV同步（AIV进行asc_sync_intra_arrive）<a id="single_ai_core_aic_single_aiv_sync_diagram"></a>    
![](../../../../figures/single_ai_core_aic_single_aiv_sync_c_api.png "单AI Core中AIC与单个AIV同步（AIV进行asc_sync_intra_arrive）")
<!-- end id9 -->

<!-- npu="960" id10 -->

> [!NOTE]说明
> 以下针对模式4的描述，仅针对[NPU架构版本9201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md)有效。调用相关接口时必须显式传入`pipe`参数，`arrive`和`wait`接口传入的`pipe`参数均生效，`wait`接口会阻塞由`pipe`参数指定的流水的后续指令。

## 9201架构：单个AI Core中AIC与单个AIV同步（模式4）<a id="single_ai_core_aic_single_aiv_sync_960"></a>

在9201架构上，模式4用于`__mix__(1, 1)`核函数。同一个AI Core内的AIC与AIV使用相同的`sync_id`（0~15），无需进行跨核偏移。每次同步由发送方调用一次[asc_sync_intra_arrive](asc_sync_intra_arrive.md)，接收方调用一次[asc_sync_intra_wait](asc_sync_intra_wait.md)，两端使用相同的`sync_id`。

- **AIC发送，AIV等待**：AIC执行`asc_sync_intra_arrive`后，AIV对应`sync_id`的计数器加1。
- **AIV发送，AIC等待**：AIV执行`asc_sync_intra_arrive`后，AIC对应`sync_id`的计数器加1。

接收方执行`asc_sync_intra_wait`时，若对应计数器为0，则阻塞`pipe`指定流水的后续指令，直到计数器非0。等待条件满足后，计数器减1，该流水继续执行。

以下代码以AIV发送、AIC等待为例，在每个AI Core内独立完成一次同步，不同AI Core之间互不等待。

```c
if ASC_IS_AIV {
    // AIV的前置PIPE_MTE3任务完成后，向本AI Core内的AIC发送信号。
    asc_sync_intra_arrive(PIPE_MTE3, 0);
}
if ASC_IS_AIC {
    // AIC使用相同的sync_id等待信号，仅阻塞PIPE_FIX的后续指令。
    asc_sync_intra_wait(PIPE_FIX, 0);
}
```

AIC先执行`asc_sync_intra_wait`时，`sync_id=0`的计数器值为0，`PIPE_FIX`的后续指令被阻塞。AIV的前置`PIPE_MTE3`任务完成后，`asc_sync_intra_arrive`生效，调度模块将AIC对应的计数器值从0增加到1。AIC解除`PIPE_FIX`的阻塞，计数器值减回0。

**图** 9201架构模式4：单个AI Core中AIV向AIC发送同步信号<a id="single_ai_core_aic_single_aiv_sync_diagram_960"></a>

![](../../../../figures/9201_single_ai_core_aic_single_aiv_sync.png "9201架构模式4下AIV与AIC使用相同的sync_id同步")
<!-- end id10 -->
