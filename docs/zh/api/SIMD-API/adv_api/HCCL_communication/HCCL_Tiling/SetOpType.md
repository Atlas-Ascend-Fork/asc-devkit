---
type: API
title: SetOpType
description: uint32_t SetOpType(uint32_t opType)
tags:
- task.lookup
- topic.implementation.api_layer.high_level_api
- topic.data_movement.communication.collective_communication
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/adv_api/HCCL_communication/HCCL_Tiling/SetOpType.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-04T01:25:11Z'
platforms: []
source_headers:
- include/adv_api/hccl/hccl_tiling.h
---

# SetOpType

## 功能说明

设置通信任务类型。

## 函数原型

```cpp
uint32_t SetOpType(uint32_t opType)
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| opType | 输入 | 表示通信任务类型。uint32_t类型。HCCL API提供[HcclCMDType](HCCL_Tiling_constructor.md#table2469980529)枚举定义作为该参数的取值。<!-- npu="960" id5 --><br><br>针对Ascend 960DT系列产品，当前支持的通信任务类型为HCCL_CMD_ALLREDUCE、HCCL_CMD_ALLGATHER、HCCL_CMD_REDUCE_SCATTER、HCCL_CMD_ALLTOALL、HCCL_CMD_ALLTOALLV。<!-- end id5 --><!-- npu="950" id1 --><br><br>针对Ascend 950PR&950DT系列产品，当前支持的通信任务类型为HCCL_CMD_ALLREDUCE、HCCL_CMD_ALLGATHER、HCCL_CMD_REDUCE_SCATTER、HCCL_CMD_ALLTOALL、HCCL_CMD_ALLTOALLV、HCCL_CMD_HALF_ALLTOALLV。<!-- end id1 --><!-- npu="A3" id2 --><br><br>针对Atlas A3系列产品，当前支持的通信任务类型为HCCL_CMD_ALLREDUCE、HCCL_CMD_ALLGATHER、HCCL_CMD_REDUCE_SCATTER、HCCL_CMD_ALLTOALL、HCCL_CMD_ALLTOALLV、HCCL_CMD_BATCH_WRITE。<!-- end id2 --><!-- npu="910b" id3 --><br><br>针对Atlas A2系列产品，当前支持的通信任务类型为HCCL_CMD_ALLREDUCE、HCCL_CMD_ALLGATHER、HCCL_CMD_REDUCE_SCATTER、HCCL_CMD_ALLTOALL、HCCL_CMD_BATCH_WRITE。<!-- end id3 --> |

## 返回值说明

- 0表示设置成功。
- 非0表示设置失败。

## 约束说明

无

## 调用示例

```cpp
const char* groupName = "testGroup";
uint32_t opType = HCCL_CMD_REDUCE_SCATTER;
std::string algConfig = "ReduceScatter=level0:doublering";
AscendC::Mc2CcTilingConfig mc2CcTilingConfig(groupName, opType, algConfig, HCCL_REDUCE_RESERVED);
mc2CcTilingConfig.SetReduceType(HCCL_REDUCE_SUM);
mc2CcTilingConfig.GetTiling(tiling->mc2InitTiling);
mc2CcTilingConfig.GetTiling(tiling->reduceScatterTiling);

algConfig = "AllGather=level0:doublering";
mc2CcTilingConfig.SetGroupName(groupName);
mc2CcTilingConfig.SetOpType(HCCL_CMD_ALLGATHER); // 设置通信任务类型
mc2CcTilingConfig.SetAlgConfig(algConfig);
mc2CcTilingConfig.SetSkipLocalRankCopy(0);
mc2CcTilingConfig.SetSkipBufferWindowCopy(1);
mc2CcTilingConfig.GetTiling(tiling->allGatherTiling);
```

<!-- npu="950,960" id4 -->
针对以下产品，支持配置通信算法（语法与各通信任务可用取值见[SetAlgConfig](SetAlgConfig.md)），配置方式如下：

<!-- npu="960" id6 -->
Ascend 960DT系列产品
<!-- end id6 -->

<!-- npu="950" id8 -->
Ascend 950PR&950DT系列产品
<!-- end id8 -->

```cpp
const char* groupName = "testGroup";
uint32_t opType = HCCL_CMD_ALLGATHER;
std::string algConfig = "parallel[mesh, nhr]"; // 通信算法可在构造时传入
AscendC::Mc2CcTilingConfig mc2CcTilingConfig(groupName, opType, algConfig);
mc2CcTilingConfig.GetTiling(tiling->mc2InitTiling);
mc2CcTilingConfig.GetTiling(tiling->allGatherTiling);

// 也可通过SetOpType与SetAlgConfig接口切换通信任务并设置通信算法
mc2CcTilingConfig.SetOpType(HCCL_CMD_ALLREDUCE); // 设置通信任务类型
mc2CcTilingConfig.SetAlgConfig("sole[mesh.two_shot]");
mc2CcTilingConfig.GetTiling(tiling->allReduceTiling);
```
<!-- end id4 -->
