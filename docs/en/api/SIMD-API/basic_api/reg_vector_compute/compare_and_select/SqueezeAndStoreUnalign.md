# SqueezeAndStoreUnalign

<!-- md-trans-meta sourceCommit=3b45f7c29d0a9e6e24b99c5efb8ba57b438eea6c translatedAt=2026-12-09T05:51:40.855Z pushedAt=2026-12-28T11:34:27.413Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file path is `"basic_api/reg_compute/kernel_reg_compute_gather_mask_intf.h"`.

>[!NOTE] Note
>The function of `SqueezeAndStoreUnalign` is equivalent to first calling [Squeeze](Squeeze.md) in `GatherMaskMode::STORE_REG` mode, and then calling [StoreUnalign](../reg_data_store/StoreUnalign_continuous.md#section620mcpsimp), which uses the AR register to store the offset.

Compresses the valid elements selected by `mask` in the source operand `srcReg` into the destination register `dstReg`. The valid elements are arranged consecutively from low to high bits in `dstReg`, with the remaining positions set to 0, and these elements are continuously moved out to the Unified Buffer (UB).

This API uses the AR special register to record the total number of bytes of valid data continuously moved out. Before the first call of this API in each group, [SqueezeAndStoreUnalignInit](SqueezeAndStoreUnalignInit.md) needs to be called to clear the AR register to zero. Before the API is executed, the value in the AR register indicates the write offset relative to `dstAddr`, in bytes. After the API is executed, the total number of bytes of the elements selected this time is accumulated into the AR register. By continuously calling this API while keeping `dstAddr` and `ureg` unchanged, the filtering results of multiple groups can be continuously written to the UB without manually updating the address. The value in the AR register can be obtained on the scalar side through the [GetSqueezeStatus](../../special_register_access/GetSqueezeStatus.md) API after the VF execution is complete and synchronized through the `V_S` event.

The API writes the main blocks that can completely form 32B to the UB, and temporarily stores the tail block that is less than 32B in the unaligned register `ureg`. After one or more continuous move-outs are complete, [SqueezeAndStoreUnalignFinalize](SqueezeAndStoreUnalignFinalize.md) needs to be called to write the tail block to the UB.

If the accumulated number of valid bytes recorded in the AR register needs to be saved to the UB, [StoreAlignSqueezeStatus](../reg_data_store/StoreAlignSqueezeStatus.md) can be called after the move-out is complete.

**Figure 1** Schematic diagram of filtering and compression within the register<a id="figure1"></a>

![Schematic diagram of filtering and compression within the register](../../../../figures/svg/reg_squeeze.drawio.svg)

## Prototype

```cpp
template <typename T = DefaultType, typename U>
__simd_callee__ inline void SqueezeAndStoreUnalign(__ubuf__ T* dstAddr, U& dstReg, UnalignRegForStore& ureg, U& srcReg, MaskReg& mask)
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| :--- | :--- |
| T | Data type of the destination operand. |
| U | [RegTensor](../register_data_types/RegTensor.md) type of the destination register and source register, for example, `RegTensor<uint32_t>`, which is automatically deduced by the compiler and does not need to be filled in by the user. |

**Table 2** Function parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dstAddr | Output | Destination operand, the UB start address. It does not need to be 32-byte aligned, but must be aligned by `sizeof(T)` bytes. The API does not modify this address. |
| dstReg | Output | Destination operand.<br>Type: `RegTensor`. |
| ureg | Input/Output | Unaligned register, of type [UnalignRegForStore](../register_data_types/UnalignRegForLoad-UnalignRegForStore.md), with a size of 32B, used to temporarily store the data to be moved out that crosses the 32B alignment boundary. |
| srcReg | Input | Source operand.<br>Type: `RegTensor`. |
| mask | Input | Mask register.<br>Type: [MaskReg](../register_data_types/MaskReg.md).<br>Used to control the elements that participate in the move-out in each iteration. |

## Data Type

The supported data types are: int8_t, uint8_t, int16_t, uint16_t, half, int32_t, uint32_t, and float.

## Return Value

None

## Constraints

- The template parameter `regTrait` of `RegTensor` supports only `RegTraitNumOne`, and does not support `RegTraitNumTwo`.
- Before each group of continuous move-outs starts, call `SqueezeAndStoreUnalignInit` once to clear the AR register to zero. Each call in the same group passes the same `dstAddr` and the same `ureg`. After the last call, call `SqueezeAndStoreUnalignFinalize` once to write back the tail block.
- If a data dependency exists between this instruction and other instructions, a synchronization instruction [LocalMemBar](../sync_control/LocalMemBar.md) needs to be inserted to serialize multiple instructions and prevent abnormal data.
- The upper limit of the UB capacity is 256KB. The capacity available to the user varies with the [compilation options and programming scenarios](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/architecture_spec/npu_arch_3510.md#compile-options-description). The sum of `dstAddr` and the accumulated number of bytes recorded in the AR register must not exceed the actual available capacity; otherwise, a write out-of-bounds exception is triggered.

## Examples

```cpp
template <typename T>
__simd_vf__ inline void SqueezeAndStoreUnalignVF(
    __ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> srcReg;
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::UnalignRegForStore ureg;
    AscendC::Reg::MaskReg squeezeMask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::M4>();

    AscendC::Reg::SqueezeAndStoreUnalignInit();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(srcReg, srcAddr, oneRepeatSize);
        AscendC::Reg::SqueezeAndStoreUnalign(dstAddr, dstReg, ureg, srcReg, squeezeMask);
    }
    AscendC::Reg::SqueezeAndStoreUnalignFinalize(dstAddr, ureg);
}
```
