# StoreAlignSqueezeStatus

<!-- md-trans-meta sourceCommit=3b45f7c29d0a9e6e24b99c5efb8ba57b438eea6c translatedAt=2026-12-09T06:16:01.182Z pushedAt=2026-12-28T11:34:27.448Z nl=2 -->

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

The header file path is `"basic_api/reg_compute/kernel_reg_compute_datacopy_intf.h"`.

On the AIV, writes the accumulated valid data byte count recorded in the AR register to UB as a `uint32_t` value. The AR value is accumulated by [SqueezeAndStoreUnalign](../compare_and_select/SqueezeAndStoreUnalign.md) during continuous move-out. To read this value directly outside the VF, use [GetSqueezeStatus](../../special_register_access/GetSqueezeStatus.md).

## Prototype

- Single-parameter overload: Writes the AR value directly to the location pointed to by `dstAddr`.

    ```cpp
    __simd_callee__ inline void StoreAlignSqueezeStatus(__ubuf__ uint32_t* dstAddr)
    ```

- Normal overload with offset: Writes the AR value to the location offset by `offset` bytes from `dstAddr`.

    ```cpp
    __simd_callee__ inline void StoreAlignSqueezeStatus(__ubuf__ uint32_t* dstAddr, int32_t offset)
    ```

- PostUpdate overload: First writes the AR value to the location currently pointed to by `dstAddr`, then updates `dstAddr` to the address after the `offset`-byte offset.

    ```cpp
    template <PostLiteral postMode>
    __simd_callee__ inline void StoreAlignSqueezeStatus(__ubuf__ uint32_t*& dstAddr, int32_t offset)
    ```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| :--- | :--- |
| postMode | Address update mode of the PostUpdate overload. Explicitly pass `PostLiteral::POST_MODE_UPDATE`. |

**Table 2** Function parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dstAddr | Output for the normal overload, input/output for the PostUpdate overload | UB address that receives the AR value. The PostUpdate overload passes the pointer by reference. |
| offset | Input | Byte offset. The normal overload with offset uses it to specify the write location relative to `dstAddr`. The PostUpdate overload uses it to update the pointer. |

## Return Value

None

## Constraints

- Before calling, use `SqueezeAndStoreUnalign` to complete the filtered move-out and generate the AR value to be saved.
- The write address must be 4-byte aligned, and the write range must fall within the actually available UB. The destination address updated by the PostUpdate overload must also be 4-byte aligned and within the available UB range.
- When this instruction has data dependencies with other instructions, insert the synchronization instruction [LocalMemBar](../sync_control/LocalMemBar.md) according to the dependency relationship.

## Examples

```cpp
__simd_vf__ inline void SqueezeAndSaveStatus(
    __ubuf__ uint32_t* statusAddr, __ubuf__ float* dstAddr, __ubuf__ float* srcAddr, uint32_t oneRepeatSize,
    uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<float> srcReg, dstReg;
    AscendC::Reg::UnalignRegForStore ureg;
    auto mask = AscendC::Reg::CreateMask<float, AscendC::Reg::MaskPattern::M4>();

    AscendC::Reg::SqueezeAndStoreUnalignInit();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign<float, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(srcReg, srcAddr, oneRepeatSize);
        AscendC::Reg::SqueezeAndStoreUnalign(dstAddr, dstReg, ureg, srcReg, mask);
    }
    AscendC::Reg::SqueezeAndStoreUnalignFinalize(dstAddr, ureg);

    AscendC::Reg::StoreAlignSqueezeStatus(statusAddr);
}
```
