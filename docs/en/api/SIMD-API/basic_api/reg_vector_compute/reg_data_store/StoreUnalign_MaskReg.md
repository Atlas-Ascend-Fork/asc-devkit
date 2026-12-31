# MaskReg Unaligned Move-Out (StoreUnalign)<a name="ZH-CN_TOPIC_0000002554449396"></a>

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T06:16:43.596Z pushedAt=2026-12-28T11:34:27.449Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reg_data_store/StoreUnAlign_MaskReg_res.md#id1 -->

## Description

The header file path is: `"basic_api/reg_compute/kernel_reg_compute_datacopy_intf.h"`.

>[!NOTE] Note
>The StoreUnalign and StoreUnalignPost APIs are consistent with the StoreUnAlign and StoreUnAlignPost APIs in terms of function, template parameters, function parameters, supported data types, and constraints. StoreUnalign and StoreUnalignPost are recommended.

StoreUnalign moves data continuously from [MaskReg](../register_data_types/MaskReg.md) to an unaligned Unified Buffer (UB). It uses the unaligned register UnalignRegForStore as a temporary buffer to hold data that crosses alignment boundaries, thereby enabling efficient continuous unaligned data transfer.

## Prototype

Recommended API (new name):

```cpp
template <typename T>
__simd_callee__ inline void StoreUnalign(__ubuf__ T*& dstAddr, MaskReg& mask, UnalignRegForStore& ureg)

template <typename T, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE>
__simd_callee__ inline void StoreUnalignPost(__ubuf__ T*& dstAddr, UnalignRegForStore& ureg, int32_t postUpdateStride)
```

Original API (retained for compatibility):

```cpp
template <typename T>
__simd_callee__ inline void StoreUnAlign(__ubuf__ T*& dstAddr, MaskReg& mask, UnalignRegForStore& ureg)

template <typename T, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE>
__simd_callee__ inline void StoreUnAlignPost(__ubuf__ T*& dstAddr, UnalignRegForStore& ureg, int32_t postUpdateStride)
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
|-----|-----|
| T | Data type of the destination operand. For supported data types, see [Data Type](#data-type). |
| postMode | Controls whether to enable the automatic UB address update function (post update). Type: PostLiteral. For details, see [PostLiteral](../aux_data_types/PostLiteral.md). |

**Table 2** Parameters

| Parameter | Input/Output | Description |
|-----|-----|-----|
| dstAddr | Input/Output | Destination operand, the start address of UB. 32-byte alignment is not required. 16-byte alignment is required for the b16 data type, and 8-byte alignment is required for the b32 data type. |
| mask | Input | Source operand, type is [MaskReg](../register_data_types/MaskReg.md). |
| ureg | Input/Output | Unaligned register, type UnalignRegForStore, used to store data that is not 32B-aligned. The register size is 32 bytes. |
| postUpdateStride | Input | Address update stride, type uint32_t, unit: number of elements. There are two cases depending on the value of postMode:<br>&bull; POST_MODE_NORMAL: not supported.<br>&bull; POST_MODE_UPDATE: the actual UB start address for the move is dstAddr, and after the move, the address update dstAddr += postUpdateStride is performed. |

## Data Type

The supported data types of the destination operand are: b16, b32.

## Return Value

None

## Constraints

- When the data type is b16, the address in UB must be 16-byte aligned. After the move is complete, the UB address is updated by a 16B offset, and no need to manually update the address.
- When the data type is b32, the address in UB must be 8-byte aligned. After the move is complete, the UB address is updated by an 8B offset, and there is no need to manually update the address.

## Key Features

**Unaligned data move-out principle**

According to the [MaskReg principle](../register_data_types/MaskReg.md), when the operand type is b16, each element corresponds to 2 bits of MaskReg, and only the least significant bit of the 2 bits is valid. When the operand type is b32, each element corresponds to 4 bits of MaskReg, and only the least significant bit of the 4 bits is valid.

Move the source register MaskReg (32B) out to unaligned UB:

- When the data type at the UB address is b16, the hardware instruction extracts the least significant bit (LSB) from each 2-bit data, packs the 32B data in MaskReg into 16B, and writes it to UB. After the move is complete, the UB address is updated by a 16B offset.
- When the data type at the UB address is b32, the hardware instruction extracts the least significant bit (LSB) from each 4-bit data, packs the 32B data in MaskReg into 8B, and writes it to UB. After the move is complete, the UB address is updated by an 8B offset.

## Examples

```cpp
template <typename T>
__simd_vf__ inline void StoreUnalignVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t count, uint16_t oneRepeatSize, uint16_t offset, uint16_t repeatTimes)
{
    AscendC::Reg::MaskReg mask;
    AscendC::Reg::UnalignRegForStore ureg;
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign(mask, srcAddr + i * oneRepeatSize);
        // MaskReg unaligned move out automatically performs address offset.
        // When the data type is b16, 32 bytes are packed into 16 bytes, and the offset is 16 bytes.
        // When the data type is b32, 32 bytes are packed into 8 bytes, and the offset is 8 bytes.
        AscendC::Reg::StoreUnalign(dstAddr, mask, ureg);
    }
    AscendC::Reg::StoreUnalignPost(dstAddr, ureg, 0);
}
```
