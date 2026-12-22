# \_\_bfloat1622fp4x2_e1m2_rna

## 产品支持情况

<!-- npu="960" id7 -->
- Ascend 960DT系列产品：支持
<!-- end id7 -->
<!-- npu="950" id1 -->
- Ascend 950PR&950DT系列产品：不支持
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
- Atlas推理系列产品Vector Core：不支持
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas训练系列产品：不支持
<!-- end id6 -->

## 功能说明

头文件路径为：`"simt_api/asc_fp4.h"`。

将bfloat16x2\_t类型数据的两个分量遵循CAST\_ROUND模式转换为float4\_e1m2x2\_t类型数据。

## 函数原型

```cpp
inline float4_e1m2x2_t __bfloat1622fp4x2_e1m2_rna(const bfloat16x2_t x)
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| x | 输入 | 源操作数。 |

## 返回值说明

将输入的两个分量遵循CAST\_ROUND模式转换成的float4\_e1m2x2\_t类型数据。特殊值如下：

| x分量值 | 返回值 |
|---|---|
| ±0 | 0 / -0 |
| nan | 0 |
| inf | 1.75 |
| -inf | -1.75 |
| 超出e1m2范围的正值 | 1.75 |
| 超出e1m2范围的负值 | -1.75 |

## 约束说明

SIMT编程场景当前不支持使用该接口。

## 调用示例

- SIMD与SIMT混合编程场景：

    ```cpp
    #include "simt_api/asc_fp4.h"

    // 使用短向量可提升数据搬运效率
    __simt_vf__ __launch_bounds__(1024) inline void simt_bfloat1622fp4x2_e1m2_rna(__gm__ bfloat16x2_t* input, __gm__ float4_e1m2x2_t* output, uint32_t input_total_length)
    {
        uint32_t idx = blockIdx.x * blockDim.x + threadIdx.x;
        // 每个线程处理1个bfloat16x2_t类型的数据，即2个bfloat16_t类型的数据，因此idx >= input_total_length / 2的线程不处理数据
        if (idx >= input_total_length / 2) {
            return;
        }
        output[idx] = __bfloat1622fp4x2_e1m2_rna(input[idx]);
    }
    __global__ __vector__ void cast_kernel(__gm__ bfloat16_t* input, __gm__ uint8_t* output, uint32_t input_total_length)
    {
        asc_vf_call<simt_bfloat1622fp4x2_e1m2_rna>(dim3(1024), (__gm__ bfloat16x2_t*)input, (__gm__ float4_e1m2x2_t*)output, input_total_length);
    }
    ```

输入输出示例如下：

```text
x(bfloat16x2_t)：(1.3, -1.3), (0.25, 2.5), (inf, nan)
result(float4_e1m2x2_t)：(1.25, -1.25), (0.25, 1.75), (1.75, 0)
```
