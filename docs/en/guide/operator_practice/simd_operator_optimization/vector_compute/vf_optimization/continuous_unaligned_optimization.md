# Continuous Unaligned Scenario Optimization

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:18:59.416Z pushedAt=2026-12-29T02:20:27.170Z nl=2 -->

> [!NOTE] Note
> The optimization suggestions described in this document do not depend on a specific API. For ease of understanding, the "Optimization Principle" section uses the APIs and terminology of the Basic API for description. For the specific implementation under different APIs, see [Implementation Under Different APIs](#different_api_implementations).

## Optimization Principle

### Optimization Suggestions for Continuous Unaligned Move

- Prioritize continuous aligned movement to avoid extra overhead and improve overall performance.
- Due to hardware support limitations, it is not recommended to use **AddrReg** to store offsets during continuous unaligned movement. It is recommended to use the uint32\_t type to store offsets and use the [post update](../../../../../api/SIMD-API/basic_api/reg_vector_compute/reg_data_load/LoadUnalign_continuous.md) mode for the movement. In this scenario, each API call automatically updates the address of the source operand in the Unified Buffer (UB). The subsequent optimization suggestions are all based on this scenario.
- During continuous unaligned move-in, after the UB data is moved to RegTensor each time, the unaligned register caches the subsequent unaligned data. During the next move, the data in the unaligned register is written to RegTensor. Therefore, the initialization of continuous unaligned move-in needs to be performed only once and should be moved outside the **for** loop.
- During continuous unaligned move-out, after the RegTensor data is moved to UB each time, the unaligned register caches the subsequent unaligned data. During the next movement, the data cached in the unaligned register is written to UB. Therefore, the post-processing of continuous unaligned move-out needs to be performed only once and should be moved outside the **for** loop.

[Positive example] The cache is initialized once before continuous move-in, and the data left by the previous iteration is reused in the loop. After continuous move-out is completed, the last segment of cache is written back in a unified manner.

[Negative example] Each iteration is treated as an independent move, where the move-in cache is initialized and the move-out tail block is written back each time, repeatedly executing operations that could have been omitted.

### Continuous Unaligned Move Mechanism

To improve the capability of handling irregular memory addresses, Reg vector computation supports accessing addresses that are not 32-byte aligned during data movement, which applies to scenarios of unaligned moves from UB to RegTensor or from RegTensor to UB. To reduce the performance overhead introduced by unaligned access, RegBase introduces an unaligned register caching mechanism. This mechanism uses the unaligned registers **UnalignRegForLoad** and **UnalignRegForStore** as temporary buffers to cache data that crosses alignment boundaries, thereby implementing efficient continuous unaligned data transfer.

Before reading an unaligned address, perform initialization through **LoadUnalignPre** first, and then use **LoadUnalign**. When writing an unaligned address, use **StoreUnalign** first, and then use **StoreUnalignPost** for post-processing.

### Unaligned Register Principle

This section describes how the unaligned register works during unaligned movements and explains the internal principles in detail, helping developers understand why the performance optimization suggestions above can bring performance gains. It first introduces the implementation principles of continuous unaligned data move-in, continuous unaligned data move-out, and mask register continuous unaligned data move-out, and then connects these key processes through a specific move-in and move-out example.

- **Unaligned data move-in**

    As shown in the following figure, data is read from UB address srcAddr \~ 304 and moved to the destination register dstReg (256B). The processing flow is as follows:

  - Call **LoadUnalignPre** to initialize the unaligned move-in. The unaligned register ureg caches the valid data at UB addresses 32 \~ 64 as the preceding data cache for subsequent unaligned access.
  - Execute **LoadUnalign**. The hardware instruction moves the data at UB addresses 64 \~ 320 into the temporary register tmpReg, concatenates the data corresponding to srcAddr \~ 64 in ureg with the data corresponding to addresses 64 \~ 304 in tmpReg, and writes the result to dstReg. After this movement, the data at UB addresses 288 \~ 320 is written to ureg. During continuous unaligned move-in, because the unaligned move-in caches the subsequent unaligned data to ureg, the next move-in does not need to call LoadUnalignPre again. It only needs to call LoadUnalignPre once before the first move-in, thereby achieving performance optimization of unaligned move-in.

      **Figure 1** Unaligned data move-in    

      <img src="../../../../figures/unaligned_in_77.png" alt="" width="600px" height="251px">

- **Unaligned data move-out**

    Write the unaligned data in the source register **srcReg** to UB address **dstAddr**. Based on the current state of ureg, there are two scenarios:

    **Scenario 1: ureg is empty**

  - Execute **StoreUnalign**. In this case, ureg contains no valid data, indicating the start state of a continuous unaligned move-out. The data corresponding to UB addresses 48 \~ 288 in **srcReg** is written to **dstAddr**, and the data corresponding to UB addresses 288 \~ 320 in **srcReg** is cached to ureg.
  - Execute **StoreUnalignPost** to perform post-processing after the unaligned move-out. The valid data cached in ureg, corresponding to UB addresses 288 \~ 320, is written to UB.

    **Figure 2**  Unaligned data move-out (ureg is empty)    

    <img src="../../../../figures/unaligned_out_0.png" alt="" width="600px" height="201px">

    **Scenario 2: ureg is not empty**

  - Execute **StoreUnalign**. At this point, ureg contains valid data. The system concatenates the data in ureg corresponding to UB addresses 32 \~ dstAddr with the data in srcReg corresponding to UB addresses dstAddr \~ 288, and writes the result to UB address dstAddr. Simultaneously, the data in srcReg corresponding to UB addresses 288 \~ 320 is cached to ureg. During continuous unaligned move-out, because when ureg is not empty, the next unaligned move-out reads the data cached to ureg by this unaligned move-out, this move-out does not need to call StoreUnalignPost. It only needs to call StoreUnalignPost once after move-out, thereby achieving performance optimization of unaligned move-out.
  - Execute **StoreUnalignPost** to perform post-processing after unaligned move-out. The valid data cached in ureg, corresponding to UB addresses 288 \~ 320, is written to UB.

    **Figure 3**  Unaligned data move-out (ureg is not empty)    

    <img src="../../../../figures/unaligned_out_1.png" alt="" width="600px" height="200px">

- **Mask register continuous unaligned data move-out**

    Move the source mask register (MaskReg, 32B) out to UB.

  - When the data type at the UB address is b16, the hardware instruction extracts the least significant bit (LSB) from each 2-bit data, packs the 32B data in the mask register into 16B, and writes it to UB. After the movement is complete, the UB address is updated by a 16B offset.
  - When the data type at the UB address is b32, the hardware instruction extracts the least significant bit (LSB) from each 4-bit data, packs the 32B data in the mask register into 8B, and writes it to UB. After the movement is complete, the UB address is updated by an 8B offset.

    Taking the data type b16 at the UB address as an example, write the data of two mask registers to **dstAddr** \~ 72, and perform the unaligned move-out as follows:

  - Cache the 16B compressed data of **maskReg1** (UB address **dstAddr** \~ 56) to ureg.
  - Concatenate the data in ureg with the partial data of the 16B compressed data of **maskReg2** (UB address 56 \~ 64), and write the result to UB address **dstAddr** \~ 64.
  - Cache the partial data of the 16B compressed data of **maskReg2** (UB address 64 \~ 72) to ureg.
  - Post-process the unaligned move-out. Write the data cached in ureg to UB address 64 \~ 72. The mask register continuous unaligned move-out is similar to the data register continuous unaligned move-out. It is only necessary to call **StoreUnalignPost** once after the move-out to optimize the performance of the mask register continuous unaligned move-out.

    **Figure 4**  Mask register continuous unaligned data move-out    

    <img src="../../../../figures/mask_reg_out.png" alt="" width="600px" height="355px">

- **Continuous unaligned move-in and move-out example**

    As shown in the following figure, to move the uint32\_t data \[1, 2, 3, ... , 128\] from UB address 48 \~ 560 into **dstReg** and then move it back to UB, two move-in and move-out operations are required, that is, the **for** loop is executed twice, with initialization and post-processing moved outside the **for** loop.

    postUpdateStride = 256B / sizeof(T)  (that is, the address offset is 256B each time), repeatTimes = dataSize / 256B (that is, the number of iterations = total data size / VL).

    The processing of the address post-update mode is as follows:

  1. Unaligned move-in initialization: update ureg1 = \[1, 2, 3, 4\];
  2. Unaligned move-in: tmpReg =\[5, 6, 7, ... , 68\], write the partial data of tmpReg and the data of ureg1 into dstReg = \[1, 2, 3, ... , 64\], update ureg1 = \[61, 62, 63, ... , 68\];
  3. Unaligned move-out: write the partial data \[1, 2, 3, ... , 60\] of dstReg into UB address 48 \~ 288, update ureg2 = \[61, 62, 63, 64\];
  4. Unaligned move-in: tmpReg = \[69, 70, 71, ... ,128\], the tmpReg data and partial data of ureg1 are written to dstReg = \[65, 66 67, ... , 128\];
  5. Unaligned move-out: ureg2 data \[61, 62, 63, 64\] and partial data of dstReg \[65, 66, 67, ... ,124\] are written to UB address 288 \~ 544, and ureg2 is updated to \[125, 126, 127, 128\];
  6. Unaligned move-out post-processing: the data cached in ureg2 \[125, 126, 127, 128\] is written to UB address 544 \~ 560.

    **Figure 5**  Continuous unaligned move-in and move-out    

    <img src="../../../../figures/unaligned_io.png" alt="" width="920px" height="389px">

## Implementation Under Different APIs<a id="different_api_implementations"></a>

<!-- npu="950" id20 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR&950DT products.

### C API

Use [asc_loadunalign_postupdate](../../../../../api/SIMD-API/c_api/reg_compute/load/asc_loadunalign_postupdate.md) to automatically advance the source address and update the cache, and use [asc_storeunalign_postupdate](../../../../../api/SIMD-API/c_api/reg_compute/store/asc_storeunalign_postupdate.md) to advance the destination address. The original 128 uint32_t data and two VL moves are retained.

When the source address starts from an unaligned point, the API still reads the aligned range required to cover the complete VL, so valid space must be reserved before and after the source UB. The destination UB must also cover the complete range of the final write-back. `loader` and `storer` serve only the current continuous sequence: initialize once before the loop, update continuously in the loop, and finalize once after the loop. They cannot be reused across discontinuous addresses or different destination regions. Before calling VF, wait for the MTE2 move-in to complete. After VF completes, notify MTE3 to move out. Before reusing the UB, wait for the corresponding pipeline to complete.

```cpp
#include "c_api/asc_simd.h"
template <bool PrepareEach>
__simd_vf__ inline void CopyStreamC(__ubuf__ uint32_t* dst, __ubuf__ uint32_t* src)
{
    vector_load_unalign loader;
    vector_store_unalign storer;
    vector_uint32_t value;
    if constexpr (!PrepareEach) { asc_loadunalign_pre(loader, src); }
    for (uint16_t i = 0; i < 2; ++i) {
        if constexpr (PrepareEach) { asc_loadunalign_pre(loader, src); }
        asc_loadunalign_postupdate(value, loader, src, 64);
        asc_storeunalign_postupdate(dst, storer, value, 64);
        if constexpr (PrepareEach) { asc_storeunalign_post_postupdate(dst, storer, 0); }
    }
    if constexpr (!PrepareEach) { asc_storeunalign_post_postupdate(dst, storer, 0); }
}
```

[Negative example]

```cpp
asc_vf_call<CopyStreamC<true>>(dst, src);
```

[Positive example]

```cpp
asc_vf_call<CopyStreamC<false>>(dst, src);
```

<!-- end id20 -->

### Basic API

The Basic API uses `LoadUnalignPre`, `LoadUnalign` in Post Update mode, and `StoreUnalignPost` to maintain the continuously moved-in and move-out state. The complete VL access space, state lifecycle, and pipeline synchronization requirements are consistent with the implementation described above.

[Positive example]

```cpp
// Unaligned move-in initialization. Use uint32_t to manage the offset, and move it outside the for loop.
AscendC::Reg::LoadUnalignPre(ureg0, srcAddr);
for (uint16_t i = 0; i < repeatTimes; ++i) {
     AscendC::Reg::LoadUnalign(srcReg, ureg0, srcAddr + i * postUpdateStride);
     AscendC::Reg::StoreUnalign(dstAddr, srcReg, ureg1, postUpdateStride);
}
// Post-processing after unaligned move-out. Move it outside the for loop.
AscendC::Reg::StoreUnalignPost(dstAddr, ureg1, 0);
```

[Negative example]

```cpp
for (uint16_t i = 0; i < repeatTimes; ++i) {
     AscendC::Reg::LoadUnalignPre(ureg0, srcAddr + i * postUpdateStride);
     AscendC::Reg::LoadUnalign(srcReg, ureg0, srcAddr + i * postUpdateStride);
     AscendC::Reg::StoreUnalign(dstAddr, srcReg, ureg1, postUpdateStride);
     AscendC::Reg::StoreUnalignPost(dstAddr, ureg1, 0);
}
```

#### Continuous Unaligned Move Example

The following uses the Post Update mode, in which the API automatically updates the source and destination addresses after each move. postUpdateStride is counted in elements, and a complete VL is 256 bytes.

```cpp
template <typename T>
__simd_vf__ inline void LoadUnalignVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t postUpdateStride, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> srcReg;
    AscendC::Reg::UnalignRegForLoad ureg0;
    AscendC::Reg::UnalignRegForStore ureg1;
    // Unaligned move-in initialization. Only call once before the iteration starts.
    AscendC::Reg::LoadUnalignPre(ureg0, srcAddr);
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadUnalign(srcReg, ureg0, srcAddr, postUpdateStride);
        AscendC::Reg::StoreUnalign(dstAddr, srcReg, ureg1, postUpdateStride);
    }
    // Post-processing after unaligned move-out. Only call once after the iteration ends.
    AscendC::Reg::StoreUnalignPost(dstAddr, ureg1, 0);
}
```

#### Introduction to Continuous Unaligned Move API

```cpp
__simd_callee__ inline void LoadUnalignPre(UnalignRegForLoad& ureg, __ubuf__ T* srcAddr);
__simd_callee__ inline void LoadUnalign(U& dstReg, UnalignRegForLoad& ureg, __ubuf__ T*& srcAddr, uint32_t postUpdateStride);
```

```cpp
__simd_callee__ inline void StoreUnalign(__ubuf__ T*& dstAddr, U& srcReg, UnalignRegForStore& ureg, uint32_t postUpdateStride);
__simd_callee__ inline void StoreUnalignPost(__ubuf__ T*& dstAddr, UnalignRegForStore& ureg, int32_t postUpdateStride);
```

```cpp
__simd_callee__ inline void StoreUnalign(__ubuf__ T*& dstAddr, MaskReg& mask, UnalignRegForStore& ureg);
__simd_callee__ inline void StoreUnalignPost(__ubuf__ T*& dstAddr, UnalignRegForStore& ureg, int32_t postUpdateStride);
```
