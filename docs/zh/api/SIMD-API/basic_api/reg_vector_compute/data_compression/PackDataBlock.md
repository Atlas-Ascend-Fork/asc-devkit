# PackDataBlock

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

头文件路径为：`"basic_api/reg_compute/kernel_reg_compute_pack_intf.h"`。

将源操作数srcReg每个DataBlock（32B）中的最低位元素写入dstReg的低位。

以float类型为例，每个DataBlock包含8个元素。如图1所示，前4个DataBlock中的第0、8、16、24号源元素依次写入dstReg的第0至3号位置。

图1  PackDataBlock示意图（前4个DataBlock）

![PackDataBlock示意图](../../../../figures/reg_pack_data_block.svg)

## 函数原型

```cpp
template <typename T = DefaultType, typename U>
__simd_callee__ inline void PackDataBlock(U& dstReg, U& srcReg)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| :----- | :--- |
| T | 源操作数和目的操作数数据类型。|
| U | 源操作数和目的操作数的`RegTensor`类型，例如`RegTensor<float>`，由编译器自动推导，用户不需要填写。|

**表2**  函数参数说明

| 参数名 | 输入/输出 | 描述 |
| :----- | :-------- | :--- |
| dstReg | 输出 | 目的操作数。<br>类型为[RegTensor](../register_data_types/RegTensor.md)。 |
| srcReg | 输入 | 源操作数。<br>类型为[RegTensor](../register_data_types/RegTensor.md)。 |

## 返回值说明

无

## 数据类型

支持的数据类型为：int16_t、uint16_t、half、int32_t、uint32_t、float、int64_t、uint64_t。

## 约束说明

无

## 调用示例

```cpp
template<typename T, typename U>
__simd_vf__ inline void PackDataBlockVF(__ubuf__ T* dstAddr, __ubuf__ U* srcAddr, uint16_t repeatTimes, uint32_t calCount)
{
    uint32_t oneRepeatSize = static_cast<uint32_t>(AscendC::GetVecLen() / sizeof(U));
    uint32_t tail_num = static_cast<uint32_t>(AscendC::CeilDivision(
        (calCount - repeatTimes * oneRepeatSize) * sizeof(U), 32));
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::RegTensor<U> srcReg;
    AscendC::Reg::UnalignRegForStore uReg;
    for (uint16_t i = 0; i < repeatTimes; i++) {
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
        AscendC::Reg::PackDataBlock(dstReg, srcReg);
        AscendC::Reg::StoreUnAlign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(dstAddr, dstReg, uReg, 8);
    }
    AscendC::Reg::LoadAlign(srcReg, srcAddr + repeatTimes * oneRepeatSize);
    AscendC::Reg::PackDataBlock(dstReg, srcReg);
    AscendC::Reg::StoreUnAlign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(dstAddr, dstReg, uReg, tail_num);
    AscendC::Reg::StoreUnAlignPost<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(dstAddr, uReg, 0);
}
```
