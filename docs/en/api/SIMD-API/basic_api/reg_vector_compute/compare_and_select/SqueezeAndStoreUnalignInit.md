# SqueezeAndStoreUnalignInit

<!-- md-trans-meta sourceCommit=3b45f7c29d0a9e6e24b99c5efb8ba57b438eea6c translatedAt=2026-12-09T05:51:56.191Z pushedAt=2026-12-28T11:34:27.415Z nl=2 -->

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

This API is used to start a group of consecutive unaligned move-out operations and clear the AR special register. In subsequent calls to [SqueezeAndStoreUnalign](SqueezeAndStoreUnalign.md) in the same group, the number of valid data bytes moved out is accumulated into the AR register.

This API is used on the AIV.

## Prototype

```cpp
__simd_callee__ inline void SqueezeAndStoreUnalignInit()
```

## Parameters

None

## Return Value

None

## Constraints

- Call this API once before each group of consecutive move-out operations starts. Calling it again during the move-out process of the same group resets the AR byte offset, and subsequent data may overwrite the results that have already been written.
- Before starting a new group of move-out operations, call [SqueezeAndStoreUnalignFinalize](SqueezeAndStoreUnalignFinalize.md) to write back the tail block temporarily stored in the unaligned register from the previous group.
- After this API is executed, the unaligned register used in the first call to `SqueezeAndStoreUnalign` does not need to be initialized in advance.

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
