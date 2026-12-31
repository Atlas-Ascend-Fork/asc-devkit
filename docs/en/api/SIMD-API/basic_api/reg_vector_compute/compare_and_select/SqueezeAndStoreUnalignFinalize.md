# SqueezeAndStoreUnalignFinalize

<!-- md-trans-meta sourceCommit=3b45f7c29d0a9e6e24b99c5efb8ba57b438eea6c translatedAt=2026-12-09T05:51:54.338Z pushedAt=2026-12-28T11:34:27.414Z nl=2 -->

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

This API is used to end a group of [SqueezeAndStoreUnalign](SqueezeAndStoreUnalign.md) consecutive move-out operations and write the tail block temporarily stored in the unaligned register to the Unified Buffer (UB).

This API is used on the AIV.

## Prototype

```cpp
template <typename T>
__simd_callee__ inline void SqueezeAndStoreUnalignFinalize(__ubuf__ T* dstAddr, UnalignRegForStore& ureg)
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| :--- | :--- |
| T | Data type of the destination operand. |

**Table 2** Function parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dstAddr | Output | UB start address of the destination operand, which must be consistent with the address passed in the call to the main API of the same group. The address does not need to be 32-byte aligned but must be aligned by `sizeof(T)` bytes. |
| ureg | Input | [UnalignRegForStore](../register_data_types/UnalignRegForLoad-UnalignRegForStore.md) register that temporarily stores the tail block, with a length of 32B. Pass the register used in the call to the main API of the same group. |

## Data Type

Supported data types: int8_t, uint8_t, int16_t, uint16_t, half, int32_t, uint32_t, float.

## Return Value

None

## Constraints

- In each group of consecutive move-out operations, call this API once after one or more `SqueezeAndStoreUnalign` calls end.
- The write range of the tail block must fall within the actually available [UB capacity](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/architecture_spec/npu_arch_3510.md#compile-options-description).
- When data dependencies exist between this instruction and other instructions, insert the synchronization instruction [LocalMemBar](../sync_control/LocalMemBar.md) according to the dependency relationship.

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
