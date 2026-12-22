# \_\_bfloat1622fp8x2\_e8m0\_rz\_sat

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

头文件路径为：`"simt_api/asc_fp8.h"`。

饱和模式下，将bfloat16x2\_t类型数据的两个分量遵循CAST\_TRUNC模式转换为float8\_e8m0\_t精度，返回转换后的float8\_e8m0x2\_t类型数据。

## 函数原型

```cpp
inline float8_e8m0x2_t __bfloat1622fp8x2_e8m0_rz_sat(const bfloat16x2_t x)
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| x | 输入 | 源操作数。 |

## 返回值说明

将输入的两个分量遵循CAST\_TRUNC模式转换成的float8\_e8m0x2\_t类型数据。由于float8\_e8m0\_t没有符号位，符号相反的两个bfloat16\_t输入转换后会得到相同的float8\_e8m0\_t结果。特殊值如下：

| x分量值 | 非饱和模式返回值 | 饱和模式返回值 |
|---|---|---|
| ±0 | $2^{-127}$ | $2^{-127}$ |
| 绝对值小于float8\_e8m0\_t最小值 | $2^{-127}$ | $2^{-127}$ |
| nan | nan | $2^{-127}$ |
| inf | nan | $2^{127}$ |
| -inf | nan | $2^{127}$ |
| 绝对值大于float8\_e8m0\_t最大值 | $2^{127}$ | $2^{127}$ |

## 约束说明

使用此接口前需将CTRL\[60\]寄存器设置为0，否则饱和模式不生效。设置方式请参见[控制饱和行为的方式](../../common_constraints.md#控制饱和行为的方式)。

SIMT编程场景当前不支持使用该接口。

## 调用示例

- SIMD与SIMT混合编程场景：

    ```cpp
    #include "simt_api/asc_fp8.h"
    #include "basic_api/kernel_operator_common_intf.h"

    // 使用短向量可提升数据搬运效率
    __simt_vf__ __launch_bounds__(1024) inline void simt_bfloat1622fp8x2_e8m0_rz_sat(__gm__ bfloat16x2_t* input, __gm__ float8_e8m0x2_t* output, uint32_t input_total_length)
    {
        uint32_t idx = blockIdx.x * blockDim.x + threadIdx.x;
        // 每个线程处理1个bfloat16x2_t类型的数据，即2个bfloat16_t类型的数据，因此idx >= input_total_length / 2的线程不处理数据
        if (idx >= input_total_length / 2) {
            return;
        }
        output[idx] = __bfloat1622fp8x2_e8m0_rz_sat(input[idx]);
    }
    __global__ __vector__ void cast_kernel(__gm__ bfloat16_t* input, __gm__ uint8_t* output, uint32_t input_total_length)
    {
        AscendC::SetCtrlSpr<60, 60>(0);  // 将CTRL[60]设置为0，使饱和模式生效。
        asc_vf_call<simt_bfloat1622fp8x2_e8m0_rz_sat>(dim3(1024), (__gm__ bfloat16x2_t*)input, (__gm__ float8_e8m0x2_t*)output, input_total_length);
    }
    ```

输入输出示例如下：

```text
x(bfloat16x2_t)：(2.0, 1.5), (3.0, 0.5), (4.0, 1.25)
result(float8_e8m0x2_t)：(2.0, 1.0), (2.0, 0.5), (4.0, 1.0)
```
