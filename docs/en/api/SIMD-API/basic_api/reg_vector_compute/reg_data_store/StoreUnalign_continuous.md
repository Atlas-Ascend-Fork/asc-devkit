# Continuous Unaligned Move-Out (StoreUnalign)<a name="ZH-CN_TOPIC_0000001929071470"></a>

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:16:32.067Z pushedAt=2026-12-29T08:12:46.028Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/reg_vector_compute/reg_data_store/StoreUnAlign_continuous_res.md#id1 -->

## Description<a name="section618mcpsimp"></a>

The header file path is: `"basic_api/reg_compute/kernel_reg_compute_datacopy_intf.h"`.

>[!NOTE] Note
>The StoreUnalign and StoreUnalignPost APIs keep consistent with the StoreUnAlign and StoreUnAlignPost APIs in terms of function, template parameters, function parameters, supported data types, and constraints. StoreUnalign and StoreUnalignPost are recommended.

To improve the processing capability for irregular memory addresses, Reg vector computation supports accessing addresses that are not 32-byte aligned during data copy, reducing the performance overhead caused by unaligned access. StoreUnalign can continuously copy data from [RegTensor](../register_data_types/RegTensor.md) to an unaligned Unified Buffer (UB). It uses the unaligned register UnalignRegForStore as a temporary cache area to temporarily store data crossing alignment boundaries, thereby achieving efficient continuous unaligned data transfer.

The unaligned copy APIs include: the PostUpdate extended copy API, the API that uses the [AddrReg](../register_data_types/AddrReg.md) register to store offsets, and the API that uses the [AR register](../compare_and_select/Squeeze.md) to store offsets.

<!-- npu="950" id18 -->
>[!NOTE] Note
>On Ascend 950PR&950DT products, when filtering elements by mask and performing continuous store using AR offsets, it is recommended to use [SqueezeAndStoreUnalign](../compare_and_select/SqueezeAndStoreUnalign.md) to complete filtering and store. Call [SqueezeAndStoreUnalignInit](../compare_and_select/SqueezeAndStoreUnalignInit.md) once before each group of stores to clear the AR register, and call [SqueezeAndStoreUnalignFinalize](../compare_and_select/SqueezeAndStoreUnalignFinalize.md) once after the last store to write the remaining tail block to UB.
<!-- end id18 -->

The template parameter regTrait of RegTensor supports RegTraitNumOne and RegTraitNumTwo. The specific support status is as follows:

| RegTensor Template Parameter regTrait | PostUpdate Extended Copy API | API Using AddrReg Register to Store Offsets | API Using AR Register to Store Offsets |
|-----|-----|-----|-----|
| RegTraitNumOne | &bull; POST_MODE_NORMAL mode: not supported.<br>&bull; POST_MODE_UPDATE mode: after one copy is complete, the UB address is automatically updated, and no manual address update is required for each iteration. | In each iteration, call CreateAddrReg first to set the address offset, and then call the copy instruction. | &bull; POST_MODE_NORMAL mode: after one copy is complete, the UB address is not automatically updated, and a manual address update is required for each iteration.<br>&bull; POST_MODE_UPDATE mode: after one copy is complete, the UB address is automatically updated, and no manual address update is required for each iteration. |
| RegTraitNumTwo | &bull; POST_MODE_NORMAL mode: not supported.<br>&bull; POST_MODE_UPDATE mode: after one copy is complete, the UB address is automatically updated, and no manual address update is required for each iteration. | Not supported | Not supported |

For the unaligned store principle, see [Key Features](#key-features).

## Prototype<a name="section620mcpsimp"></a>

The unaligned register UnalignRegForStore serves as a temporary cache area to temporarily store data crossing alignment boundaries, thereby achieving efficient continuous unaligned data transfer. Before writing to an unaligned address, call StoreUnalign first, and then call StoreUnalignPost for post-processing to process the tail block data that is not 32-byte aligned.

- PostUpdate extended copy API

    Recommended API (new name):

    ```cpp
    template <typename T = DefaultType, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE, typename U>
    __simd_callee__ inline void StoreUnalign(__ubuf__ T*& dstAddr, U& srcReg, UnalignRegForStore& ureg, uint32_t postUpdateStride)

    template <typename T, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE>
    __simd_callee__ inline void StoreUnalignPost(__ubuf__ T*& dstAddr, UnalignRegForStore& ureg, int32_t postUpdateStride)
    ```

    Original API (reserved for compatibility):

    ```cpp
    template <typename T = DefaultType, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE, typename U>
    __simd_callee__ inline void StoreUnAlign(__ubuf__ T*& dstAddr, U& srcReg, UnalignRegForStore& ureg, uint32_t postUpdateStride)

    template <typename T, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE>
    __simd_callee__ inline void StoreUnAlignPost(__ubuf__ T*& dstAddr, UnalignRegForStore& ureg, int32_t postUpdateStride)
    ```

- API using AddrReg register to store offsets

    Recommended API (new name):

    ```cpp
    template <typename T = DefaultType, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE, typename U>
    __simd_callee__ inline void StoreUnalign(__ubuf__ T*& dstAddr, U& srcReg, UnalignRegForStore& ureg, AddrReg& areg)

    template <typename T>
    __simd_callee__ inline void StoreUnalignPost(__ubuf__ T*& dstAddr, UnalignRegForStore& ureg, AddrReg& areg)
    ```

    Original API (reserved for compatibility):

    ```cpp
    template <typename T = DefaultType, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE, typename U>
    __simd_callee__ inline void StoreUnAlign(__ubuf__ T*& dstAddr, U& srcReg, UnalignRegForStore& ureg, AddrReg& areg)

    template <typename T>
    __simd_callee__ inline void StoreUnAlignPost(__ubuf__ T*& dstAddr, UnalignRegForStore& ureg, AddrReg& areg)
    ```

- API using AR register to store offsets: used together with [Squeeze](../compare_and_select/Squeeze.md). Squeeze stores the total number of bytes of valid elements into the AR special register. This API uses the number of valid elements in the AR register as the store offset.

    Recommended API (new name):

    ```cpp
    template <typename T = DefaultType, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE, typename U>
    __simd_callee__ inline void StoreUnalign(__ubuf__ T* dstAddr, U& srcReg, UnalignRegForStore& ureg)

    template <typename T>
    __simd_callee__ inline void StoreUnalignPost(__ubuf__ T* dstAddr, UnalignRegForStore& ureg)
    ```

    Original API (reserved for compatibility):

    ```cpp
    template <typename T = DefaultType, PostLiteral postMode = PostLiteral::POST_MODE_UPDATE, typename U>
    __simd_callee__ inline void StoreUnAlign(__ubuf__ T* dstAddr, U& srcReg, UnalignRegForStore& ureg)

    template <typename T>
    __simd_callee__ inline void StoreUnAlignPost(__ubuf__ T* dstAddr, UnalignRegForStore& ureg)
    ```

## Parameters<a name="section622mcpsimp"></a>

**Table 1** Template parameters

| Parameter | Description |
|-----|-----|
| T | Data type of the destination operand. For supported data types, see [Data Type](#data-type). |
| postMode | Controls whether to enable the automatic UB address update function (post update). PostLiteral type. For parameter details, see [PostLiteral](../aux_data_types/PostLiteral.md). |
| U | RegTensor type of the source operand. For example RegTensor\<half>, it is automatically deduced by the compiler and no manual input is required. |

**Table 2** Parameters

| Parameter | Input/Output | Description |
|-----|-----|-----|
| dstAddr | Input/Output | Destination operand, UB start address, which does not need to be 32-byte aligned. |
| srcReg | Input | Source operand, type is [RegTensor](../register_data_types/RegTensor.md). |
| ureg | Input/Output | Unaligned register, UnalignRegForStore type, used to store data that is not 32-byte aligned. The register size is 32 bytes. |
| postUpdateStride | Input | Address update stride, uint32_t type, unit: number of elements. There are two cases according to the value of postMode:<br>&bull; POST_MODE_NORMAL: not supported.<br>&bull; POST_MODE_UPDATE: the actual UB start address for copy is dstAddr, and after copy, the address update dstAddr += postUpdateStride is executed. |
| areg | Input | Address offset register, AddrReg type. Call CreateAddrReg to set the address offset before copy. The actual UB address for copy is dstAddr + the offset stored in the register. |

## Data Type

The data types of the destination operand and the source operand must be kept consistent.

- When the RegTensor template parameter regTrait is RegTraitNumOne, the supported data types are: b8, b16, b32, b64.
- When the RegTensor template parameter regTrait is RegTraitNumTwo, the supported data types are: complex32, b64.

## Return Value

None

## Constraints<a name="section1575141714439"></a>

- The StoreUnalign and StoreUnalignPost APIs must be used in combination.
- For the API using AR register to store offsets:
  - When the template parameter store of the Squeeze API is configured as STORE_REG, the Squeeze API and StoreUnalign must be used alternately.
  - Call the ClearSpr API to clear the AR register before calling the computation.

- When the RegTensor template parameter RegTrait is RegTraitNumOne and RegTraitNumTwo, the support status is as follows:

    | RegTensor Template Parameter RegTrait Value | Supported APIs | Supported Data Types |
    |-----|-----|-----|
    | RegTraitNumOne | All APIs | b8, b16, b32, b64 |
    | RegTraitNumTwo | PostUpdate extended copy API | complex32, b64 |

## Key Features

**1. Unaligned data store principle**

Write the unaligned data in the source register **srcReg** to UB address **dstAddr**. Based on the current state of ureg, there are two scenarios:

**Scenario 1: ureg is empty** (first iteration)

As shown in [Figure 1](#fig-storeunalign-1), data is read from the source register srcReg (256B) and copied to the target UB address (dstAddr ~ 304). The processing flow is as follows:

① Call **StoreUnalign**. In this case, ureg contains no valid data, indicating the start state of a continuous unaligned store. The data corresponding to UB addresses 48 ~ 288 in srcReg is written to dstAddr. In addition, the data corresponding to UB addresses 288 ~ 304 in srcReg is written to ureg.

② Call **StoreUnalignPost** for unaligned store post-processing. The data cached in ureg is written to UB addresses 288 ~ 304.

**Figure 1**  Unaligned data store (ureg is empty)<a id="fig-storeunalign-1"></a>

![](../../../../figures/reg_storeunalign_1.png)

**Scenario 2: ureg is not empty** (except the first iteration)

As shown in [Figure 2](#fig-storeunalign-2), data is read from the source register srcReg (256B) and copied to the target UB address (dstAddr ~ 304). The processing flow is as follows:

① Call **StoreUnalign**. In this case, ureg contains valid data. The system concatenates the data corresponding to UB addresses 32 ~ dstAddr in ureg with the data corresponding to UB addresses dstAddr ~ 288 in srcReg, and writes the result to UB address dstAddr. In addition, the data corresponding to UB addresses 288 ~ 304 in srcReg is written to ureg.

② Call **StoreUnalignPost** for unaligned store post-processing. The data cached in ureg is written to UB addresses 288 ~ 304.

**Figure 2**  Unaligned data store (ureg is not empty)<a id="fig-storeunalign-2"></a>

![](../../../../figures/reg_storeunalign_2.png)

**2. Continuous unaligned load/store example**

**Figure 3**  Continuous unaligned load/store example (data type uint32_t)<a id="fig-storeunalign-3"></a>

![](../../../../figures/reg_loadstoreunalign.png)

**During continuous unaligned load, LoadUnalign caches the subsequent unaligned data to ureg, so the next load does not need to call LoadUnalignPre again. LoadUnalignPre only needs to be called once before the iteration starts, thereby achieving performance optimization for unaligned load.**

**During continuous unaligned store, the StoreUnalign of the next iteration writes the data cached in ureg by the StoreUnalign of the current iteration to UB, so the current iteration does not need to call StoreUnalignPost to write the ureg data to UB. StoreUnalignPost only needs to be called once after the iteration ends, thereby achieving performance optimization for unaligned store.**

As shown in [Figure 3 Continuous unaligned load/store example](#fig-storeunalign-3), the data uint32\_t [1, 2, 3, ... , 128\] at UB addresses 48 \~ 560 is loaded into dstReg and then stored back to UB. Two load/store operations are required, that is, the for loop executes twice, and the initialization and post-processing are moved outside the for loop.

postUpdateStride = 256B / sizeof(T), that is, the address offset is 256B each time, repeatTimes = dataSize / 256B (that is, the number of iterations = total data size / VL).

The following is an example snippet of the POST\_MODE\_UPDATE mode of the PostUpdate extended copy API:

```cpp
template <typename T>
__simd_vf__ inline void LoadUnalignVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint16_t postUpdateStride, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::UnalignRegForLoad ureg1;
    AscendC::Reg::UnalignRegForStore ureg2;
    // Unaligned load initialization. It only needs to be called once before the iteration starts.
    AscendC::Reg::LoadUnalignPre(ureg1, srcAddr);
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadUnalign(dstReg, ureg1, srcAddr, postUpdateStride);
        AscendC::Reg::StoreUnalign(dstAddr, dstReg, ureg2, postUpdateStride);
    }
    // Unaligned store post-processing. It only needs to be called once after the iteration ends.
    AscendC::Reg::StoreUnalignPost(dstAddr, ureg2, 0);
}
```

The specific copy steps are as follows:

1. Unaligned load initialization: update ureg1 = [1, 2, 3, 4].
2. Unaligned load: tmpReg = [5, 6, 7, ... , 68], the partial data of tmpReg and the data of ureg1 are written to dstReg = [1, 2, 3, ... , 64], update ureg1 = [61, 62, 63, ... , 68].
3. Unaligned store: the partial data [1, 2, 3, ... , 60] of dstReg is written to UB addresses 48 ~ 288, update ureg2 = [61, 62, 63, 64].
4. Unaligned load: tmpReg = [69, 70, 71, ... ,128], the tmpReg data and partial data of ureg1 are written to dstReg = [65, 66, 67, ... , 128].
5. Unaligned store: ureg2 data [61, 62, 63, 64] and partial data of dstReg [65, 66, 67, ... ,124] are written to UB addresses 288 ~ 544, update ureg2 = [125, 126, 127, 128].
6. Unaligned store post-processing: the data cached in ureg2 [125, 126, 127, 128] is written to UB addresses 544 ~ 560.

## Examples<a name="section642mcpsimp"></a>

- PostUpdate extended copy API

    ```cpp
    template <typename T>
    __simd_vf__ inline void StoreUnalignVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint16_t postUpdateStride, uint16_t repeatTimes)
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

- API using AddrReg register to store offsets

    ```cpp
    template <typename T>
    __simd_vf__ inline void StoreUnalignVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint16_t oneRepeatSize, uint16_t repeatTimes)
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

- API using AR register to store offsets

    ```cpp
    template <typename T>
    __aicore__ inline void SqueezeVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint16_t oneRepeatSize, uint16_t repeatTimes)
    {
        AscendC::Reg::RegTensor<T> srcReg0;
        AscendC::Reg::RegTensor<T> srcReg1;
        AscendC::Reg::UnalignRegForStore ureg;
        AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T, AscendC::Reg::MaskPattern::H>();
        for (uint16_t i = 0; i < repeatTimes; ++i) {
            AscendC::Reg::LoadAlign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(srcReg0, srcAddr, oneRepeatSize);
            AscendC::Reg::Squeeze<T, AscendC::Reg::GatherMaskMode::STORE_REG>(srcReg1, srcReg0, mask);
            AscendC::Reg::StoreUnalign<T, AscendC::Reg::PostLiteral::POST_MODE_UPDATE>(dstAddr, srcReg1, ureg);
        }
        AscendC::Reg::StoreUnalignPost(dstAddr, ureg);
    }
    ```
