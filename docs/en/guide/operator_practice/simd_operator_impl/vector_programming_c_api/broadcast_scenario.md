# Broadcast Scenario

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:05:05.945Z pushedAt=2026-12-28T11:32:46.821Z nl=2 -->

In some scenarios, the two inputs may have different shapes. Since the [asc_add](../../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_add.md) API supports computation only on inputs with the same shape, the input shapes need to be transformed before the Add computation is performed. This section describes how broadcast is handled in operator implementation for inputs that satisfy the broadcast conditions. For other scenarios, refer to the ideas provided in this chapter.

> [!NOTE] Note
> The broadcast mechanism expands the data of the smaller dimension so that inputs with different shapes can be computed, thereby avoiding explicit copy operations and improving computation efficiency. For data to be broadcast, the following conditions must be met: the two inputs have the same number of dimensions, and they differ in length in only one dimension, where one input has a length of 1 in that dimension. For example, two inputs with shapes \(32, 8\) and \(32, 1\) can be broadcast because they are both two-dimensional, the first dimension is equal in size, and in the unequal dimension the second input has a dimension of 1, which meets the condition.

This section combines [asc_loadalign_brc_elem](../../../../api/SIMD-API/c_api/reg_compute/load/asc_loadalign_brc_elem.md) and the unaligned register store API to implement broadcast, so the input must satisfy the relevant C API constraints. The aligned load and store used by AddVF require the UB start address to be 32-byte aligned; the scalar broadcast load and unaligned store used by BroadcastVF are accessed according to their respective API constraints. This section uses an example where the input dimension is 2 and the second axis (axis = 1) requires broadcast. For the complete sample code of the original basic API version, see [Add Operator Sample with Input Broadcast](../../../../../../examples/01_simd_cpp_api/04_advanced_api/08_transpose/add_broadcast/README_en.md).

## Tiling Implementation

Compared with the scenario where the input shapes are the same, add corresponding member variables to the tiling structure to indicate whether the input needs to be broadcast, which dimension needs to be broadcast, and the multiple by which the broadcast axis needs to be expanded. Therefore, four new tiling structure members are added:

- **xLen** and **yLen**: indicate the data lengths of the two inputs.
- **axis**: indicates which dimension of the input is broadcast.
- **coef**: indicates the multiple by which the broadcast input needs to be expanded. For example, if the x shape is \(m, 1\) and the y shape is \(m, n\), then coef = n. As shown in the following figure, the parts in the same color are the data blocks of a single computation.

**Figure 1**  Schematic diagram of coef when axis=1    

![](../../../figures/axis_coef.png "Schematic diagram of coef when axis=1")

The tiling structure definition code is as follows:

```cpp
struct AddCustomTilingData {
    uint32_t xLen;
    uint32_t yLen;
    uint32_t coef;
    uint32_t axis;
    ...
};
```

Let the length of the input that needs to be broadcast be **shorterAxisLen**, and the length of the input that does not need to be broadcast be **totalLength**.

```cpp
constexpr uint32_t BLOCK_SIZE = 32;
constexpr uint32_t BUFFER_NUM = 1; // This example reuses UB serially.
...   // Read in data.
uint32_t totalLength = (xLen > yLen)? xLen : yLen;
uint32_t shorterAxisLen = (xLen < yLen)? xLen : yLen;
```

Use **shorterAxisLen** for multi-core computation, and use the length after multi-core splitting multiplied by **coef** as the multi-core length of **totalLength**.

```cpp
constexpr uint32_t BLOCK_SIZE = 32;
uint32_t alignCoef = (tiling->axis == 0U) ? shorterAxisLen : totalLength / shorterAxisLen;
uint32_t divDimCoef = (tiling->axis == 0U) ? totalLength / shorterAxisLen : shorterAxisLen;
if (divDimCoef % blockDim == 0U) {
    uint32_t blockLength = divDimCoef / blockDim * alignCoef;    
    ...
} else {
    uint32_t formerNum = (divDimCoef / BUFFER_NUM) % blockDim;
    uint32_t tailNum = blockDim - formerNum;

    uint32_t formerLength = ((divDimCoef / BUFFER_NUM) / blockDim + 1U) * BUFFER_NUM * alignCoef;
    uint32_t tailLength = ((divDimCoef / BUFFER_NUM) / blockDim) * BUFFER_NUM * alignCoef;
    ....
}
```

When splitting data within a core, you need to compute the number of Unified Buffer (UB) data blocks aligned to **coef** and **BUFFER\_NUM**, which is **ubBlockAligned**.

```cpp
uint32_t ubBlockAligned =
        (MAX_AVAILABLE_UB_BLOCK_NUM * alignNum / (alignCoef * BUFFER_NUM) * (alignCoef * BUFFER_NUM) == 0U) ?
            0U :
            MAX_AVAILABLE_UB_BLOCK_NUM * alignNum / (alignCoef * BUFFER_NUM) * (alignCoef * BUFFER_NUM);
// The host ensures length > 0 and that a whole row fits in UB; when ubBlockAligned is 0, re-split is required.
...
tileNum = length / ubBlockAligned;
if (length % ubBlockAligned == 0U || tileNum == 0U) {
    if (tileNum == 0U) {
        tileNum = 1U;
    }
    if (length < ubBlockAligned) {
        tileLength = length;
        lastTileLength = tileLength;
    } else {
        tileLength = ubBlockAligned;
        lastTileLength = tileLength;
    }
} else {
    tileNum++;
    tileLength = ubBlockAligned;
    lastTileLength = (uint32_t)(length - (tileNum - 1) * tileLength);
}
```

## Operator Class Implementation

During the kernel initialization phase, determine which input requires broadcast based on the parameters passed in the tiling structure. Since broadcast is performed on the second axis (axis = 1) of the input, it can be computed that, for the input that requires broadcast, the length of data moved into each core is **blockLength** / **coef**.

The initialization function code is as follows:

```cpp
__aicore__ inline void Init(__gm__ uint8_t* x, __gm__ uint8_t* y,
    __gm__ uint8_t* z, AddCustomTilingData tiling,
    __ubuf__ T* xBuffer, __ubuf__ T* yBuffer, __ubuf__ T* zBuffer, __ubuf__ T* broadcastBuffer)
{
    xLocal = xBuffer;
    yLocal = yBuffer;
    zLocal = zBuffer;
    broadcastTmpTensor = broadcastBuffer;
    __gm__ T* longerInputPtr = (__gm__ T*)(tiling.xLen > tiling.yLen ? x : y);
    __gm__ T* shorterInputPtr = (__gm__ T*)(tiling.xLen > tiling.yLen ? y : x);
    this->coef = tiling.coef;
    uint32_t offset;
    if (tiling.isEvenCore) {
        this->tileNum = tiling.tileNum;
        this->tileLength = tiling.tileLength / BUFFER_NUM;
        this->lastTileLength = tiling.lastTileLength;
        offset = tiling.blockLength * block_idx;
    } else if (block_idx < tiling.formerNum) {
        this->tileNum = tiling.formerTileNum;
        this->tileLength = tiling.formerTileLength / BUFFER_NUM;
        this->lastTileLength = tiling.formerLastTileLength;
        offset = tiling.formerLength * block_idx;
    } else {
        this->tileNum = tiling.tailTileNum;
        this->tileLength = tiling.tailTileLength / BUFFER_NUM;
        this->lastTileLength = tiling.tailLastTileLength;
        offset = tiling.formerLength * tiling.formerNum +
            tiling.tailLength * (block_idx - tiling.formerNum);
    }
    xGm = longerInputPtr + offset;
    yGm = shorterInputPtr + offset / this->coef;
    zGm = (__gm__ T*)z + offset;
}
```

Because the data is aligned to coef, the address may not satisfy 32-byte alignment during data copy. Therefore, [asc_copy_gm2ub_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) is used in the CopyIn function and [asc_copy_ub2gm_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md) is used in the CopyOut function for data copy.

The CopyIn function implementation code is as follows:

```cpp
__aicore__ inline void CopyIn(int32_t progress)
{
    uint32_t start = progress * this->tileLength;
    uint32_t rows = currentLength / this->coef;
    asc_copy_gm2ub_align(xLocal, xGm + start, currentLength * sizeof(T));
    asc_copy_gm2ub_align(yLocal, yGm + start / this->coef, rows * sizeof(T));
    asc_sync(); // Also ensure the dependency for subsequent VF reads of xLocal and yLocal.
}
```

The CopyOut function implementation code is as follows:

```cpp
__aicore__ inline void CopyOut(int32_t progress)
{
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(zGm + progress * this->tileLength,
        zLocal, currentLength * sizeof(T));
    asc_sync(); // Wait for the move-out to complete before the next block reuses the same UB group.
}
```

In the Compute function, the input must be broadcast before the **Add** API is called. Here, the shapes before and after broadcast need to be computed. Based on the data relationship mentioned earlier, the shapes before and after broadcast can be computed as \{tileLength / broadcastCoef, 1\} and \{tileLength / broadcastCoef, broadcastCoef\}, respectively. On this basis, broadcast the input, store the computation result in the temporary space, and then perform the Add computation. The implementation sample code is as follows:

```cpp
__aicore__ inline void Compute(int32_t progress)
{
    asc_vf_call<BroadcastVF<T>>(broadcastTmpTensor, yLocal, currentLength / this->coef, this->coef);
    asc_vf_call<AddVF<T>>(zLocal, xLocal, broadcastTmpTensor, currentLength);
}
```

The above code is a fragment in the same operator class, applicable to NPU architecture version 3510, and includes the header file `"c_api/asc_simd.h"`. In this example, T takes only half or float, consistent with the b16/b32 mask branches of AddVF. The caller declares 32-byte-aligned xLocal, yLocal, zLocal, and broadcastTmpTensor arrays in the kernel function, passes them in through the xBuffer, yBuffer, zBuffer, and broadcastBuffer parameters of Init, and saves them as UB pointer members. xLocal, zLocal, and broadcastTmpTensor are reserved by rounding the maximum single processing length up to a complete VL (256 bytes), and yLocal is reserved by rounding the shorter input length up to 32 bytes. The host must ensure that the core partitioning and block splitting boundaries do not cut a row, that is, offset, tileLength, and the tail block length are all integer multiples of coef.

Each time, currentLength is set first, and then CopyIn, Compute, and CopyOut are called in sequence. In this example, BUFFER_NUM is fixed to 1, and tileNum includes the last block. The main block loop count is tileNum - 1, and the currentLength of the last block is lastTileLength, which is processed only once. The inter-core offset of the shorter input is offset / coef, and the move-in length is currentLength / coef, which cannot reuse the length of the longer input. Here UB is serially reused to illustrate the broadcast logic. For the two buffer groups and event scheduling of DoubleBuffer, see [DoubleBuffer Scenario](double_buffer_scenario.md). This section implements only the axis=1 example from the original text and does not claim it as a broadcast API for arbitrary axes.

Each non-empty core calls the above functions in the following order to avoid the last block being processed repeatedly:

```cpp
__aicore__ inline void Process()
{
    if (tileNum == 0) { return; }
    for (uint32_t progress = 0; progress + 1 < tileNum; ++progress) {
        currentLength = tileLength;
        CopyIn(progress);
        Compute(progress);
        CopyOut(progress);
    }
    currentLength = lastTileLength;
    CopyIn(tileNum - 1);
    Compute(tileNum - 1);
    CopyOut(tileNum - 1);
}
```

## Reg Vector Function Implementation

The vector functions called by the above computation are defined as follows, and in the actual source file they must be placed before the call location. The broadcast result is written continuously through unaligned store, allowing coef to not satisfy 32-byte alignment. The input arrays of AddVF are reserved by rounding up to a complete VL.

```cpp
#include "c_api/asc_simd.h"

template <typename T>
__simd_vf__ inline void BroadcastVF(__ubuf__ T* dst, __ubuf__ T* src, uint32_t rows, uint32_t coef)
{
    vector_store_unalign writer;
    for (uint32_t row = 0; row < rows; ++row) {
        auto value = asc_loadalign_brc_elem(src + row);
        for (uint32_t i = 0; i < coef; i += 256 / sizeof(T)) {
            uint32_t n = coef - i < 256 / sizeof(T) ? coef - i : 256 / sizeof(T);
            asc_storeunalign(dst + row * coef + i, writer, value, n);
        }
    }
    asc_storeunalign_post(dst, writer, rows * coef);
}

template <typename T>
__simd_vf__ inline void AddVF(__ubuf__ T* dst, __ubuf__ T* x, __ubuf__ T* y, uint32_t count)
{
    uint32_t remain = count;
    for (uint32_t i = 0; i < count; i += 256 / sizeof(T)) {
        vector_bool mask;
        if constexpr (sizeof(T) == 2) {
            mask = asc_update_mask_b16(remain);
        } else {
            mask = asc_update_mask_b32(remain);
        }
        auto a = asc_loadalign(x + i);
        auto b = asc_loadalign(y + i);
        auto result = asc_add(a, b, mask);
        asc_storealign(dst + i, result, mask);
    }
}
```
