# ReciprocalCast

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

srcReg在元素类型为U时按元素取倒数，再进一步转换为类型T，根据mask将计算结果写入dstReg。

## 函数原型

```cpp
template <typename T = DefaultType, typename U = DefaultType, const CastTrait& trait = castTrait, typename S, typename V>
__simd_callee__ inline void ReciprocalCast(S& dstReg, V& srcReg, MaskReg& mask)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| T | 目的操作数数据类型。 |
| U | 源操作数数据类型。 |
| trait | 类型转换模式结构体。<br>包括[RegLayout](../aux_data_types/RegLayout.md)、[SatMode](../aux_data_types/SatMode.md)、[MaskMergeMode](../aux_data_types/MaskMergeMode.md)、[RoundMode](../aux_data_types/RoundMode.md)。<br>当前接口[SatMode](../aux_data_types/SatMode.md)、[MaskMergeMode](../aux_data_types/MaskMergeMode.md)和[RoundMode](../aux_data_types/RoundMode.md)实际不生效。 |
| S | 目的操作数的[RegTensor](../register_data_types/RegTensor.md)类型，例如RegTensor&lt;bfloat16_t&gt;，由编译器自动推导，用户不需要填写。 |
| V | 源操作数的[RegTensor](../register_data_types/RegTensor.md)类型，例如RegTensor&lt;fp8_e6m2_t&gt;，由编译器自动推导，用户不需要填写。 |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| dstReg | 输出 | 目的操作数。<br>类型为[RegTensor](../register_data_types/RegTensor.md)。 |
| srcReg | 输入 | 源操作数。<br>类型为[RegTensor](../register_data_types/RegTensor.md)。 |
| mask | 输入 | 源操作数元素级操作的有效性指示，详细说明请参考[MaskReg](../register_data_types/MaskReg.md)。 |

## 数据类型

T 数据类型固定为bfloat16_t，U 数据类型固定为fp8_e6m2_t。

## 返回值说明

无

## 约束说明

- trait中的RegLayout仅支持ZERO和ONE两种模式。
- mask仅支持MaskMergeMode::ZEROING模式。

## 调用示例

```cpp
__simd_vf__ inline void ReciprocalCastVF(__ubuf__ bfloat16_t* dstAddr, __ubuf__ bfloat16_t* srcAddr, uint32_t calCount)
{
    uint32_t oneRepeatSize = static_cast<uint32_t>(AscendC::GetVecLen() / sizeof(bfloat16_t));
    uint16_t repeatTimes = static_cast<uint16_t>(AscendC::CeilDivision(calCount, oneRepeatSize));
    AscendC::Reg::RegTensor<bfloat16_t> srcReg;
    AscendC::Reg::RegTensor<bfloat16_t> dstReg;
    AscendC::Reg::RegTensor<fp8_e6m2_t> tmpReg;
    AscendC::Reg::MaskReg mask;
    static constexpr AscendC::Reg::CastTrait rcTrait = {
    AscendC::Reg::RegLayout::ZERO,        // ReciprocalCast仅支持ZERO/ONE
    AscendC::Reg::SatMode::UNKNOWN,       // SatMode取值不被消费
    AscendC::Reg::MaskMergeMode::ZEROING, // ReciprocalCast仅支持ZEROING
    AscendC::RoundMode::CAST_RINT};       // Cast 约束
    for (uint16_t i = 0; i < repeatTimes; i++) {
        mask = AscendC::Reg::UpdateMask<bfloat16_t>(calCount);
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
        AscendC::Reg::Cast<fp8_e6m2_t, bfloat16_t, rcTrait>(tmpReg, srcReg, mask);
        AscendC::Reg::ReciprocalCast<bfloat16_t, fp8_e6m2_t, rcTrait>(dstReg, tmpReg, mask);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```
