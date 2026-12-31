# Pack<a name="ZH-CN_TOPIC_0000002010754854"></a>

<!-- md-trans-meta sourceCommit=55cfc19d943d46dec12b308e9817d1abb044c366 translatedAt=2026-12-09T05:56:46.056Z pushedAt=2026-12-28T11:34:27.421Z nl=2 -->

## Applicable Products<a name="section1550532418810"></a>

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/data_compression/Pack_res.md#id1 -->

## Description<a name="section16390191715619"></a>

The header file path is `"basic_api/reg_compute/kernel_reg_compute_pack_intf.h"`.

Selects the lower 8 bits (for the b16 type), lower 16 bits (for the b32 type), or lower 32 bits (for the b64 type) of the elements in the source operand **srcReg** and writes them into the lower half or upper half of **dstReg**.

> [!NOTE] Note
>
> - When the source operand is of the b16 or b32 type and `part` is `HighLowPart::LOWEST`, the behavior of the upper half of the destination operand is undefined. When `part` is `HighLowPart::HIGHEST`, the behavior of the lower half of the destination operand is undefined.
> - When the source operand is of the b64 type and `regTrait` is `RegTraitNumOne`, the other half that does not receive the compressed result is set to 0.
> - When the source operand is of the b64 type and `regTrait` is `RegTraitNumTwo`, only the `HighLowPart::LOWEST` pattern is supported, and the selected lower 32 bits of data fill the entire destination register.

**Figure 1** Pack low-bit pattern diagram (using uint16_t compressed into uint8_t as an example)

![Pack low-bit pattern diagram](../../../../figures/svg/reg_pack_to_low.drawio.svg)

**Figure 2** Pack high-bit pattern diagram (using uint16_t compressed into uint8_t as an example)

![Pack high-bit pattern diagram](../../../../figures/svg/reg_pack_to_high.drawio.svg)

## Prototype<a name="section620mcpsimp"></a>

```cpp
template <typename T = DefaultType, typename U = DefaultType, HighLowPart part = HighLowPart::LOWEST, typename S, typename V>
__simd_callee__ inline void Pack(S& dstReg, V& srcReg)
```

## Parameters<a name="section622mcpsimp"></a>

**Table 1** Template parameter description

| Parameter | Description |
| ------ | ------ |
| T | Destination operand data type.<br> For the data type constraints of the source operand and destination operand, see [Table: Data type mapping between source operand and destination operand](#table3).|
| U | Data type of the source operand. |
| part | Enumeration type that controls whether to write to the lower half or upper half of dstReg.<br>• HighLowPart::LOWEST, low mode, writes to the lower half of dstReg.<br>• HighLowPart::HIGHEST, high mode, writes to the upper half of dstReg.<br> Note: RegTraitNumTwo supports only the LOWEST mode.|
| S | Destination operand of the [RegTensor](../register_data_types/RegTensor.md) type, automatically inferred by the compiler and does not need to be filled in by the user. |
| V | **RegTensor** type of the source operand, automatically deduced by the compiler. The user does not need to specify it. |

**Table 2** Function parameter description

| Parameter | Description |
| ------ | ------ |
| dstReg | Destination operand.<br> Type: RegTensor. |
| srcReg | Source operand.<br> Type: RegTensor. |

## Return Value<a name="section640mcpsimp"></a>

None

## Data Types

**Table 3**  Data type mapping between source operands and destination operands<a id="table3"></a>

| T Data Type | U Data Type |
| ------ | ------ |
| uint8_t | int16_t |
| uint8_t | uint16_t |
| uint16_t | int32_t |
| uint16_t | uint32_t |
| uint32_t | int64_t |
| uint32_t | uint64_t |

## Constraints<a name="section633mcpsimp"></a>

None

## Examples<a name="section932512912207"></a>

```cpp
template<typename T, typename U, int32_t mode = 0>
__simd_vf__ inline void PackVF(__ubuf__ T* dstAddr, __ubuf__ U* srcAddr, uint32_t oneDstRepSize, uint32_t oneSrcRepSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<U> srcReg;
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::ALL>();
    for (uint16_t i = 0; i < repeatTimes; i++) {
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneSrcRepSize);
        if constexpr (mode == 0) {
            AscendC::Reg::Pack<T, U, AscendC::Reg::HighLowPart::LOWEST>(dstReg, srcReg);
        } else if constexpr (mode == 1) {
            AscendC::Reg::Pack<T, U, AscendC::Reg::HighLowPart::HIGHEST>(dstReg, srcReg);
        }
        AscendC::Reg::StoreAlign(dstAddr + i * oneDstRepSize, dstReg, mask);
    }
}
```
