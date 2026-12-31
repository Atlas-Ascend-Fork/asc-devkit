# SetReduceType

<!-- md-trans-meta sourceCommit=14a229f088e2c4669edf4202b9657d42aeaa3963 translatedAt=2026-12-09T02:46:28.106Z pushedAt=2026-12-28T11:34:27.076Z nl=2 -->

## Description

Sets the Reduce operation type, which takes effect only on communication tasks with reduction operations.

## Prototype

```cpp
uint32_t SetReduceType(uint32_t reduceType, uint8_t dstDataType = 0, uint8_t srcDataType = 0)
```

## Parameters

**Table 1**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| reduceType | Input | Reduction operation type. Takes effect only for communication tasks with reduction operations. The value is of the uint32_t type. For details about the value, see [Table 2](../HCCL_Kernel/HCCL_usage.md#table2469980529). For supported operation types and constraints, see [op description of AllReduce](../HCCL_Kernel/AllReduce.md#op-description) and [op description of ReduceScatter](../HCCL_Kernel/ReduceScatter.md#op-description). |
| dstDataType | Input | Data type of the output data in the communication task. The value is of the uint8_t type. For the value range of this parameter, see [Table 1](../HCCL_Kernel/HCCL_usage.md#table116710585514).<!-- npu="950" id1 --><br><br>For Ascend 950PR&950DT products, different communication tasks support different output data types, as follows:<br>For AllReduce, AllGather, AllToAll, AllToAllV, and AllToAllVWrite communication tasks: the output data type must be the same as the input data type. For the input data types supported by each communication task, see srcDataType.<br>For the ReduceScatter communication task, when the AI CPU serves as the server, the output data type must be the same as the input data type. When the CCU serves as the server and the input data type is int16_t, half, bfloat16_t, int32_t, or float, the output data type must be the same as the input data type. For the input/output type combinations and algorithm constraints of int8_t, see [op description of ReduceScatter](../HCCL_Kernel/ReduceScatter.md#op-description).<!-- end id1 --> |
| srcDataType | Input | Data type of the input data in the communication task. The value is of the uint8_t type. For the value range of this parameter, see [Table 1](../HCCL_Kernel/HCCL_usage.md#table116710585514).<!-- npu="950" id2 --><br><br>For Ascend 950PR&950DT products, when the CCU serves as the server, the input data types supported by different communication tasks are as follows:<br>AllReduce communication task: for supported data types and constraints, see [AllReduce data types](../HCCL_Kernel/AllReduce.md#data-type).<br>AllGather, AllToAll, AllToAllV, and AllToAllVWrite communication tasks: the supported input types are int8_t, uint8_t, hifloat8_t, fp8_e5m2_t, fp8_e4m3fn_t, int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, float, int64_t, and double.<br>ReduceScatter communication task: for supported data types and constraints, see [ReduceScatter data types](../HCCL_Kernel/ReduceScatter.md#data-type).<!-- end id2 --> |

## Return Value

- 0 indicates success.
- A non-zero value indicates failure.

## Constraints

<!-- npu="950" id3 -->
For Ascend 950PR&950DT products, this API only sets the Tiling configuration and does not verify whether the communication server and communication algorithm support the corresponding data type and reduction operation combination. The configuration must meet the constraints of [AllReduce](../HCCL_Kernel/AllReduce.md#op-description) or [ReduceScatter](../HCCL_Kernel/ReduceScatter.md#op-description), and must be consistent with the server type selected for the Hccl object.
<!-- end id3 -->
<!-- npu="A3" id4 -->
For Atlas A3 products, this API is not supported.
<!-- end id4 -->
<!-- npu="910b" id5 -->
For Atlas A2 products, this API is not supported.
<!-- end id5 -->

## Examples

For an example of calling this API, see [Examples](SetOpType.md#examples).
