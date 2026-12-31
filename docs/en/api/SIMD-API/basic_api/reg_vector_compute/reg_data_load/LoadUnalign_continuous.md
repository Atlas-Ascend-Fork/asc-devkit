# Continuous Unaligned Load (LoadUnalign)<a name="ZH-CN_TOPIC_0000001955990981"></a>

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T06:09:38.708Z pushedAt=2026-12-28T11:34:27.443Z nl=2 -->

## Applicable Products<a name="section1550532418810"></a>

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reg_data_load/LoadUnAlign_continuous_res.md#id1 -->

## Description<a name="section618mcpsimp"></a>

The header file path is `"basic_api/reg_compute/kernel_reg_compute_datacopy_intf.h"`.

>[!NOTE] Note
>The LoadUnalignPre and LoadUnalign APIs are consistent with the LoadUnAlignPre and LoadUnAlign APIs in terms of functions, template parameters, function parameters, supported data types, and constraints. LoadUnalignPre and LoadUnalign are recommended.

To improve the capability of handling irregular memory addresses, Reg vector computation supports accessing addresses that are not 32-byte aligned during data transfer, reducing the performance overhead caused by unaligned access. LoadUnalign can continuously transfer data from an unaligned Unified Buffer (UB) to [RegTensor](../register_data_types/RegTensor.md). It uses the unaligned register [UnalignRegForLoad](../register_data_types/UnalignRegForLoad-UnalignRegForStore.md) as a temporary buffer to temporarily buffer data crossing alignment boundaries, thereby achieving efficient continuous unaligned data transfer.

There are three types of unaligned movement APIs: the standard movement API, the PostUpdate extended movement API, and the API that uses the [AddrReg](../register_data_types/AddrReg.md) register to store offsets.

The template parameter regTrait of RegTensor supports RegTraitNumOne and RegTraitNumTwo. The specific support status is as follows:

| RegTensor Template Parameter regTrait | Standard Movement API | PostUpdate Extended Movement API | API that Uses the AddrReg Register to Store Offsets |
|-----|-----|-----|-----|
| RegTraitNumOne | After one transfer is completed, the UB address is not updated automatically, and the address must be updated manually in each iteration. | &bull; POST_MODE_NORMAL mode: not supported.<br>&bull; POST_MODE_UPDATE mode: after one transfer is completed, the UB address is updated automatically, and the address does not need to be updated manually in each iteration. | In each iteration, [CreateAddrReg](../register_data_types/AddrReg.md) must be called first to manually set the address offset, and then the transfer instruction is called. |
| RegTraitNumTwo | After one transfer is completed, the UB address is not updated automatically, and the address must be updated manually in each iteration. | &bull; POST_MODE_NORMAL mode: not supported.<br>&bull; POST_MODE_UPDATE mode: after one transfer is completed, the UB address is updated automatically, and the address does not need to be updated manually in each iteration. | Not supported |

For the unaligned load principle, see [Key Features](#key-features).

## Prototype<a name="section620mcpsimp"></a>

The unaligned register UnalignRegForLoad is used as a temporary buffer to temporarily buffer data crossing alignment boundaries, thereby achieving efficient continuous unaligned data transfer. Before reading an unaligned address, call LoadUnalignPre first to initialize and save the data that is not 32-byte aligned, and then call LoadUnalign to load data.

- Standard movement API:

    Recommended API (new name):

    ```cpp
    template <typename T>
    __simd_callee__ inline void LoadUnalignPre(UnalignRegForLoad& ureg, __ubuf__ T* srcAddr)

    template <typename T = DefaultType, typename U>
    __simd_callee__ inline void LoadUnalign(U& dstReg, UnalignRegForLoad& ureg, __ubuf__ T* srcAddr)
    ```

    Original API (retained for compatibility):

    ```cpp
    template <typename T>
    __simd_callee__ inline void LoadUnAlignPre(UnalignRegForLoad& ureg, __ubuf__ T* srcAddr)

    template <typename T = DefaultType, typename U>
    __simd_callee__ inline void LoadUnAlign(U& dstReg, UnalignRegForLoad& ureg, __ubuf__ T* srcAddr)
    ```

- PostUpdate extended movement API:

    Recommended API (new name):

    ```cpp
    template <typename T>
    __simd_callee__ inline void LoadUnalignPre(UnalignRegForLoad& ureg, __ubuf__ T* srcAddr)

    template <typename T = DefaultType, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE, typename U>
    __simd_callee__ inline void LoadUnalign(U& dstReg, UnalignRegForLoad& ureg, __ubuf__ T*& srcAddr, uint32_t postUpdateStride)
    ```

    Original API (retained for compatibility):

    ```cpp
    template <typename T>
    __simd_callee__ inline void LoadUnAlignPre(UnalignRegForLoad& ureg, __ubuf__ T* srcAddr)

    template <typename T = DefaultType, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE, typename U>
    __simd_callee__ inline void LoadUnAlign(U& dstReg, UnalignRegForLoad& ureg, __ubuf__ T*& srcAddr, uint32_t postUpdateStride)
    ```

- API that uses [AddrReg](../register_data_types/AddrReg.md) to store offsets (used together with the [CreateAddrReg](../register_data_types/AddrReg.md) API):

    Recommended API (new name):

    ```cpp
    template <typename T>
    __simd_callee__ inline void LoadUnalignPre(UnalignRegForLoad& ureg, __ubuf__ T* srcAddr, AddrReg& areg)

    template <typename T = DefaultType, typename U>
    __simd_callee__ inline void LoadUnalign(U& dstReg, UnalignRegForLoad& ureg, __ubuf__ T*& srcAddr, AddrReg& areg, uint32_t inc)
    ```

    Original API (retained for compatibility):

    ```cpp
    template <typename T>
    __simd_callee__ inline void LoadUnAlignPre(UnalignRegForLoad& ureg, __ubuf__ T* srcAddr, AddrReg& areg)

    template <typename T = DefaultType, typename U>
    __simd_callee__ inline void LoadUnAlign(U& dstReg, UnalignRegForLoad& ureg, __ubuf__ T*& srcAddr, AddrReg& areg, uint32_t inc)
    ```

## Parameters<a name="section622mcpsimp"></a>

**Table 1** Template parameter description

| Parameter | Description |
|-----|-----|
| T | Data type of the source operand. For supported data types, see [Data Type](#data-type). |
| postMode | Controls whether to enable the automatic UB address update function (post update). Type: [PostLiteral](../aux_data_types/PostLiteral.md). |
| U | RegTensor type of the destination operand. For example RegTensor\<half>, it is automatically deduced by the compiler and does not need to be filled in by the user. |

**Table 2** Parameters

| Parameter | Input/Output | Description |
|-----|-----|-----|
| dstReg | Output | Destination operand. Type: [RegTensor](../register_data_types/RegTensor.md). |
| ureg | Input/Output | Unaligned register of the UnalignRegForLoad type, used to store data that is not 32-byte aligned. The register size is 32 bytes. |
| srcAddr | Input/Output | Source operand, the UB start address, which does not need to be 32-byte aligned. |
| postUpdateStride | Input | Address update stride. Type: uint32_t. Unit: number of elements. There are two cases depending on the value of postMode:<br>&bull; POST_MODE_NORMAL: not supported.<br>&bull; POST_MODE_UPDATE: the actual UB start address for the transfer is srcAddr, and after the transfer, the address update srcAddr += postUpdateStride is performed. |
| areg | Input | Address offset register of the AddrReg type. CreateAddrReg must be called before the transfer to set the address offset. The actual UB address for the transfer is srcAddr + the offset stored in the register. |
| inc | Input | Unused. Set it to 0. |

## Data Type

The data types of the destination operand and the source operand must be consistent.

- When the RegTensor template parameter regTrait is RegTraitNumOne, the supported data types are: b8, b16, b32, and b64.
- When the RegTensor template parameter regTrait is RegTraitNumTwo, the supported data types are: complex32 and b64.

## Return Value

None

## Constraints<a name="section1575141714439"></a>

- The LoadUnalignPre and LoadUnalign APIs must be used together.
- The PostUpdate extended movement API supports only the POST_MODE_UPDATE mode.
- When the RegTensor template parameter regTrait is RegTraitNumTwo, the start position of srcAddr must ensure that at least 2*VL (512B) of readable data is available.
- When the RegTensor template parameter RegTrait is RegTraitNumOne and RegTraitNumTwo, the support status is as follows:

    | RegTensor template parameter RegTrait value | Supported APIs | Supported Data Types |
    |-----|-----|-----|
    | RegTraitNumOne | All APIs | b8, b16, b32, b64 |
    | RegTraitNumTwo | &bull; Standard movement API<br>&bull; POST_MODE_UPDATE mode of the PostUpdate extended movement API | complex32, b64 |

## Key Features

**1. Unaligned data load principle**

**Figure 1**  Unaligned load example<a id="fig-loadunalign-1"></a>  
![](../../../../figures/reg_loadunalign.png)

The following uses the RegTraitNumOne scenario as an example. As shown in [Figure 1 Unaligned load example](#fig-loadunalign-1), data is read from UB address srcAddr ~ 304 and transferred to the destination register dstReg (256B). The processing flow is as follows:

① Call **LoadUnalignPre** to initialize the unaligned load. The unaligned register ureg caches the valid data at UB addresses 32 ~ 64 as the preceding data cache for subsequent unaligned access.

② Call **LoadUnalign**. The hardware instruction loads the aligned data at UB addresses 64 ~ 320 into the temporary register tmpReg, concatenates the data corresponding to srcAddr ~ 64 in ureg with the data corresponding to addresses 64 ~ 304 in tmpReg, and writes the result to dstReg. In addition, the data at UB addresses 288 ~ 320 is written to ureg.

When the RegTensor template parameter regTrait is RegTraitNumTwo, each call to LoadUnalign transfers 2*VL (512B) of data.

**2. Continuous unaligned load and store example**

**Figure 2**  Continuous unaligned load and store example (data type uint32_t)<a id="fig-loadunalign-2"></a>  
![](../../../../figures/reg_loadstoreunalign.png)

**During continuous unaligned load, LoadUnalign caches the subsequent unaligned data to ureg, so the next load does not need to call LoadUnalignPre again. LoadUnalignPre only needs to be called once before the iteration starts, thereby achieving performance optimization of unaligned load.**

**During continuous unaligned store, the StoreUnalign of the next iteration writes the data cached in ureg by the StoreUnalign of the current iteration to UB, so the current iteration does not need to call StoreUnalignPost to write the ureg data to UB. StoreUnalignPost only needs to be called once after the iteration ends, thereby achieving performance optimization of unaligned store.**

As shown in [Figure 2 Continuous unaligned load and store example](#fig-loadunalign-2), to load the uint32_t data [1, 2, 3, ..., 128] at UB addresses 48 ~ 560 into dstReg and then store it back to UB, two load and store operations are required, that is, the for loop is executed twice, and the initialization and post-processing are moved outside the for loop. postUpdateStride = 256B / sizeof(T) (that is, the address offset is 256B each time), and repeatTimes = dataSize / 256B (that is, the number of iterations = total data size / VL).

The following is an example snippet of the POST_MODE_UPDATE mode of the **PostUpdate** extended movement API:

```cpp
template <typename T>
__simd_vf__ inline void LoadUnalignVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint16_t postUpdateStride, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::UnalignRegForLoad ureg1;
    AscendC::Reg::UnalignRegForStore ureg2;
    // Initialize the unaligned load. It only needs to be called once before the iteration starts.
    AscendC::Reg::LoadUnalignPre(ureg1, srcAddr);
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadUnalign(dstReg, ureg1, srcAddr, postUpdateStride);
        AscendC::Reg::StoreUnalign(dstAddr, dstReg, ureg2, postUpdateStride);
    }
    // Perform unaligned store post-processing. It only needs to be called once after the iteration ends.
    AscendC::Reg::StoreUnalignPost(dstAddr, ureg2, 0);
}
```

The specific transfer steps are as follows:

1. Unaligned load initialization: update ureg1 = [1, 2, 3, 4].
2. Unaligned load: tmpReg = [5, 6, 7, ..., 68], the partial data of tmpReg and the data of ureg1 are written to dstReg = [1, 2, 3, ..., 64], and ureg1 is updated to [61, 62, 63, ..., 68].
3. Unaligned store: the partial data [1, 2, 3, ..., 60] of dstReg is written to UB addresses 48 ~ 288, and ureg2 is updated to [61, 62, 63, 64].
4. Unaligned load: tmpReg = [69, 70, 71, ...,128], the tmpReg data and partial data of ureg1 are written to dstReg = [65, 66, 67, ..., 128].
5. Unaligned store: the ureg2 data [61, 62, 63, 64] and the partial data [65, 66, 67, ..., 124] of dstReg are written to UB addresses 288 ~ 544, and ureg2 is updated to [125, 126, 127, 128].
6. Unaligned store post-processing: the data cached in ureg2 [125, 126, 127, 128] is written to UB addresses 544 ~ 560.

## Examples<a name="section15860211204820"></a>

- Standard movement API

    ```cpp
    template <typename T>
    __simd_vf__ inline void LoadUnalignVF1(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint16_t postUpdateStride, uint16_t repeatTimes)
    {
        AscendC::Reg::RegTensor<T> srcReg;
        AscendC::Reg::UnalignRegForLoad ureg0;
        AscendC::Reg::UnalignRegForStore ureg1;
        AscendC::Reg::LoadUnalignPre(ureg0, srcAddr);
        for (uint16_t i = 0; i < repeatTimes; ++i) {
            AscendC::Reg::LoadUnalign(srcReg, ureg0, srcAddr + i * postUpdateStride);
            AscendC::Reg::StoreUnalign(dstAddr, srcReg, ureg1, postUpdateStride);
        }
        AscendC::Reg::StoreUnalignPost(dstAddr, ureg1, 0);
    }
    ```

- PostUpdate extended movement API

    ```cpp
    template <typename T>
    __simd_vf__ inline void LoadUnalignVF2(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint16_t postUpdateStride, uint16_t repeatTimes)
    {
        AscendC::Reg::RegTensor<T> srcReg;
        AscendC::Reg::UnalignRegForLoad ureg0;
        AscendC::Reg::UnalignRegForStore ureg1;
        AscendC::Reg::LoadUnalignPre(ureg0, srcAddr);
        for (uint16_t i = 0; i < repeatTimes; ++i) {
            AscendC::Reg::LoadUnalign(srcReg, ureg0, srcAddr, postUpdateStride);
            AscendC::Reg::StoreUnalign(dstAddr, srcReg, ureg1, postUpdateStride);
        }
        AscendC::Reg::StoreUnalignPost(dstAddr, ureg1, 0);
    }
    ```

- API that uses the AddrReg register to store offsets

    ```cpp
    template <typename T>
    __simd_vf__ inline void LoadUnalignVF3(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint16_t oneRepeatSize, uint16_t repeatTimes)
    {
        AscendC::Reg::RegTensor<T> srcReg;
        AscendC::Reg::UnalignRegForLoad ureg0;
        AscendC::Reg::UnalignRegForStore ureg1;
        AscendC::Reg::AddrReg aReg;
        for (uint16_t i = 0; i < repeatTimes; ++i) {
            aReg = AscendC::Reg::CreateAddrReg<T>(i, oneRepeatSize);
            AscendC::Reg::LoadUnalignPre(ureg0, srcAddr, aReg);
            AscendC::Reg::LoadUnalign(srcReg, ureg0, srcAddr, aReg, 0);
            AscendC::Reg::StoreUnalign(dstAddr, srcReg, ureg1, aReg);
        }
        AscendC::Reg::StoreUnalignPost(dstAddr, ureg1, aReg);
    }
    ```
