# Squeeze<a name="ZH-CN_TOPIC_0000002009320090"></a>

<!-- md-trans-meta sourceCommit=3b45f7c29d0a9e6e24b99c5efb8ba57b438eea6c translatedAt=2026-12-09T05:51:49.373Z pushedAt=2026-12-28T11:34:27.413Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/compare_and_select/Squeeze_res.md#id1 -->

## Description<a name="section618mcpsimp"></a>

The header file path is: `"basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"`.

<!-- npu="950" id12 -->
>[!NOTE] Note
>On Ascend 950PR&950DT products, [SqueezeAndStoreUnalign](SqueezeAndStoreUnalign.md) can be used to complete the filtering in `GatherMaskMode::STORE_REG` mode and the consecutive move-out using the AR offset in a single call. Before each group's move-out starts, call [SqueezeAndStoreUnalignInit](SqueezeAndStoreUnalignInit.md) once to clear the AR register to zero. After the last move-out ends, call [SqueezeAndStoreUnalignFinalize](SqueezeAndStoreUnalignFinalize.md) once to write the remaining tail block to UB.
<!-- end id12 -->

Copies the valid elements selected by the mask in the input **srcReg** to **dstReg** in sequence. The valid elements are arranged contiguously from low to high in **dstReg**, and the remaining positions are set to 0, as shown in [Figure 1](#figure1).

**Figure 1**  Squeeze computation diagram<a id="figure1"></a>

![Squeeze computation diagram](../../../../figures/svg/reg_squeeze.drawio.svg)

In particular, when the template parameter store value is `GatherMaskMode::STORE_REG`, `Squeeze` stores the total byte count of the valid elements into the [AR special register](../../special_register_access/GetSpr.md#table37531617424). In this case, when used in conjunction with the scenario 3 API of [consecutive unaligned move-out](../reg_data_store/StoreUnalign_continuous.md) (no explicit offset needs to be passed in), `StoreUnalign` automatically reads the valid byte count from the AR register as the address offset. See [Examples](#examples).

## Prototype<a name="section620mcpsimp"></a>

```cpp
template <typename T = DefaultType, GatherMaskMode store = GatherMaskMode::NO_STORE_REG, typename U>
__simd_callee__ inline void Squeeze(U& dstReg, U& srcReg, MaskReg& mask)
```

## Parameters<a name="section622mcpsimp"></a>

**Table 1** Template parameter description

| Parameter | Description |
| :----- | :--- |
| T | Data type of the destination operand and source operand. |
| store | **GatherMaskMode** selects whether to store the total number of bytes of valid elements into the AR register. For the AR register description, see [Table Template parameter description](../../special_register_access/GetSpr.md#table37531617424).<br>• **NO_STORE_REG**: The total number of bytes of valid elements is not stored into the AR register.<br>• **STORE_REG**: The total number of bytes of valid elements is stored into the AR register. |
| U | [RegTensor](../register_data_types/RegTensor.md) type of the destination operand and source operand, for example, `RegTensor<uint32_t>`, which is automatically deduced by the compiler and does not need to be specified by you. |

**Table 2** Function parameter description

| Parameter | Input/Output | Description |
| :----- | :-------- | :--- |
| dstReg | Output | Destination operand.<br>Type is RegTensor. |
| srcReg | Input | Source operand.<br>Type is RegTensor. |
| mask | Input | **mask** controls the elements that participate in the computation within each iteration. |

## Return Value

None

## Data Types<a name="zh-cn_topic_0000002568284054_section1962315623118"></a>

The supported data types are: int8\_t, uint8\_t, int16\_t, uint16\_t, half, int32\_t, uint32\_t, float.

## Constraints<a name="section177921451558"></a>

- When the value of the template parameter store is `GatherMaskMode::STORE_REG`, due to hardware constraints, the `StoreUnalign` instruction and the `Squeeze` instruction must be used alternately, for example:

  ```cpp
  AscendC::Reg::Squeeze<T, AscendC::Reg::GatherMaskMode::STORE_REG>(dstVreg, srcVreg, mask);
  AscendC::Reg::StoreUnalign(dstAddr, dstVreg, ureg);
  AscendC::Reg::Squeeze<T, AscendC::Reg::GatherMaskMode::STORE_REG>(dstVreg, srcVreg, mask);
  AscendC::Reg::StoreUnalign(dstAddr, dstVreg, ureg);
  ```

- When the value of `store` is `GatherMaskMode::NO_STORE_REG`, `Squeeze` does not update the AR register, and therefore cannot be used in conjunction with the three-parameter overload of `StoreUnalign`.

## Examples<a name="section642mcpsimp"></a>

The following example shows a typical way of using `Squeeze` in conjunction with `StoreUnalign` (the STORE_REG mode of `Squeeze`, with `StoreUnalign` using the byte count of valid elements in the AR register as the offset). Before each group of consecutive move-out starts, `ClearSpr` is called once to clear the AR register to zero.

```cpp
template<typename T>
__simd_vf__ inline void SqueezeVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> srcReg0;
    AscendC::Reg::RegTensor<T> srcReg1;
    AscendC::Reg::UnalignRegForStore ureg;
    AscendC::Reg::MaskReg sqzMask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::H>();
    AscendC::Reg::ClearSpr<AscendC::SpecialPurposeReg::AR>();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(srcReg0, srcAddr, oneRepeatSize);
        AscendC::Reg::Squeeze<T, AscendC::Reg::GatherMaskMode::STORE_REG>(srcReg1, srcReg0, sqzMask);
        AscendC::Reg::StoreUnalign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(dstAddr, srcReg1, ureg);
    }
    AscendC::Reg::StoreUnalignPost(dstAddr, ureg);
}
```
