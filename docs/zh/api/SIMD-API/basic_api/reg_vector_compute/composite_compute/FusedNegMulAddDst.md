# FusedNegMulAddDst

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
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

## 功能说明

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_vec_fused_intf.h"`。

将源操作数srcReg0与源操作数srcReg1相乘，再加上目的操作数dstReg后取相反数，根据mask将计算结果再写入目的操作数dstReg。计算公式如下：

$$
dstReg_i = - srcReg0_i \times srcReg1_i - dstReg_i
$$

## 函数原型

```cpp
template <typename T = DefaultType, MaskMergeMode mode = MaskMergeMode::ZEROING, typename U>
__simd_callee__ inline void FusedNegMulAddDst(U& dstReg, U& srcReg0, U& srcReg1, MaskReg& mask)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| :----- | :--- |
| T | 源操作数和目的操作数数据类型。|
| mode   | [MaskMergeMode](../aux_data_types/MaskMergeMode.md)枚举类型。选择MERGING模式或ZEROING模式。<br>• ZEROING模式下，mask未筛选的元素在dstReg中置零。<br>• MERGING模式当前不支持。 |
| U | 源操作数和目的操作数的`RegTensor`类型，例如`RegTensor<float>`，由编译器自动推导，用户不需要填写。|

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| :----- | :-------- | :--- |
| dstReg | 输入/输出 | 参与计算的目的操作数。<br>类型为[RegTensor](../register_data_types/RegTensor.md)。 |
| srcReg0 | 输入 | 源操作数。<br>类型为[RegTensor](../register_data_types/RegTensor.md)。 |
| srcReg1 | 输入 | 源操作数。<br>类型为[RegTensor](../register_data_types/RegTensor.md)。 |
| mask | 输入 | 源操作数元素级操作的有效性指示，详细说明请参考[MaskReg](../register_data_types/MaskReg.md)。 |

## 返回值说明

无

## 数据类型

**表3**  数据类型组合

| srcReg0   | srcReg1   | dstReg    |
| :------   | :------   | :-----    |
| half      | half      | half      |
| float     | float     | float     |
|bfloat16_t | bfloat16_t| bfloat16_t|

## 约束说明

- 当前仅支持MaskMergeMode::ZEROING模式，不支持MERGING模式。

## 调用示例

```cpp
template<typename T>
__simd_vf__ inline void FusedNegMulAddDstVF(__ubuf__ T* dstAddr, __ubuf__ T* src0Addr, __ubuf__ T* src1Addr, uint32_t calCount)
{
    uint32_t oneRepeatSize = static_cast<uint32_t>(AscendC::GetVecLen() / sizeof(T));
    uint16_t repeatTimes = static_cast<uint16_t>(AscendC::CeilDivision(calCount, oneRepeatSize));
    AscendC::Reg::RegTensor<T> srcReg0;
    AscendC::Reg::RegTensor<T> srcReg1;
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::MaskReg mask;
    for (uint16_t i = 0; i < repeatTimes; i++) {
        mask = AscendC::Reg::UpdateMask<T>(calCount);
        AscendC::Reg::LoadAlign(srcReg0, src0Addr + i * oneRepeatSize);
        AscendC::Reg::LoadAlign(srcReg1, src1Addr + i * oneRepeatSize);
        AscendC::Reg::FusedNegMulAddDst(dstReg, srcReg0, srcReg1, mask);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```
