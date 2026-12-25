---
type: API
title: SetSkipLocalRankCopy
description: 设置本卡的通信算法的计算结果是否输出到目的数据buffer地址。
tags:
- task.lookup
- topic.implementation.api_layer.high_level_api
- topic.data_movement.communication.collective_communication
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/adv_api/HCCL_communication/HCCL_Tiling/SetSkipLocalRankCopy.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-04T01:25:11Z'
platforms: []
source_headers:
- include/adv_api/hccl/hccl_tiling.h
---

# SetSkipLocalRankCopy

## 功能说明

设置本卡的通信算法的计算结果是否输出到目的数据buffer地址。

## 函数原型

```cpp
uint32_t SetSkipLocalRankCopy(uint8_t skipLocalRankCopy)
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| skipLocalRankCopy | 输入 | 本卡的通信算法的计算结果是否输出到recvBuf（目的数据buffer地址）。<!-- npu="910b" id1 --><br><br>针对Atlas A2系列产品，仅AllGather算法与AlltoAll算法支持配置该参数。uint8_t类型，参数取值如下：<br>0：输出本卡通信算法的计算结果（未调用本接口时的默认行为）。<br>1：不输出本卡通信算法的计算结果。在无需输出通信结果时，配置参数值为1，此时不会拷贝本卡的通信结果数据，可提升算子性能。例如，在8卡场景下，本卡只取其他卡的部分数据，这时可配置该参数为1。<!-- end id1 --><!-- npu="A3" id2 --><br><br>针对Atlas A3系列产品，该参数为预留字段，配置后不生效。<!-- end id2 --> |

## 返回值说明

- 0表示设置成功。
- 非0表示设置失败。

## 约束说明

无

## 调用示例

本接口的调用示例请见[调用示例](SetOpType.md#调用示例)。
