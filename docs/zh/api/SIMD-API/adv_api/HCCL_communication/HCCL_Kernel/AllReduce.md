---
type: API
title: AllReduce
description: 集合通信算子AllReduce的任务下发接口，返回该任务的标识handleId给用户。AllReduce功能为：将通信域内所有节点的同名张量进行reduce操作后，再把结果发送到所有节点的输出buffer。
  !
tags:
- task.lookup
- topic.implementation.api_layer.high_level_api
- topic.data_movement.communication.collective_communication
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/adv_api/HCCL_communication/HCCL_Kernel/AllReduce.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
- a2
- a3
source_headers:
- include/adv_api/hccl/hccl.h
---

# AllReduce

## 产品支持情况

<!-- npu="960" id16 -->
- Ascend 960DT系列产品：支持
<!-- end id16 -->
<!-- npu="950" id1 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3系列产品：支持
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2系列产品：支持
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas推理系列产品AI Core：不支持
- Atlas推理系列产品Vector Core：不支持
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas训练系列产品：不支持
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/HCCL_communication/HCCL_Kernel/AllReduce_res.md#id1 -->

## 功能说明

集合通信算子AllReduce的任务下发接口，返回该任务的标识handleId给用户。AllReduce功能为：将通信域内所有节点的同名张量进行reduce操作后，再把结果发送到所有节点的输出buffer。

![](../../../../figures/allreduce.png)

## 函数原型

```cpp
template <bool commit = false>
__aicore__ inline HcclHandle AllReduce(GM_ADDR sendBuf, GM_ADDR recvBuf, uint64_t count, HcclDataType dataType, HcclReduceOp op, uint8_t repeat = 1)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| commit | 输入 | bool类型。参数取值如下：<br>true：在调用Prepare接口时，Commit同步通知服务端可以执行该通信任务。<br>false：在调用Prepare接口时，不通知服务端执行该通信任务。 |

**表2**  接口参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| sendBuf | 输入 | 源数据buffer地址。 |
| recvBuf | 输出 | 目的数据buffer地址，集合通信结果输出到此buffer中。 |
| count | 输入 | 参与AllReduce操作的数据个数，比如只有一个int32数据参与，则count=1。 |
| dataType | 输入 | AllReduce操作的数据类型。不同产品和通信服务端支持的数据类型请参见[数据类型](#数据类型)。HcclDataType数据类型的介绍请参考[表1](HCCL_usage.md#table116710585514)。 |
| op | 输入 | Reduce的操作类型。支持的操作类型及约束请参见[op说明](#op说明)。HcclReduceOp数据类型的介绍请参考[表2](HCCL_usage.md#table2469980529)。 |
| repeat | 输入 | 一次下发的AllReduce通信任务个数。repeat取值≥1，默认值为1。当repeat>1时，每个AllReduce任务的sendBuf和recvBuf地址由服务端自动算出，计算公式如下：<br><br>sendBuf[i] = sendBuf + count\* sizeof(datatype) \* i, i∈[0, repeat)<br><br>recvBuf[i] = recvBuf + count\* sizeof(datatype) \* i, i∈[0, repeat)<br><br>注意：当设置repeat>1时，须与count参数配合使用，规划通信数据地址。 |

### 数据类型

不同产品和通信服务端支持的数据类型如下。

<!-- npu="950,960" id20 -->
- 对于以下产品，不同通信服务端支持的数据类型如下：

  <!-- npu="960" id17 -->
  Ascend 960DT系列产品
  <!-- end id17 -->

  <!-- npu="950" id10 -->
  Ascend 950PR&950DT系列产品
  <!-- end id10 -->

  - 通信服务端为AI CPU时，支持int8_t、int16_t、half、bfloat16_t、int32_t、float、int64_t、uint64_t、double。
  - 通信服务端为CCU时，支持int16_t、half、bfloat16_t、int32_t、float；int8_t的使用须满足[op说明](#op说明)中的操作类型和算法约束。
<!-- end id20 -->

<!-- npu="A3" id11 -->
- 对于Atlas A3系列产品，支持int8_t、int16_t、half、bfloat16_t、int32_t、float、int64_t。
<!-- end id11 -->

<!-- npu="910b" id12 -->
- 对于Atlas A2系列产品，支持int8_t、int16_t、half、bfloat16_t、int32_t、float、int64_t。
<!-- end id12 -->

### op说明

<!-- npu="950,960" id21 -->
- 对于以下产品，不同通信服务端支持的操作类型如下：

  <!-- npu="960" id18 -->
  Ascend 960DT系列产品
  <!-- end id18 -->

  <!-- npu="950" id13 -->
  Ascend 950PR&950DT系列产品
  <!-- end id13 -->

  - AI CPU服务端：支持sum、prod、max、min操作，其中prod操作不支持int16_t、bfloat16_t数据类型。
  - CCU服务端：仅支持sum、max、min操作。其中int8_t仅适用于max、min操作，是否支持取决于所选通信算法，可通过[asccomm_api_bench](https://gitcode.com/cann/asc-comm/tree/master/tools/asccomm_api_bench)工具查询当前环境支持的算法，具体用法请参见[使用说明](https://gitcode.com/cann/asc-comm/blob/master/tools/asccomm_api_bench/docs/zh/usage.md)。
<!-- end id21 -->

<!-- npu="A3" id14 -->
- 对于Atlas A3系列产品，通信服务端为AI CPU，支持sum、prod、max、min操作，其中prod操作不支持int16_t、bfloat16_t数据类型。
<!-- end id14 -->

<!-- npu="910b" id15 -->
- 对于Atlas A2系列产品，通信服务端为AI CPU，支持sum、prod、max、min操作，其中prod操作不支持int16_t、bfloat16_t数据类型。
<!-- end id15 -->

**图1**  AllReduce三轮切分通信示例

![AllReduce三轮切分通信示例](../../../../figures/allreduce_3split_example.png)

## 返回值说明

返回该任务的标识handleId，handleId大于等于0。调用失败时，返回 -1。

## 约束说明

- 调用本接口前确保已调用过[InitV2](InitV2.md)和[SetCcTilingV2](SetCcTilingV2.md)接口。
- 同一通信域内，参与同一轮AllReduce的所有rank须使用相同的count、dataType和op。
- 若HCCL对象的[config模板参数](HCCL_template_params.md#hccl-template-params)未指定下发通信任务的核，该接口只能在AIC核或者AIV核两者之一上调用。若HCCL对象的[config模板参数](HCCL_template_params.md#hccl-template-params)中指定了下发通信任务的核，则该接口可以在AIC核和AIV核上同时调用，接口内部会根据指定的核的类型，只在AIC核、AIV核二者之一下发该通信任务。
<!-- npu="910b" id7 -->
- 对于Atlas A2系列产品，一个通信域内，所有Prepare接口的总调用次数不能超过63。
<!-- end id7 -->
<!-- npu="A3" id8 -->
- 对于Atlas A3系列产品，一个通信域内，所有Prepare接口和InterHcclGroupSync接口的总调用次数不能超过63。
<!-- end id8 -->
<!-- npu="950,960" id22 -->
- 对于以下产品，须满足以下约束：

  <!-- npu="960" id19 -->
  Ascend 960DT系列产品
  <!-- end id19 -->

  <!-- npu="950" id9 -->
  Ascend 950PR&950DT系列产品
  <!-- end id9 -->

  - 一个通信域内，所有Prepare接口的总调用次数不能超过63。
  - 通信服务端为CCU时，通信规模和组网拓扑须满足所选通信算法及通信资源的要求，算法配置请参见[SetAlgConfig](../HCCL_Tiling/SetAlgConfig.md)。每个rank单轮参与AllReduce的数据量不得超过256MiB（268435456字节）。
<!-- end id22 -->

## 调用示例

- 非多轮切分场景

    如下图所示，4张卡上均有count=300个float16数据，每张卡从xGM内存中获取到本卡数据，各卡的数据进行reduce sum计算后，将结果输出到各卡的yGM。

    **图2**  非多轮切分场景下4卡AllReduce通信

    ![](../../../../figures/250902140829537_gai.png)

    ```cpp
    extern "C" __global__ __aicore__ void all_reduce_custom(GM_ADDR xGM, GM_ADDR yGM, GM_ADDR workspaceGM, GM_ADDR tilingGM)
    {
        auto sendBuf = xGM;       // xGM为AllReduce的输入GM地址
        auto recvBuf = yGM;       // yGM为AllReduce的输出GM地址
        uint64_t sendCount = 300; // 每张卡上均有300个float16的数据
        HcclReduceOp reduceOp = HcclReduceOp::HCCL_REDUCE_SUM;
        REGISTER_TILING_DEFAULT(AllReduceCustomTilingData); // AllReduceCustomTilingData为对应算子头文件定义的结构体
        GET_TILING_DATA_WITH_STRUCT(AllReduceCustomTilingData, tilingData, tilingGM);

        Hccl hccl;
        GM_ADDR contextGM = AscendC::GetHcclContext<0>(); // AscendC自定义算子核函数（Kernel）中，通过此方式获取HCCL context

        if (AscendC::g_coreType == AIV) { // 指定AIV核通信
            hccl.InitV2(contextGM, &tilingData);
            auto ret = hccl.SetCcTilingV2(offsetof(AllReduceCustomTilingData, mc2CcTiling));
            if (ret) {
                return;
            }
            HcclHandle handleId1 =
                hccl.AllReduce<true>(sendBuf, recvBuf, sendCount, HcclDataType::HCCL_DATA_TYPE_FP16, reduceOp);
            hccl.Wait(handleId1);
            AscendC::SyncAll<true>(); // 全AIV核同步，防止0核执行过快，提前调用hccl.Finalize()接口，导致其他核Wait卡死
            hccl.Finalize();
        }
    }
    ```

- 多轮切分场景

    开启多轮切分，等效处理上述非多轮切分示例的通信。如下图所示，每张卡的300个float16数据，被切分为2个首块数据，1个尾块数据。每个首块的数据量tileLen为128个float16数据，尾块的数据量tailLen为44个float16数据。在算子内部实现时，需要对切分后的数据分3轮进行AllReduce通信任务，将等效上述非多轮切分的通信结果。

    **图3**  各卡数据切分示意图  
    ![各卡数据切分示意图](../../../../figures/per_rank_data_split.png)

    具体实现为，第1轮通信，每个rank上0-0\\1-0\\2-0\\3-0数据块进行AllReduce处理。第2轮通信，每个rank上0-1\\1-1\\2-1\\3-1数据块进行AllReduce处理。第3轮通信，每个rank上0-2\\1-2\\2-2\\3-2数据块进行AllReduce处理，图示及代码示例如下。

    **图4**  4卡AllReduce示意图  
    ![4卡AllReduce示意图](../../../../figures/allreduce_4rank_diagram.png)

    ```cpp
    extern "C" __global__ __aicore__ void all_reduce_custom(GM_ADDR xGM, GM_ADDR yGM, GM_ADDR workspaceGM, GM_ADDR tilingGM)
    {
        constexpr uint32_t tileNum = 2U;   // 首块数量
        constexpr uint64_t tileLen = 128U; // 首块数据个数
        constexpr uint32_t tailNum = 1U;   // 尾块数量
        constexpr uint64_t tailLen = 44U;  // 尾块数据个数
        auto sendBuf = xGM;                // xGM为AllReduce的输入GM地址
        auto recvBuf = yGM;                // yGM为AllReduce的输出GM地址
        HcclReduceOp reduceOp = HcclReduceOp::HCCL_REDUCE_SUM;
        REGISTER_TILING_DEFAULT(AllReduceCustomTilingData); // AllReduceCustomTilingData为对应算子头文件定义的结构体
        GET_TILING_DATA_WITH_STRUCT(AllReduceCustomTilingData, tilingData, tilingGM);

        Hccl hccl;
        GM_ADDR contextGM = AscendC::GetHcclContext<0>(); // AscendC自定义算子核函数（Kernel）中，通过此方式获取HCCL context
        if (AscendC::g_coreType == AIV) {                 // 指定AIV核通信
            hccl.InitV2(contextGM, &tilingData);
            auto ret = hccl.SetCcTilingV2(offsetof(AllReduceCustomTilingData, mc2CcTiling));
            if (ret != HCCL_SUCCESS) {
                return;
            }
            // 2个首块处理
            constexpr uint32_t tileRepeat = tileNum;
            // 除了sendBuf和recvBuf入参不同，对2个首块处理的其余参数相同。故使用repeat=2，第2个首块AllReduce任务的sendBuf、recvBuf将由API内部自行更新
            HcclHandle handleId1 =
                hccl.AllReduce<true>(sendBuf, recvBuf, tileLen, HcclDataType::HCCL_DATA_TYPE_FP16, reduceOp, tileRepeat);
            // 1个尾块处理
            constexpr uint32_t kSizeOfFloat16 = 2U;
            sendBuf += tileLen * tileNum * kSizeOfFloat16;
            recvBuf += tileLen * tileNum * kSizeOfFloat16;
            constexpr uint32_t tailRepeat = tailNum;
            HcclHandle handleId2 =
                hccl.AllReduce<true>(sendBuf, recvBuf, tailLen, HcclDataType::HCCL_DATA_TYPE_FP16, reduceOp, tailRepeat);

            for (uint8_t i = 0; i < tileRepeat; i++) {
                hccl.Wait(handleId1);
            }
            hccl.Wait(handleId2);
            AscendC::SyncAll<true>(); // 全AIV核同步，防止0核执行过快，提前调用hccl.Finalize()接口，导致其他核Wait卡死
            hccl.Finalize();
        }
    }
    ```
